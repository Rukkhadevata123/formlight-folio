export module formlight.folio.page_head;

import formlight.folio.article_routes;
import formlight.folio.site_config;
import formlight.folio.site_assets;
import formlight.folio.navigation;
import formlight.folio.theme_pages;
import formlight.folio.theme_assets;
import std;

namespace formlight::folio
{
export struct PageStyle
{
    explicit PageStyle(const ThemeOptions& options);

    std::string classes;
    bool sidebar, profile_in_intro, toc, animation;
};

// All references and views borrow storage owned by the current build.
export struct PageContext
{
    const SiteConfig& site;
    const ArticleRoutes& routes;
    PaletteMenu appearance;
    PageStyle style;
    std::string_view search_index_path, feed_path, theme_stylesheet_path;
    std::span<const SiteAsset> custom_assets;
    std::string_view favicon_path;

    // Publication and page links must agree on the enabled assets.
    auto assets() const
    {
        return theme_assets() | std::views::filter([search = !search_index_path.empty()](const ThemeAsset& asset) {
            return search || (asset.source_path != "assets/search.js" && asset.source_path != "assets/search.css");
        });
    }

    std::string configured_href(std::string_view from, const std::string& link, std::string_view deployment_root = {}) const;
    BrowseNav navigation(std::string_view from, std::span<const NavigationItem> items,
                         std::string_view deployment_root = {}) const;
    PageHead base_head(std::string_view path, std::string_view deployment_root = {}) const;
    PageHead page_head(std::string_view path, std::string_view type,
                       const std::optional<std::string>& description = {},
                       const std::optional<std::string>& image = {}, bool draft = false) const;
};
}
