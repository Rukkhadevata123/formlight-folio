module;
#include <toml++/toml.hpp>

module formlight.folio.frontmatter;
import formlight.folio.license_toml;
import formlight.folio.content_urls;
import formlight.folio.output_path;
import formlight.folio.source_text;
import formlight.folio.toml_values;
import std;

namespace formlight::folio
{
namespace
{
FrontmatterError field_error(std::string_view path, std::string_view header, toml::source_position pos,
                             std::string_view message)
{
    const auto column = utf16_column(header, pos.line, pos.column);
    return {std::string(path), std::size_t(pos.line) + 1, column, std::string(message)};
}

bool valid_style_name(std::string_view name)
{
    const auto letter = [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); };
    return !name.empty() && letter(name.front()) && std::ranges::all_of(name.substr(1), [letter](char c) {
        return letter(c) || (c >= '0' && c <= '9') || c == '-' || c == '_';
    });
}

std::expected<std::string, FrontmatterError>
read_output_path(const toml::node& node, std::string_view source_path, std::string_view header)
{
    const auto* text = node.as_string();
    if (!text)
        return std::unexpected(field_error(source_path, header, node.source().begin,
                                           "expected a string path in url"));
    auto path = trim_ascii_space(text->get());
    if (path.starts_with('/'))
        path.remove_prefix(1);
    if (!valid_output_path(path, ".html"))
        return std::unexpected(field_error(source_path, header, node.source().begin,
            "expected a site-relative .html path with portable, unescaped filename segments in url"));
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
        const auto name = trimmed_toml_string(item);
        if (!name)
            return std::unexpected(field_error(source_path, header, item.source().begin,
                                               std::format("{} entries must be strings", key)));
        if (!name->empty() && !std::ranges::contains(names, *name))
            names.emplace_back(*name);
    }
    return names;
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
            auto license = read_license(*node);
            if (!license)
                return std::unexpected(field_error(source_path, header, license.error().position, license.error().message));
            result.license = std::move(*license);
        }
        for (auto [key, field] : {std::pair{"description", &result.description}, {"share_image", &result.share_image}})
        {
            const auto* node = table.get(key);
            if (!node)
                continue;
            const auto value = trimmed_toml_string(*node);
            if (!value)
                return std::unexpected(field_error(source_path, header, node->source().begin,
                                                   std::format("{} must be a string", key)));
            if (!value->empty())
                field->emplace(*value);
        }
        if (result.share_image)
        {
            result.share_image = normalize_share_image(*result.share_image);
            if (!result.share_image)
                return std::unexpected(field_error(source_path, header, table.at("share_image").source().begin,
                    "share_image must be a site-relative path or HTTP(S) URL without credentials or a fragment"));
        }
        if (const auto* style = table.get("style"))
        {
            const auto* name = style->as_string();
            if (!name || !valid_style_name(name->get()))
                return std::unexpected(field_error(source_path, header, style->source().begin,
                    "style must be a string matching [A-Za-z][A-Za-z0-9_-]*"));
            result.style = name->get();
        }
        if (const auto* title = table.get("title"))
        {
            if (!title->is_string())
                return std::unexpected(field_error(source_path, header, title->source().begin, "title must be a string"));
            const auto value = trim_ascii_space(title->as_string()->get());
            if (!value.empty())
                result.title = value;
        }
        if (const auto* url = table.get("url"))
        {
            auto path = read_output_path(*url, source_path, header);
            if (!path)
                return std::unexpected(std::move(path.error()));
            result.output_path = std::move(*path);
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
