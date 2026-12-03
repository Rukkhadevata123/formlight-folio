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

// Decoded element IDs by published file. An absent page has no anchor inventory.
export using PageAnchors = std::map<std::string, std::set<std::string, std::less<>>, std::less<>>;

// Collect fragment targets from the final static page, after layout and partial rendering.
export std::set<std::string, std::less<>> read_html_anchors(std::string_view html);

export struct MissingAnchor
{
    std::string output_path;
    std::string id;
};

export struct UnpublishedTarget
{
    std::string output_path;
    // Empty for a missing target; otherwise the actual case-sensitive paths in the build.
    std::vector<std::string> published_spellings;
};

export struct OutsideDeployment
{
    std::string host_path;
    std::string deployment_path;
};

export struct InvalidLocalUrl
{
    std::string reason;
};

export struct LinkTargetDiagnostic
{
    std::string source_path;
    MarkdownReference reference;
    std::variant<UnpublishedTarget, OutsideDeployment, InvalidLocalUrl, MissingAnchor> target;

    std::string format() const;
};

// The deployment path is a decoded absolute directory URL path (e.g. "/" or "/blog/").
// Diagnostics retain the order of the supplied references.
export std::vector<LinkTargetDiagnostic> check_link_targets(const ArticleRoutes& routes,
    const PublishedFiles& published_files, std::string_view source_page,
    std::span<const MarkdownReference> references, std::string_view deployment_path = "/", const PageAnchors& page_anchors = {});
}
