module formlight.folio.template_compiler;

import std;

namespace formlight::folio
{
namespace
{
std::size_t after_tag(std::string_view html, std::size_t cursor)
{
    char quote = 0;
    for (; cursor < html.size(); ++cursor)
    {
        const char c = html[cursor];
        if (quote != 0)
        {
            if (c == quote)
                quote = 0;
        }
        else if (c == '"' || c == '\'')
            quote = c;
        else if (c == '>')
            return cursor + 1;
    }
    return html.size();
}

std::size_t after_delimiter(std::string_view html, std::size_t start, std::string_view delimiter)
{
    const auto end = html.find(delimiter, start);
    return end == html.npos ? html.size() : end + delimiter.size();
}

// Raw-text and escapable raw-text elements do not accept HTML fragment children.
std::size_t after_text_element(std::string_view html, std::size_t start, std::string_view tag)
{
    const std::string closing = "</" + std::string(tag);
    for (auto pos = html.find(closing, start); pos != html.npos; pos = html.find(closing, pos + closing.size()))
    {
        const auto tail = html.substr(pos + closing.size());
        if (tail.find_first_of(" \t\r\n\f/>") == 0)
            return after_tag(html, pos + closing.size());
    }
    return html.size();
}
}

void validate_content_positions(std::string_view source, std::string_view source_name,
                                std::span<const ContentDirective> directives)
{
    if (directives.empty())
        return;

    // HTML tag names are ASCII case-insensitive; keep byte offsets identical to the template.
    std::string folded(source);
    for (char& c : folded)
    {
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
    }
    const std::string_view html = folded;
    const auto reject = [&](ContentDirective directive) {
        const auto line = 1 + std::ranges::count(source.substr(0, directive.offset), '\n');
        throw std::runtime_error(std::format("{}:{}: {} requires HTML element content", source_name, line,
                                             directive.keyword));
    };

    unsigned foreign_depth = 0;
    for (auto open = html.find('<'); !directives.empty(); )
    {
        const auto directive = directives.front();
        if (directive.offset < open)
        {
            if (foreign_depth != 0)
                reject(directive);
            directives = directives.subspan(1);
            continue;
        }

        auto tail = html.substr(open + 1);
        const bool closing = tail.starts_with('/');
        if (closing)
            tail.remove_prefix(1);

        auto end = open + 1;
        if (tail.starts_with("!--"))
            end = after_delimiter(html, open + 4, "-->");
        else if (tail.starts_with("![cdata["))
            end = after_delimiter(html, open + 9, "]]>");
        else if (tail.starts_with('!') || tail.starts_with('?'))
            end = after_tag(html, end);
        else if (!tail.empty() && tail.front() >= 'a' && tail.front() <= 'z')
        {
            const auto tag = tail.substr(0, tail.find_first_of(" \t\r\n\f/>"));
            end = after_tag(html, end);
            constexpr std::string_view text_elements[] = {
                "script", "style", "title", "textarea", "iframe", "xmp", "noembed", "noframes", "noscript"
            };
            if (tag == "svg" || tag == "math")
            {
                if (closing && foreign_depth != 0)
                    --foreign_depth;
                else if (!closing && html[end - 2] != '/')
                    ++foreign_depth;
            }
            else if (!closing && foreign_depth == 0 && tag == "plaintext")
                end = html.size();
            else if (!closing && std::ranges::contains(text_elements, tag) &&
                     (foreign_depth == 0 || html[end - 2] != '/'))
                end = after_text_element(html, end, tag);
        }

        if (directive.offset < end)
            reject(directive);
        open = html.find('<', end);
    }
}
}
