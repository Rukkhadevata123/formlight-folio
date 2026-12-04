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

export struct FingerprintedFile
{
    std::string alias, path, bytes;
    std::array<std::string_view, 2> paths() const & { return {alias, path}; }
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
    FingerprintedFile search_index;
    std::optional<FingerprintedFile> custom_stylesheet;
    // Embedded output paths and bytes have static storage duration.
    std::map<std::string_view, std::string_view> assets;
    std::vector<LinkTargetDiagnostic> diagnostics;

    // Names and contents borrow storage in this build or in the embedded theme.
    void for_each_generated_file(auto&& visit) const
    {
        for (const auto& [path, html] : html_by_path)
            visit(path, html);
        for (const auto& [path, xml] : xml_by_path)
            visit(path, xml);
        for (const auto path : search_index.paths())
            visit(path, search_index.bytes);
        if (custom_stylesheet)
            for (const auto path : custom_stylesheet->paths())
                visit(path, custom_stylesheet->bytes);
        for (const auto& [path, bytes] : assets)
            visit(path, bytes);
    }
};

export using SitePageError = std::variant<FrontmatterError, std::string, SiteConfigError>;

// Includes generated home pages alongside published articles and ordinary pages.
// Diagnostics are ordered by source path, then by reference position within the page.
export std::expected<SitePages, SitePageError> build_site_pages(
    std::span<const ArticleSource> sources, const SitePageOptions& options = {}, const SiteConfig& config = {});

std::expected<SitePages, SitePageError> render_site_pages(
    std::span<const ArticleSource> sources, const SitePageOptions& options, const SiteConfig& config,
    std::optional<FingerprintedFile> custom_stylesheet);

// Read content/, generate the home listing and register the optional static/ tree at the published site root.
export std::expected<SitePages, SitePageError> build_site_pages_from_site(
    const std::filesystem::path& site_root, SitePageOptions options = {});

// Static files still to copy from disk, alongside the outputs already held in memory.
export struct SiteOutput
{
    SitePages pages;
    StaticFilePaths static_files;
};

export std::expected<SiteOutput, SitePageError> build_site_output(
    const std::filesystem::path& site_root, SitePageOptions options);
}
