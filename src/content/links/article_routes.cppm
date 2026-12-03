export module formlight.folio.article_routes;

import formlight.folio.frontmatter;
import std;

namespace formlight::folio
{
// Both maps are keyed by normalized, content-relative Markdown source paths.
export using ArticleFrontmatterByPath = std::map<std::string, ArticleFrontmatter, std::less<>>;
export using ArticleRoutes = std::map<std::string, std::string, std::less<>>;

// Keep every source addressable. Only pages included in this build claim an output file.
export std::expected<ArticleRoutes, std::string> make_article_routes(const ArticleFrontmatterByPath& pages,
                                                                     bool include_drafts = false);
}
