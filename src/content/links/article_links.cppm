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
    // Unescaped site-relative candidate for the output checker. An empty path means the site root.
    std::optional<std::string> output_path;
};

// Resolve a Markdown href or image src from the source directory to the referring article's published location.
export ArticleLink resolve_article_link(const ArticleRoutes& routes, std::string_view source_page,
                                        const MarkdownReference& reference);
}
