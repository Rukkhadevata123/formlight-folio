export module formlight.folio.site_pages;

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

export struct SitePageOptions
{
    bool include_drafts = false;
    std::string deployment_path = "/";
    std::set<std::string, std::less<>> additional_files; // Other known link targets without a source file.
    StaticFilePaths static_files;
};

export struct SitePages
{
    std::map<std::string, std::string, std::less<>> html_by_path;
    std::vector<LinkTargetDiagnostic> diagnostics;
};

export using SitePageError = std::variant<FrontmatterError, std::string, SiteConfigError>;

// Includes generated home pages alongside published articles and ordinary pages.
// Diagnostics are ordered by source path, then by reference position within the page.
export std::expected<SitePages, SitePageError> build_site_pages(
    std::span<const ArticleSource> sources, const SitePageOptions& options = {}, const SiteConfig& config = {});

// Read content/, generate the home listing and register the optional static/ tree at the published site root.
export std::expected<SitePages, SitePageError> build_site_pages_from_site(
    const std::filesystem::path& site_root, SitePageOptions options = {});

// Site rendering shares these helpers between the article and home page implementations.
std::vector<std::string> home_page_paths(std::size_t article_count, std::size_t page_size);
struct ListedArticle
{
    const ArticleFrontmatter* page;
    std::string sort_href;
    std::uint64_t reading_minutes;
};
void render_home_pages(SitePages& result, PublishedTargets& targets, std::span<ListedArticle> articles,
                       std::span<const std::string> paths, const SiteConfig& site);

// A directory build also supplies the on-disk static files available for publication.
export struct SiteOutput
{
    SitePages pages;
    StaticFilePaths static_files;
};

export std::expected<SiteOutput, SitePageError> build_site_output(
    const std::filesystem::path& site_root, SitePageOptions options);
}
