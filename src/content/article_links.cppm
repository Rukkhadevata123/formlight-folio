export module formlight.folio.article_links;

export import formlight.folio.markdown_references;
import std;

namespace formlight::folio
{
// Keys and values are normalized, unescaped UTF-8 paths relative to their respective site roots.
export using ArticleRoutes = std::map<std::string, std::string, std::less<>>;

export struct ArticleLink
{
    std::string href;
    // Candidate for the output checker, including the default .html path for an unknown .md target.
    std::optional<std::string> output_path;
};

// source_page identifies the referring article in routes.
export ArticleLink resolve_article_link(const ArticleRoutes& routes, std::string_view source_page,
                                        const MarkdownReference& reference);
}
