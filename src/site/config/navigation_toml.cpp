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
        const auto index = navigation.size();
        const auto* table = entry.as_table();
        if (!table)
            return file.error_at(entry.source().begin, std::format("{}[{}] must be a table", field, index));

        NavigationItem item;
        for (const auto& [key, value] : *table)
        {
            const auto key_name = key.str();
            if (key_name != "text" && key_name != "link")
                return file.error_at(key.source().begin, std::format("unknown configuration field: {}[{}].{}", field, index, key_name));
            const auto text = trimmed_toml_string(value);
            if (!text || text->empty())
                return file.error_at(value.source().begin, std::format("{}[{}].{} must be a nonempty string", field, index, key_name));

            if (key_name == "text")
                item.text = *text;
            else
            {
                auto link = normalize_navigation_link(*text);
                if (!link)
                    return file.error_at(value.source().begin,
                                    std::format("{}[{}].link must be a site-relative path or HTTP(S) URL without credentials", field, index));
                item.link = std::move(*link);
            }
        }
        if (item.text.empty() || item.link.empty())
            return file.error_at(entry.source().begin,
                            std::format("{}[{}].{} is required", field, index, item.text.empty() ? "text" : "link"));
        navigation.push_back(std::move(item));
    }
    return navigation;
}
} // namespace formlight::folio
