export module formlight.folio.publication;

export import :transaction;
export import formlight.folio.site_pages;
import std;

namespace formlight::folio
{
// Compare output-relative UTF-8 paths with the last successful manifest without writing to disk.
export std::expected<PublicationPlan, SitePageError> plan_site_publication(
    const std::filesystem::path& site_root, const std::filesystem::path& output_directory, SitePageOptions options = {});

// Update owned files and commit the sibling manifest after all outputs have been installed.
export std::expected<std::vector<LinkTargetDiagnostic>, SitePageError> publish_site(
    const std::filesystem::path& site_root, const std::filesystem::path& output_directory, SitePageOptions options = {});
}
