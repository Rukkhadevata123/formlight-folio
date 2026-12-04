export module formlight.folio.article_pages;

export import formlight.folio.link_diagnostics;
export import formlight.folio.frontmatter;
import std;

namespace formlight::folio
{
export struct ArticleSource
{
    std::string path; // Normalized, content-relative Markdown filename.
    std::string markdown;
};

export struct ArticlePageOptions
{
    bool include_drafts = false;
    std::string deployment_path = "/";
    std::set<std::string, std::less<>> additional_files; // Other known link targets without a source file.
    StaticFilePaths static_files;
};

export struct ArticlePages
{
    std::map<std::string, std::string, std::less<>> html_by_path;
    std::vector<LinkTargetDiagnostic> diagnostics;
};

export using ArticlePageError = std::variant<FrontmatterError, std::string>;

// Diagnostics are ordered by source path, then by reference position within the page.
export std::expected<ArticlePages, ArticlePageError> build_article_pages(
    std::span<const ArticleSource> sources, const ArticlePageOptions& options = {});

// Read articles from content/ and register the optional static/ tree at the published site root.
export std::expected<ArticlePages, ArticlePageError> build_article_pages_from_site(
    const std::filesystem::path& site_root, ArticlePageOptions options = {});

struct SiteOutput
{
    ArticlePages pages;
    StaticFilePaths static_files; // Files discovered on disk and available to copy.

    // Views borrow this build's article and static path strings in manifest order.
    std::vector<std::string_view> manifest_entries(const std::filesystem::path& manifest) const &;
};

std::expected<SiteOutput, ArticlePageError> build_site_output(
    const std::filesystem::path& site_root, ArticlePageOptions options);

export struct PublicationPlan
{
    std::vector<std::string> added;
    std::vector<std::string> retained; // Present in both publications, even if the contents changed.
    std::vector<std::string> stale;
};

struct PublicationPreflight
{
    std::filesystem::path manifest;
    bool previously_published;
    PublicationPlan plan;
};

PublicationPreflight inspect_publication(const SiteOutput& site, const std::filesystem::path& manifest,
                                         const std::filesystem::path& output_directory);
std::filesystem::file_status output_path_status(const std::filesystem::path& output, const std::filesystem::path& relative);
void commit_staged_publication(const std::filesystem::path& staging, const std::filesystem::path& output,
                               const PublicationPreflight& preflight);
std::filesystem::path begin_publication(const std::filesystem::path& output, const PublicationPreflight& preflight);
void record_staged_additions(const std::filesystem::path& staging, const PublicationPreflight& preflight);
void finish_publication(const std::filesystem::path& staging, const std::filesystem::path& manifest);
void recover_publication(const std::filesystem::path& output, const std::filesystem::path& manifest);
std::filesystem::path pending_publication_path(std::filesystem::path manifest);

// Compare output-relative UTF-8 paths with the last successful manifest without writing to disk.
export std::expected<PublicationPlan, ArticlePageError> plan_site_publication(
    const std::filesystem::path& site_root, const std::filesystem::path& output_directory, ArticlePageOptions options = {});

// Update owned files and commit the sibling manifest after all outputs have been installed.
export std::expected<std::vector<LinkTargetDiagnostic>, ArticlePageError> publish_site(
    const std::filesystem::path& site_root, const std::filesystem::path& output_directory, ArticlePageOptions options = {});
}
