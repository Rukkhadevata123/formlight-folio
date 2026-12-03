module formlight.folio.article_links;
import formlight.folio.html_entities;
import std;

namespace formlight::folio
{
namespace
{
constexpr std::string_view space = " \t\n\r\f";

char ascii_lower(char ch)
{
    return ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch + ('a' - 'A')) : ch;
}

bool same_name(std::string_view left, std::string_view right)
{
    return std::ranges::equal(left, right, {}, ascii_lower, ascii_lower);
}

std::string_view take_until(std::string_view& input, std::string_view delimiters)
{
    const auto part = input.substr(0, input.find_first_of(delimiters));
    input.remove_prefix(part.size());
    return part;
}

void skip_space(std::string_view& input)
{
    input.remove_prefix(std::min(input.size(), input.find_first_not_of(space)));
}

void skip_through(std::string_view& input, std::string_view delimiter)
{
    const auto end = input.find(delimiter);
    input.remove_prefix(end == input.npos ? input.size() : end + delimiter.size());
}

std::string_view attribute_value(std::string_view& input)
{
    skip_space(input);
    if (!input.starts_with('='))
        return {};
    input.remove_prefix(1);
    skip_space(input);
    if (!input.starts_with('"') && !input.starts_with('\''))
        return take_until(input, " \t\n\r\f>");

    const auto quote = input.substr(0, 1);
    input.remove_prefix(1);
    const auto value = take_until(input, quote);
    if (!input.empty())
        input.remove_prefix(1);
    return value;
}

struct Attributes
{
    std::optional<std::string_view> id;
    std::optional<std::string_view> name;
};

std::optional<Attributes> read_attributes(std::string_view& input)
{
    Attributes result;
    while (!input.empty())
    {
        const auto ch = input.front();
        if (ch == '>')
        {
            input.remove_prefix(1);
            return result;
        }
        if (space.contains(ch) || ch == '/')
        {
            input.remove_prefix(1);
            continue;
        }

        // Even a stray '=' starts an attribute name here. Always consume the first byte.
        const auto start = input;
        input.remove_prefix(1);
        take_until(input, " \t\n\r\f=/>");
        const auto key = start.substr(0, start.size() - input.size());
        const auto value = attribute_value(input);
        if (!result.id && same_name(key, "id"))
            result.id = value;
        else if (!result.name && same_name(key, "name"))
            result.name = value;
    }
    return std::nullopt;
}

bool has_text_content(std::string_view tag)
{
    static constexpr std::string_view tags[]{"script", "style", "title", "textarea", "xmp", "iframe",
                                             "noembed", "noframes", "noscript"};
    return std::ranges::any_of(tags, [&](auto name) { return same_name(tag, name); });
}

void skip_text_content(std::string_view& html, std::string_view tag)
{
    while (!html.empty())
    {
        skip_through(html, "</");
        if (html.size() <= tag.size() || !same_name(html.substr(0, tag.size()), tag))
            continue;
        const char boundary = html[tag.size()];
        if (space.contains(boundary) || boundary == '/' || boundary == '>')
        {
            html.remove_prefix(tag.size());
            read_attributes(html);
            return;
        }
    }
}
} // namespace

std::set<std::string, std::less<>> read_html_anchors(std::string_view html)
{
    std::set<std::string, std::less<>> anchors;
    std::size_t template_depth = 0;
    while (!html.empty())
    {
        skip_through(html, "<");
        if (html.starts_with("!--"))
        {
            html.remove_prefix(3);
            skip_through(html, "-->");
            continue;
        }
        if (html.starts_with('!') || html.starts_with('?'))
        {
            skip_through(html, ">");
            continue;
        }

        const bool closing = html.starts_with('/');
        if (closing)
            html.remove_prefix(1);
        if (html.empty() || ascii_lower(html.front()) < 'a' || ascii_lower(html.front()) > 'z')
            continue;
        const auto tag = take_until(html, " \t\n\r\f/>");
        const auto attributes = read_attributes(html);
        if (!attributes)
            break;
        if (closing)
        {
            if (template_depth && same_name(tag, "template"))
                --template_depth;
            continue;
        }

        if (!template_depth)
        {
            if (attributes->id && !attributes->id->empty())
                anchors.insert(decode_html_attribute(*attributes->id));
            if (same_name(tag, "a") && attributes->name && !attributes->name->empty())
                anchors.insert(decode_html_attribute(*attributes->name));
        }
        // The template element itself is in the page; its contents belong to a separate document fragment.
        if (same_name(tag, "template"))
            ++template_depth;
        else if (same_name(tag, "plaintext"))
            break;
        else if (has_text_content(tag))
            skip_text_content(html, tag);
    }
    return anchors;
}
} // namespace formlight::folio
