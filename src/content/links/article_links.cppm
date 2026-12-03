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

// Resolve a Markdown href or image src from the source directory to the referring article's published location.
export ArticleLink resolve_article_link(const ArticleRoutes& routes, std::string_view source_page,
                                        const MarkdownReference& reference);

// Decoded, site-relative file paths in the current build.
export using PublishedFiles = std::set<std::string, std::less<>>;

export struct MissingLinkTarget
{
    std::string source_path;
    MarkdownReference reference;
    std::string output_path;

    std::string format() const;
};

// The deployment path is a decoded absolute directory URL path (e.g. "/" or "/blog/").
// Diagnostics retain the order of the supplied references.
export std::vector<MissingLinkTarget> find_missing_link_targets(const ArticleRoutes& routes,
    const PublishedFiles& published_files, std::string_view source_page,
    std::span<const MarkdownReference> references, std::string_view deployment_path = "/");
}
