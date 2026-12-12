module;
#include <toml++/toml.hpp>

module formlight.folio.navigation_toml;
import formlight.folio.config_file;
import formlight.folio.config_error;
import formlight.folio.content_urls;
import formlight.folio.navigation;
import formlight.folio.toml_values;
import std;

namespace formlight::folio
{
std::expected<NavigationItem, SiteConfigError>
read_navigation_item(const ConfigFile& file, const toml::node& node, std::string_view field)
{
    const auto* table = node.as_table();
    if (!table)
        return file.error_at(node.source().begin, std::format("{} must be a table", field));

    NavigationItem item;
    for (const auto& [key, value] : *table)
    {
        if (key != "text" && key != "link")
            return file.error_at(key.source().begin, std::format("unknown configuration field: {}.{}", field, key.str()));
        const auto text = trimmed_toml_string(value);
        if (!text || text->empty())
            return file.error_at(value.source().begin, std::format("{}.{} must be a nonempty string", field, key.str()));

        if (key == "text")
            item.text = *text;
        else
        {
            auto link = normalize_navigation_link(*text);
            if (!link)
                return file.error_at(value.source().begin,
                    std::format("{}.link must be a site-relative path or HTTP(S) URL without credentials", field));
            item.link = std::move(*link);
        }
    }
    if (item.text.empty() || item.link.empty())
        return file.error_at(node.source().begin, std::format("{}.{} is required", field, item.text.empty() ? "text" : "link"));
    return item;
}

std::expected<std::vector<NavigationItem>, SiteConfigError>
read_navigation(const ConfigFile& file, const toml::node& node, std::string_view field)
{
    const auto* items = node.as_array();
    if (!items)
        return file.error_at(node.source().begin, std::format("{} must be an array", field));

    std::vector<NavigationItem> navigation;
    navigation.reserve(items->size());
    for (const auto& entry : *items)
    {
        auto item = read_navigation_item(file, entry, std::format("{}[{}]", field, navigation.size()));
        if (!item)
            return std::unexpected(std::move(item.error()));
        navigation.push_back(std::move(*item));
    }
    return navigation;
}
} // namespace formlight::folio
