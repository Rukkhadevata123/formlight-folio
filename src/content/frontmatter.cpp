module;
#include <toml++/toml.hpp>

module formlight.folio.frontmatter;
import formlight.folio.content_urls;
import std;

namespace formlight::folio
{
namespace
{
std::string_view next_line(std::string_view source, std::size_t& offset)
{
    const auto start = offset;
    const auto end = source.find_first_of("\r\n", start);
    if (end == source.npos)
        offset = source.size();
    else
        offset = end + (source.substr(end).starts_with("\r\n") ? 2 : 1);
    return source.substr(start, end - start);
}

std::string_view trim(std::string_view text)
{
    constexpr std::string_view spaces = " \t\r\n\f\v";
    const auto first = text.find_first_not_of(spaces);
    if (first == text.npos)
        return {};
    return text.substr(first, text.find_last_not_of(spaces) - first + 1);
}

char ascii_lower(char c)
{
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c;
}

std::string_view trim_unicode_space(std::string_view text)
{
    // Unicode White_Space also includes ideographic and non-breaking spaces.
    constexpr std::string_view non_ascii_spaces[]{
        "\u0085", "\u00a0", "\u1680", "\u2000", "\u2001", "\u2002", "\u2003", "\u2004", "\u2005", "\u2006",
        "\u2007", "\u2008", "\u2009", "\u200a", "\u2028", "\u2029", "\u202f", "\u205f", "\u3000"
    };
    for (;;)
    {
        text = trim(text);
        const auto size = text.size();
        for (auto space : non_ascii_spaces)
        {
            if (text.starts_with(space))
                text.remove_prefix(space.size());
            if (text.ends_with(space))
                text.remove_suffix(space.size());
        }
        if (text.size() == size)
            return text;
    }
}

bool reserved_device(std::string_view segment)
{
    // Windows device names are reserved even when followed by a file extension.
    std::string stem(segment.substr(0, segment.find('.')));
    std::ranges::transform(stem, stem.begin(), ascii_lower);
    if (stem == "con" || stem == "prn" || stem == "aux" || stem == "nul")
        return true;
    if (!stem.starts_with("com") && !stem.starts_with("lpt"))
        return false;
    const auto number = std::string_view(stem).substr(3);
    return (number.size() == 1 && number.front() >= '1' && number.front() <= '9') ||
           number == "\xc2\xb9" || number == "\xc2\xb2" || number == "\xc2\xb3";
}

bool valid_output_path(std::string_view path)
{
    constexpr std::string_view extension = ".html";
    if (path.size() < extension.size() ||
        !std::ranges::equal(path.substr(path.size() - extension.size()), extension, {}, ascii_lower))
        return false;
    if (path.find_first_of("\\:?#%<>\"|*") != path.npos || contains_url_control(path))
        return false;
    for (auto part : path | std::views::split('/'))
    {
        const std::string_view segment(part);
        if (segment.empty() || segment.ends_with('.') || segment.ends_with(' ') || reserved_device(segment))
            return false;
    }
    return true;
}

FrontmatterError field_error(std::string_view path, std::string_view header, toml::source_position pos,
                             std::string_view message)
{
    std::size_t start = 0;
    for (std::size_t line = 1; line < pos.line && start < header.size(); ++line)
        next_line(header, start);
    const auto text = next_line(header, start);
    // toml++ counts Unicode scalars. Each supplementary scalar adds a second editor column.
    std::size_t column = pos.column;
    std::size_t scalar = 1;
    for (unsigned char byte : text)
    {
        if (scalar >= pos.column)
            break;
        if ((byte & 0xc0) != 0x80)
        {
            ++scalar;
            if (byte >= 0xf0)
                ++column;
        }
    }
    return {std::string(path), std::size_t(pos.line) + 1, column, std::string(message)};
}

std::expected<std::string, FrontmatterError>
read_output_path(const toml::node& node, std::string_view key, std::string_view source_path, std::string_view header)
{
    const auto* text = node.as_string();
    if (!text)
        return std::unexpected(field_error(source_path, header, node.source().begin,
                                           std::format("expected a string path in {}", key)));
    auto path = trim(text->get());
    if (path.starts_with('/'))
        path.remove_prefix(1);
    if (!valid_output_path(path))
        return std::unexpected(field_error(source_path, header, node.source().begin,
            std::format("expected a site-relative .html path with portable, unescaped filename segments in {}", key)));
    return std::string(path);
}

std::expected<std::vector<std::string>, FrontmatterError>
read_names(const toml::table& table, std::string_view key, std::string_view source_path, std::string_view header)
{
    std::vector<std::string> names;
    const auto* node = table.get(key);
    if (!node)
        return names;
    const auto* array = node->as_array();
    if (!array)
        return std::unexpected(field_error(source_path, header, node->source().begin,
                                           std::format("{} must be an array of strings", key)));

    for (const auto& item : *array)
    {
        const auto* value = item.as_string();
        if (!value)
            return std::unexpected(field_error(source_path, header, item.source().begin,
                                               std::format("{} entries must be strings", key)));
        const auto name = trim_unicode_space(value->get());
        if (!name.empty() && !std::ranges::contains(names, name))
            names.emplace_back(name);
    }
    return names;
}

std::expected<ArticleLicense, FrontmatterError>
read_license(const toml::node& node, std::string_view source_path, std::string_view header)
{
    const auto* table = node.as_table();
    if (!table)
        return std::unexpected(field_error(source_path, header, node.source().begin, "license must be a table"));
    if (const auto* enabled = table->get("enabled"))
    {
        const auto* flag = enabled->as_boolean();
        if (!flag)
            return std::unexpected(field_error(source_path, header, enabled->source().begin,
                                               "license.enabled must be a boolean"));
        if (!flag->get())
            return HiddenLicense{};
    }

    const auto* name = table->get("name");
    const auto text = name && name->is_string() ? trim_unicode_space(name->as_string()->get()) : std::string_view{};
    if (text.empty())
        return std::unexpected(field_error(source_path, header, name ? name->source().begin : node.source().begin,
                                           "license.name must be a nonempty string"));
    NamedLicense license{std::string(text), std::nullopt};
    if (const auto* url = table->get("url"))
    {
        if (!url->is_string())
            return std::unexpected(field_error(source_path, header, url->source().begin, "license.url must be a string"));
        license.url = normalize_http_url(trim_unicode_space(url->as_string()->get()));
        if (!license.url)
            return std::unexpected(field_error(source_path, header, url->source().begin,
                                               "license.url must be an absolute HTTP(S) URL without credentials"));
    }
    return license;
}
}

std::expected<ArticleFrontmatter, FrontmatterError> read_frontmatter(std::string_view source_path,
                                                                    std::string_view source)
{
    const auto stem = source_path.substr(0, source_path.find_last_of('.'));
    const auto filename = stem.substr(stem.find_last_of('/') + 1);
    ArticleFrontmatter result{std::string(filename), std::string(stem) + ".html",
                              source.starts_with("\xef\xbb\xbf") ? 3u : 0u};
    std::size_t cursor = result.body_offset;
    if (next_line(source, cursor) != "+++")
        return result;

    // Normalize only the TOML slice. Markdown offsets continue to refer to the caller's original bytes.
    std::string header;
    for (;;)
    {
        if (cursor == source.size())
            return std::unexpected(FrontmatterError{std::string(source_path), 1, 1, "Missing closing +++ delimiter"});
        const auto line = next_line(source, cursor);
        if (line == "+++")
            break;
        header.append(line).push_back('\n');
    }
    result.body_offset = cursor;

    try
    {
        const auto table = toml::parse(header);
        if (const auto* node = table.get("license"))
        {
            auto license = read_license(*node, source_path, header);
            if (!license)
                return std::unexpected(std::move(license.error()));
            result.license = std::move(*license);
        }
        for (auto [key, field] : {std::pair{"description", &result.description}, {"share_image", &result.share_image}})
        {
            const auto* node = table.get(key);
            if (!node)
                continue;
            const auto* text = node->as_string();
            if (!text)
                return std::unexpected(field_error(source_path, header, node->source().begin,
                                                   std::format("{} must be a string", key)));
            const auto value = trim_unicode_space(text->get());
            if (!value.empty())
                field->emplace(value);
        }
        if (result.share_image)
        {
            result.share_image = normalize_share_image(*result.share_image);
            if (!result.share_image)
                return std::unexpected(field_error(source_path, header, table.at("share_image").source().begin,
                    "share_image must be a site-relative path or HTTP(S) URL without credentials or a fragment"));
        }
        if (const auto* title = table.get("title"))
        {
            if (!title->is_string())
                return std::unexpected(field_error(source_path, header, title->source().begin, "title must be a string"));
            const auto value = trim(title->as_string()->get());
            if (!value.empty())
                result.title = value;
        }
        if (const auto* url = table.get("url"))
        {
            auto path = read_output_path(*url, "url", source_path, header);
            if (!path)
                return std::unexpected(std::move(path.error()));
            result.output_path = std::move(*path);
        }
        if (const auto* aliases = table.get("aliases"))
        {
            const auto* array = aliases->as_array();
            if (!array)
                return std::unexpected(field_error(source_path, header, aliases->source().begin,
                                                   "aliases must be an array of paths"));
            for (const auto& item : *array)
            {
                auto path = read_output_path(item, "aliases", source_path, header);
                if (!path)
                    return std::unexpected(std::move(path.error()));
                if (!std::ranges::contains(result.aliases, *path))
                    result.aliases.push_back(std::move(*path));
            }
        }

        for (auto [name, field] : {std::pair{"date", &result.date}, {"updated", &result.updated}})
        {
            const auto* node = table.get(name);
            if (!node)
                continue;
            const auto value = node->value_exact<toml::date>();
            if (!value || value->year == 0)
                return std::unexpected(field_error(source_path, header, node->source().begin,
                    std::format("{} must be a TOML local date in years 0001 through 9999", name)));
            *field = std::chrono::year{value->year} / value->month / value->day;
        }
        if (result.date && result.updated && *result.updated < *result.date)
            return std::unexpected(field_error(source_path, header, table.at("updated").source().begin,
                                               "updated must not be earlier than date"));

        for (auto [key, field] : {std::pair{"tags", &result.tags}, {"category", &result.categories}})
        {
            auto names = read_names(table, key, source_path, header);
            if (!names)
                return std::unexpected(std::move(names.error()));
            *field = std::move(*names);
        }

        for (auto [key, field] : {std::pair{"article", &result.article}, {"draft", &result.draft}, {"star", &result.star}})
        {
            const auto* node = table.get(key);
            if (!node)
                continue;
            const auto* value = node->as_boolean();
            if (!value)
                return std::unexpected(field_error(source_path, header, node->source().begin,
                                                   std::format("{} must be a boolean", key)));
            *field = value->get();
        }
    }
    catch (const toml::parse_error& error)
    {
        return std::unexpected(field_error(source_path, header, error.source().begin, error.description()));
    }
    return result;
}
} // namespace formlight::folio
