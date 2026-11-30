module formlight.folio.template_compiler;

import std;

namespace formlight::folio
{
namespace
{
std::string cpp_string_literal(std::string_view bytes)
{
    std::string result = "\"";
    for (unsigned char byte : bytes)
    {
        switch (byte)
        {
        case '"':  result += "\\\""; break;
        case '\\': result += "\\\\"; break;
        case '\n': result += "\\n"; break;
        case '\r': result += "\\r"; break;
        case '\t': result += "\\t"; break;
        default:
            // Three octal digits preserve UTF-8 bytes independently of the compiler's execution charset.
            if (byte < 0x20 || byte >= 0x7f)
                result += std::format("\\{:03o}", byte);
            else
                result += static_cast<char>(byte);
        }
    }
    result += '"';
    return result;
}

bool is_post_member(std::string_view expression)
{
    if (!expression.starts_with("post."))
        return false;
    expression.remove_prefix(5);
    constexpr std::string_view letters = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_";
    constexpr std::string_view digits = "0123456789";
    return !expression.empty() && letters.contains(expression.front()) &&
           std::ranges::all_of(expression, [&](char c) { return letters.contains(c) || digits.contains(c); });
}

struct Directive
{
    std::size_t at;
    std::size_t literal_end;
    std::string_view keyword;
};

std::optional<Directive> next_directive(std::string_view source, std::size_t cursor)
{
    for (auto at = source.find('@', cursor); at != source.npos; at = source.find('@', at + 1))
    {
        const auto rest = source.substr(at);
        if (rest.starts_with("@("))
            return Directive{at, at, "@"};
        if (rest.starts_with("@raw("))
            return Directive{at, at, "@raw"};
        if (!rest.starts_with("@if") && !rest.starts_with("@endif") && !rest.starts_with("@else"))
            continue;

        const auto keyword = rest.substr(0, rest.find_first_of(" \t(\r\n"));
        if (keyword != "@if" && keyword != "@endif" && keyword != "@else")
            continue;

        // Control directives occupy a whole line, including its optional indentation.
        const auto before = source.substr(0, at).find_last_not_of(" \t");
        if (before == source.npos || source[before] == '\n')
            return Directive{at, before == source.npos ? 0 : before + 1, keyword};
    }
    return std::nullopt;
}

std::string_view trim_horizontal(std::string_view text)
{
    const auto start = text.find_first_not_of(" \t");
    if (start == text.npos)
        return {};
    return text.substr(start, text.find_last_not_of(" \t") - start + 1);
}

void append_literal(std::string& code, std::string_view literal)
{
    if (!literal.empty())
        code += "    out.append_literal(" + cpp_string_literal(literal) + "sv);\n";
}
}

std::string compile_post_template(std::string_view source, std::string_view source_name)
{
    std::string code =
        "module formlight.folio.post;\n"
        "import std;\n"
        "namespace formlight::folio {\n"
        "void render_post(HtmlWriter& out, const Post& post) {\n"
        "    using namespace std::string_view_literals;\n";

    const auto filename = cpp_string_literal(source_name);
    std::vector<ContentDirective> content_directives;
    std::vector<std::size_t> open_conditions;
    std::size_t line = 1;
    std::size_t cursor = 0;
    while (const auto directive = next_directive(source, cursor))
    {
        const auto [at, literal_end, keyword] = *directive;
        const auto literal = source.substr(cursor, literal_end - cursor);
        append_literal(code, literal);
        line += static_cast<std::size_t>(std::ranges::count(literal, '\n'));
        if (keyword != "@")
            content_directives.push_back({at, keyword});

        if (keyword == "@" || keyword == "@raw")
        {
            const auto start = at + keyword.size() + 1;
            const auto end = source.find_first_of(")\r\n", start);
            if (end == source.npos || source[end] != ')')
                throw std::runtime_error(std::format("{}:{}: unterminated interpolation", source_name, line));
            const auto expression = source.substr(start, end - start);
            if (!is_post_member(expression))
                throw std::runtime_error(std::format("{}:{}: expected {}(post.member)", source_name, line, keyword));

            const auto method = keyword == "@" ? "append_html" : "append_raw";
            code += std::format("#line {} {}\n    out.{}({});\n", line, filename, method, expression);
            cursor = end + 1;
            continue;
        }

        const auto next_line = source.find('\n', at);
        const auto end = next_line == source.npos ? source.size() : next_line;
        const auto start = at + keyword.size();
        auto argument = source.substr(start, end - start);
        if (argument.ends_with('\r'))
            argument.remove_suffix(1);
        argument = trim_horizontal(argument);
        if (keyword == "@if")
        {
            std::string_view condition;
            if (argument.starts_with('(') && argument.ends_with(')'))
                condition = trim_horizontal(argument.substr(1, argument.size() - 2));
            if (!is_post_member(condition))
                throw std::runtime_error(std::format("{}:{}: expected @if (post.member)", source_name, line));
            open_conditions.push_back(line);
            code += std::format("#line {} {}\n    if ({}) {{\n", line, filename, condition);
        }
        else if (keyword == "@endif")
        {
            if (!argument.empty())
                throw std::runtime_error(std::format("{}:{}: unexpected text after @endif", source_name, line));
            if (open_conditions.empty())
                throw std::runtime_error(std::format("{}:{}: unmatched @endif", source_name, line));
            open_conditions.pop_back();
            code += "    }\n";
        }
        else
            throw std::runtime_error(std::format("{}:{}: @else is not supported", source_name, line));

        cursor = next_line == source.npos ? end : end + 1;
        ++line;
    }
    if (!open_conditions.empty())
        throw std::runtime_error(std::format("{}:{}: missing @endif", source_name, open_conditions.back()));
    validate_content_positions(source, source_name, content_directives);
    append_literal(code, source.substr(cursor));
    code += "}\n}\n";
    return code;
}
}
