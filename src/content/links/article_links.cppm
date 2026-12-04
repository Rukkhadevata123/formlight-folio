export module formlight.folio.article_links;

export import formlight.folio.article_routes;
export import formlight.folio.markdown_references;
import std;

namespace formlight::folio
{
export struct ArticleLink
{
    std::string href;
    // Unescaped site-relative candidate for the output checker. An empty path means the site root.
    std::optional<std::string> output_path;
};

export std::string relative_href(std::string_view from_page, std::string_view to_page);
export bool is_markdown_path(std::string_view path);

// Map a decoded, site-relative Markdown source path to its published file.
export void resolve_markdown_output(std::string& path, const ArticleRoutes& routes);

// Resolve a Markdown href or image src from the source directory to the referring article's published location.
export ArticleLink resolve_article_link(const ArticleRoutes& routes, std::string_view source_page,
                                        const MarkdownReference& reference);

} // namespace formlight::folio
