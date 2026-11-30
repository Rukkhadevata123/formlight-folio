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

std::size_t next_interpolation(std::string_view source)
{
    for (auto at = source.find('@'); at != std::string_view::npos; at = source.find('@', at + 1))
    {
        const auto rest = source.substr(at);
        if (rest.starts_with("@(") || rest.starts_with("@raw("))
            return at;
    }
    return std::string_view::npos;
}
}

std::string compile_post_template(std::string_view source, std::string_view source_name)
{
    validate_raw_positions(source, source_name);
    std::string code =
        "module formlight.folio.post;\n"
        "import std;\n"
        "namespace formlight::folio {\n"
        "void render_post(HtmlWriter& out, const Post& post) {\n"
        "    using namespace std::string_view_literals;\n";

    const auto filename = cpp_string_literal(source_name);
    std::size_t line = 1;
    while (!source.empty())
    {
        const auto marker = next_interpolation(source);
        const auto literal = source.substr(0, marker);
        if (!literal.empty())
        {
            code += "    out.append_literal(" + cpp_string_literal(literal) + "sv);\n";
            line += static_cast<std::size_t>(std::ranges::count(literal, '\n'));
        }
        if (marker == std::string_view::npos)
            break;

        source.remove_prefix(marker);
        const bool raw = source.starts_with("@raw(");
        const std::string_view opener = raw ? "@raw(" : "@(";
        source.remove_prefix(opener.size());
        const auto end = source.find_first_of(")\r\n");
        if (end == std::string_view::npos || source[end] != ')')
            throw std::runtime_error(std::format("{}:{}: unterminated interpolation", source_name, line));

        const auto expression = source.substr(0, end);
        if (!is_post_member(expression))
            throw std::runtime_error(std::format("{}:{}: expected {}post.member)", source_name, line, opener));

        const auto writer_method = raw ? "append_raw" : "append_html";
        code += std::format("#line {} {}\n    out.{}({});\n", line, filename, writer_method, expression);
        source.remove_prefix(end + 1);
    }
    code += "}\n}\n";
    return code;
}
}
