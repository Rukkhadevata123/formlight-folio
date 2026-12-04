export module formlight.folio.link_diagnostics;

export import formlight.folio.article_routes;
export import formlight.folio.markdown_references;
import std;

namespace formlight::folio
{
export using AnchorIds = std::set<std::string, std::less<>>;
using TargetIndex = std::map<std::string, std::optional<AnchorIds>, std::less<>>;

// Collect fragment targets after rendering the layout and partials.
export AnchorIds read_html_anchors(std::string_view rendered_html);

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

export using LinkTargetIssue = std::variant<UnpublishedTarget, OutsideDeployment, InvalidLocalUrl, MissingAnchor>;

export struct LinkTargetDiagnostic
{
    std::string source_path;
    MarkdownReference reference;
    LinkTargetIssue target;

    std::string format() const;
};

// The index owns decoded output paths. A file without an anchor inventory is still a valid target.
export class PublishedTargets
{
  public:
    void add_file(std::string path);
    void add_page(std::string path, std::string_view rendered_html);

    // The deployment path is a decoded absolute directory URL path. Retains source reference order.
    std::vector<LinkTargetDiagnostic> check_links(const ArticleRoutes& routes, std::string_view source_page,
        std::span<const MarkdownReference> references, std::string_view deployment_path = "/") const;

  private:
    TargetIndex files_;
};
} // namespace formlight::folio
