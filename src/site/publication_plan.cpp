module formlight.folio.article_pages;
import formlight.folio.output_manifest;
import std;

namespace formlight::folio
{
namespace fs = std::filesystem;

std::vector<std::string_view> SiteOutput::manifest_entries(const fs::path& manifest) const &
{
    std::vector<std::string_view> files;
    files.reserve(pages.html_by_path.size() + static_files.size());
    std::ranges::merge(pages.html_by_path | std::views::keys, static_files, std::back_inserter(files));
    validate_manifest_entries(manifest, files);
    return files;
}

std::expected<PublicationPlan, ArticlePageError> plan_site_publication(
    const fs::path& site_root, const fs::path& output_directory, ArticlePageOptions options)
{
    auto site = build_site_output(site_root, std::move(options));
    if (!site)
        return std::unexpected(std::move(site.error()));
    try
    {
        const auto manifest = output_manifest_path(site_root, output_directory);
        auto previous = read_output_manifest(manifest).value_or(OutputManifest{});
        PublicationPlan plan;
        for (const auto name : site->manifest_entries(manifest))
        {
            fs::path path(std::u8string(name.begin(), name.end()));
            if (previous.erase(path.make_preferred()))
                plan.retained.emplace_back(name);
            else
                plan.added.emplace_back(name);
        }

        for (const auto& path : previous)
        {
            const auto name = path.generic_u8string();
            plan.stale.emplace_back(name.begin(), name.end());
        }
        std::ranges::sort(plan.stale);
        return plan;
    }
    catch (const std::exception& error)
    {
        return std::unexpected(std::string(error.what()));
    }
}
}
