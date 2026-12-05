export module formlight.folio.page_head;

import formlight.folio.article_routes;
import formlight.folio.site_config;
import formlight.folio.navigation;
import formlight.folio.theme_pages;
import std;

namespace formlight::folio
{
// Both references borrow the inputs of the current site build.
export struct PageContext
{
    const SiteConfig& site;
    const ArticleRoutes& routes;
    std::string_view search_index_path, feed_path, custom_stylesheet_path, favicon_path;

    std::string configured_href(std::string_view from, const std::string& link, std::string_view deployment_root = {}) const;
    BrowseNav navigation(std::string_view from, std::span<const NavigationItem> items,
                         std::string_view deployment_root = {}) const;
    PageHead base_head(std::string_view path, std::string_view deployment_root = {}) const;
    PageHead page_head(std::string_view path, std::string_view type,
                       const std::optional<std::string>& description = {},
                       const std::optional<std::string>& image = {}, bool draft = false) const;
};
}
