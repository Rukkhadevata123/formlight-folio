export module formlight.folio.article_routes;

import formlight.folio.frontmatter;
import std;

namespace formlight::folio
{
// Both maps are keyed by normalized, content-relative Markdown source paths.
export using ArticleFrontmatterByPath = std::map<std::string, ArticleFrontmatter, std::less<>>;
export using ArticleRoutes = std::map<std::string, std::string, std::less<>>;
// Each path is relative to static/ and is also the file's published path.
export using StaticFilePaths = std::set<std::string, std::less<>>;

export ArticleRoutes collect_article_routes(const ArticleFrontmatterByPath& pages);
export std::expected<void, std::string> validate_output_paths(const ArticleFrontmatterByPath& pages, bool include_drafts,
                                                               const StaticFilePaths& static_files,
                                                               std::span<const std::string> generated_pages,
                                                               std::span<const std::string_view> theme_paths);

// Keep every article addressable. Check published articles and static files for output conflicts.
export std::expected<ArticleRoutes, std::string> make_article_routes(const ArticleFrontmatterByPath& pages,
                                                                     bool include_drafts = false,
                                                                     const StaticFilePaths& static_files = {},
                                                                     std::span<const std::string> generated_pages = {},
                                                                     std::span<const std::string_view> theme_paths = {});
}
