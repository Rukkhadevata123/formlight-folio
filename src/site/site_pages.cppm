export module formlight.folio.site_pages;

export import formlight.folio.link_diagnostics;
export import formlight.folio.frontmatter;
export import formlight.folio.site_assets;
export import formlight.folio.site_config;
import std;

namespace formlight::folio
{
export struct ArticleSource
{
    std::string path; // Normalized, content-relative Markdown filename.
    std::string markdown;
};

export struct SiteBuildOptions
{
    bool include_drafts = false;
    std::string deployment_path = "/";
    std::optional<std::string> url_override; // Directory URL returned by normalize_site_url.
};

// Caller-supplied paths do not cause files to be copied from disk.
export struct SiteFileInputs
{
    StaticFilePaths additional_files; // Known link targets only.
    StaticFilePaths static_files; // Also reserve their published paths.
};

FingerprintedFile fingerprint_file(std::string_view filename, std::string bytes);
std::string_view find_static_file(const StaticFilePaths& files, std::string_view filename);

struct SearchDocument
{
    std::string_view title, text, url;
    std::span<const std::string> tags;
};

FingerprintedFile make_search_index(std::vector<SearchDocument> documents);

export struct SitePages
{
    std::map<std::string, std::string, std::less<>> html_by_path;
    std::map<std::string, std::string> xml_by_path;
    std::optional<FingerprintedFile> search_index;
    std::optional<FingerprintedFile> theme_stylesheet;
    std::vector<SiteAsset> custom_assets;
    // Embedded output paths and bytes have static storage duration.
    std::map<std::string_view, std::string_view> assets;
    std::vector<LinkTargetDiagnostic> diagnostics;

    // For custom assets, static/ already reserves the original names.
    void for_each_generated_resource(auto&& visit) const
    {
        for (const auto& [path, xml] : xml_by_path)
            visit(path, xml);
        if (search_index)
            for (const auto path : search_index->paths())
                visit(path, search_index->bytes);
        if (theme_stylesheet)
            visit(theme_stylesheet->path, theme_stylesheet->bytes);
        for (const auto& asset : custom_assets)
            visit(asset.file.path, asset.file.bytes);
    }

    // Names and contents borrow storage in this build or in the embedded theme.
    void for_each_generated_file(auto&& visit) const
    {
        for (const auto& [path, html] : html_by_path)
            visit(path, html);
        for_each_generated_resource(visit);
        for (const auto& asset : custom_assets)
            visit(asset.file.alias, asset.file.bytes);
        for (const auto& [path, bytes] : assets)
            visit(path, bytes);
    }
};

export using SitePageError = std::variant<FrontmatterError, std::string, SiteConfigError>;

// Includes generated home pages alongside published articles and ordinary pages.
// Use build_site_output for configured assets that require reading files from static/.
// Diagnostics are ordered by source path, then by reference position within the page.
export std::expected<SitePages, SitePageError> build_site_pages(
    std::span<const ArticleSource> sources, const SiteBuildOptions& options = {}, const SiteConfig& config = {},
    const SiteFileInputs& files = {});

std::expected<SitePages, SitePageError> render_site_pages(
    std::span<const ArticleSource> sources, const SiteBuildOptions& options, SiteConfig config,
    const SiteFileInputs& files, std::vector<SiteAsset> custom_assets);

// Static files still to copy from disk, alongside the outputs already held in memory.
export struct SiteOutput
{
    std::filesystem::path site_root;
    SitePages pages;
    StaticFilePaths static_files;
    bool strict_links = false;
};

export std::expected<SiteOutput, SitePageError> build_site_output(
    const std::filesystem::path& site_root, const SiteBuildOptions& options = {}, SiteFileInputs files = {});
}
