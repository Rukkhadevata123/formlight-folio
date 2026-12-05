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

bool is_identifier(std::string_view name)
{
    constexpr std::string_view letters = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_";
    constexpr std::string_view digits = "0123456789";
    return !name.empty() && letters.contains(name.front()) &&
           std::ranges::all_of(name, [&](char c) { return letters.contains(c) || digits.contains(c); });
}

bool is_member_path(std::string_view expression)
{
    if (!expression.contains('.') || expression.ends_with('.'))
        return false;
    return std::ranges::all_of(expression | std::views::split('.'), [](auto member) {
        return is_identifier(std::string_view(member));
    });
}

struct Directive
{
    std::size_t at;
    std::size_t literal_end;
    std::string_view keyword;
};

std::optional<Directive> next_directive(std::string_view source, std::size_t cursor)
{
    static constexpr std::string_view controls[] = {"@if", "@endif", "@else", "@for", "@endfor", "@include", "@body"};
    for (auto at = source.find('@', cursor); at != source.npos; at = source.find('@', at + 1))
    {
        const auto rest = source.substr(at);
        if (rest.starts_with("@("))
            return Directive{at, at, "@"};
        if (rest.starts_with("@raw("))
            return Directive{at, at, "@raw"};
        // Control directives occupy a whole line, including its optional indentation.
        const auto before = source.substr(0, at).find_last_not_of(" \t");
        if (before != source.npos && source[before] != '\n')
            continue;
        const auto keyword = rest.substr(0, rest.find_first_of(" \t(\r\n"));
        if (std::ranges::contains(controls, keyword))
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

struct RangeLoop
{
    std::string_view item;
    std::string_view range;
};

std::optional<RangeLoop> parse_range_loop(std::string_view header)
{
    // Only a read-only range declaration is part of this template grammar.
    const auto colon = header.find(':');
    const auto amp = header.find('&');
    if (colon == header.npos || amp >= colon)
        return std::nullopt;

    const auto qualifiers = trim_horizontal(header.substr(0, amp));
    const auto space = qualifiers.find_first_of(" \t");
    if (space == qualifiers.npos || qualifiers.substr(0, space) != "const" ||
        trim_horizontal(qualifiers.substr(space)) != "auto")
        return std::nullopt;

    const auto item = trim_horizontal(header.substr(amp + 1, colon - amp - 1));
    const auto range = trim_horizontal(header.substr(colon + 1));
    if (!is_identifier(item) || !is_member_path(range))
        return std::nullopt;
    return RangeLoop{item, range};
}

bool is_condition_term(std::string_view value)
{
    if (is_member_path(value))
        return true;
    constexpr std::string_view suffix = ".empty()";
    if (!value.ends_with(suffix))
        return false;
    value.remove_suffix(suffix.size());
    if (value.starts_with('!'))
        value = trim_horizontal(value.substr(1));
    return is_member_path(value);
}

class ControlBlocks
{
    struct Block
    {
        std::string_view closer;
        std::size_t line;
        std::string_view item;
    };
    std::vector<Block> open_;
    std::string_view source_name_;

    [[noreturn]] void fail(std::size_t line, std::string_view message) const
    {
        throw std::runtime_error(std::format("{}:{}: {}", source_name_, line, message));
    }

    // The generated binding cannot shadow the writer or page model, even for a template item named "out".
    static std::string item_name(std::size_t depth) { return std::format("item_{}", depth); }

  public:
    explicit ControlBlocks(std::string_view source_name) : source_name_(source_name) {}

    bool empty() const noexcept { return open_.empty(); }

    std::string value(std::string_view expression, std::string_view keyword, std::size_t line) const
    {
        if (is_member_path(expression) || is_identifier(expression))
        {
            const auto root = expression.substr(0, expression.find('.'));
            const auto members = expression.substr(root.size());
            if (root == "post" && !members.empty())
                return std::string(expression);
            for (auto i = open_.size(); i > 0; --i)
            {
                if (open_[i - 1].item == root)
                    return item_name(i - 1).append(members);
            }
            if (keyword == "@include" && expression == "post")
                return "post";
            fail(line, std::format("unknown loop variable '{}'", expression));
        }
        fail(line, std::format("expected {}(post.member) or a loop variable", keyword));
    }

    std::string statement(std::string_view keyword, std::string_view argument, std::size_t line)
    {
        if (keyword == "@endif" || keyword == "@endfor")
        {
            if (!argument.empty())
                fail(line, std::format("unexpected text after {}", keyword));
            if (open_.empty())
                fail(line, std::format("unmatched {}", keyword));
            if (keyword != open_.back().closer)
                fail(line, std::format("expected {} for block on line {}, got {}", open_.back().closer,
                                       open_.back().line, keyword));
            open_.pop_back();
            return "}";
        }

        std::string_view header;
        if (argument.starts_with('(') && argument.ends_with(')'))
            header = trim_horizontal(argument.substr(1, argument.size() - 2));
        if (keyword == "@for")
        {
            const auto loop = parse_range_loop(header);
            if (!loop)
                fail(line, "expected @for (const auto& item : post.member)");
            const auto range = value(loop->range, keyword, line);
            const auto variable = item_name(open_.size());
            open_.push_back({"@endfor", line, loop->item});
            return std::format("for (const auto& {} : {}) {{", variable, range);
        }
        if (keyword == "@if")
        {
            std::vector<std::string> terms;
            for (auto part : header | std::views::split(std::string_view{"||"}))
            {
                auto term = trim_horizontal(std::string_view(part));
                if (!is_condition_term(term))
                    fail(line, "expected @if (post.member) or a member emptiness check");
                const bool negate = term.starts_with('!');
                if (negate)
                    term = trim_horizontal(term.substr(1));
                const bool empty = term.ends_with(".empty()");
                if (empty)
                    term.remove_suffix(std::string_view(".empty()").size());
                terms.push_back((negate ? "!" : "") + value(term, keyword, line) + (empty ? ".empty()" : ""));
            }
            if (terms.empty())
                fail(line, "expected @if (post.member) or a member emptiness check");
            open_.push_back({"@endif", line, {}});
            return std::format("if ({}) {{", terms | std::views::join_with(std::string_view{" || "}) |
                                             std::ranges::to<std::string>());
        }
        fail(line, std::format("{} is not supported", keyword));
    }

    void finish() const
    {
        if (!open_.empty())
            fail(open_.back().line, std::format("missing {}", open_.back().closer));
    }
};

std::string partial_call(std::string_view arguments, const ControlBlocks& blocks,
                         const PostPartial* caller, std::string_view source_name, std::size_t line)
{
    std::string_view name;
    std::string_view model;
    if (arguments.starts_with('(') && arguments.ends_with(')'))
    {
        const auto parameters = arguments.substr(1, arguments.size() - 2);
        const auto comma = parameters.find(',');
        if (comma != parameters.npos)
        {
            name = trim_horizontal(parameters.substr(0, comma));
            model = trim_horizontal(parameters.substr(comma + 1));
        }
    }
    if (!is_identifier(name) || !(is_identifier(model) || is_member_path(model)))
        throw std::runtime_error(std::format("{}:{}: expected @include(name, model)", source_name, line));
    if (caller && caller->name == name)
        throw std::runtime_error(std::format("{}:{}: partial '{}' includes itself", source_name, line, name));
    return std::format("render_partial_{}(out, {});", name, blocks.value(model, "@include", line));
}
}

std::string compile_post_template(std::string_view source, std::string_view source_name,
                                  PostTemplate target)
{
    const auto* partial = std::get_if<PostPartial>(&target);
    const bool is_layout = std::holds_alternative<PostLayout>(target);
    std::string code =
        "module formlight.folio.theme_pages;\n"
        "import std;\n"
        "namespace formlight::folio {\n";
    if (partial)
    {
        if (!is_identifier(partial->model))
            throw std::runtime_error(std::format("{}: invalid partial model", source_name));
        if (!is_identifier(partial->name))
            throw std::runtime_error(std::format("{}: invalid partial name '{}'", source_name, partial->name));
        code += std::format("void render_partial_{}(HtmlWriter& out, const {}& post) {{\n", partial->name, partial->model);
    }
    else if (is_layout)
        code += "void render_layout(HtmlWriter& out, const PageLayout& post, const std::function<void()>& body) {\n";
    else
        code += "void render_partial_post(HtmlWriter& out, const Post& post) {\n";
    code += "    using namespace std::string_view_literals;\n";

    const auto filename = cpp_string_literal(source_name);
    std::vector<ContentDirective> content_directives;
    ControlBlocks blocks(source_name);
    std::optional<std::size_t> body_line;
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
            const auto expression = blocks.value(source.substr(start, end - start), keyword, line);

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
        std::string statement;
        if (keyword == "@body")
        {
            if (!is_layout)
                throw std::runtime_error(std::format("{}:{}: @body requires a layout", source_name, line));
            if (!argument.empty())
                throw std::runtime_error(std::format("{}:{}: unexpected text after @body", source_name, line));
            if (!blocks.empty())
                throw std::runtime_error(std::format("{}:{}: @body must be outside control blocks", source_name, line));
            if (body_line)
                throw std::runtime_error(std::format("{}:{}: duplicate @body (first on line {})",
                                                     source_name, line, *body_line));
            body_line = line;
            statement = "body();";
        }
        else if (keyword == "@include")
            statement = partial_call(argument, blocks, partial, source_name, line);
        else
            statement = blocks.statement(keyword, argument, line);
        code += std::format("#line {} {}\n    {}\n", line, filename, statement);

        cursor = next_line == source.npos ? end : end + 1;
        ++line;
    }
    blocks.finish();
    validate_content_positions(source, source_name, content_directives);
    if (is_layout && !body_line)
        throw std::runtime_error(std::format("{}: layout requires one @body", source_name));
    append_literal(code, source.substr(cursor));
    code += "}\n";
    code += "}\n";
    return code;
}
}
