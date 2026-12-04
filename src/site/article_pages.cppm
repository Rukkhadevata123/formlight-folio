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
};

std::expected<SiteOutput, ArticlePageError> build_site_output(
    const std::filesystem::path& site_root, ArticlePageOptions options);

void write_initial_manifest(const std::filesystem::path& output_directory, std::vector<std::string_view> files);

// Publish into a new or empty directory; the sibling .<directory>.folio-manifest.json records success.
export std::expected<std::vector<LinkTargetDiagnostic>, ArticlePageError> publish_site(
    const std::filesystem::path& site_root, const std::filesystem::path& output_directory, ArticlePageOptions options = {});
}
