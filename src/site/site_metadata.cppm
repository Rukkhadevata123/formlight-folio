export module formlight.folio.site_metadata;

import formlight.folio.article_listing;
import formlight.folio.article_routes;
import formlight.folio.site_config;
import std;

namespace formlight::folio
{
export inline constexpr std::string_view feed_path = "feed.xml";

// The caller supplies a configured site URL and the published listing paths (excluding 404).
export std::expected<std::map<std::string, std::string>, std::string> make_site_xml(
    const SiteConfig& site, ArticleList ordered_articles, std::span<const std::string> listings,
    const ArticleFrontmatterByPath& pages);
}
