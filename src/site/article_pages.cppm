export module formlight.folio.article_pages;

export import formlight.folio.link_diagnostics;
export import formlight.folio.frontmatter;
export import formlight.folio.site_config;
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

export using ArticlePageError = std::variant<FrontmatterError, std::string, SiteConfigError>;

// Diagnostics are ordered by source path, then by reference position within the page.
export std::expected<ArticlePages, ArticlePageError> build_article_pages(
    std::span<const ArticleSource> sources, const ArticlePageOptions& options = {}, const SiteConfig& config = {});

// Read articles from content/ and register the optional static/ tree at the published site root.
export std::expected<ArticlePages, ArticlePageError> build_article_pages_from_site(
    const std::filesystem::path& site_root, ArticlePageOptions options = {});

// A directory build also supplies the on-disk static files available for publication.
export struct SiteOutput
{
    ArticlePages pages;
    StaticFilePaths static_files;
};

export std::expected<SiteOutput, ArticlePageError> build_site_output(
    const std::filesystem::path& site_root, ArticlePageOptions options);
}
