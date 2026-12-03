module;
#include <toml++/toml.hpp>

module formlight.folio.site_config;
import formlight.folio.config_file;
import formlight.folio.content_urls;
import formlight.folio.toml_values;
import std;

namespace formlight::folio
{
std::expected<ThemeConfig, SiteConfigError> load_theme_config(const std::filesystem::path& path)
{
    auto file = read_config_file(path);
    if (!file)
        return std::unexpected(std::move(file.error()));

    static constexpr std::string_view sections[]{"brand", "hero", "profile", "sidebar", "footer"};
    for (const auto& [key, node] : file->root)
        if (!std::ranges::contains(sections, key.str()))
            return file->error_at(key.source().begin, std::format("unknown theme configuration field: {}", key.str()));

    ThemeConfig theme;
    const auto* brand = file->root.get("brand");
    if (!brand)
        return theme;
    if (!brand->is_table())
        return file->error_at(brand->source().begin, "brand must be a table");
    for (const auto& [key, value] : *brand->as_table())
    {
        const auto field = key.str();
        if (field != "text" && field != "image")
            return file->error_at(key.source().begin, std::format("unknown theme configuration field: brand.{}", field));
        const auto text = trimmed_toml_string(value);
        if (!text)
            return file->error_at(value.source().begin, std::format("brand.{} must be a string", field));
        if (text->empty())
            continue;
        if (field == "text")
            theme.brand.text = *text;
        else
        {
            theme.brand.image = normalize_navigation_link(*text);
            if (!theme.brand.image)
                return file->error_at(value.source().begin,
                                      "brand.image must be a site-relative path or HTTP(S) URL without credentials");
        }
    }
    return theme;
}
} // namespace formlight::folio
