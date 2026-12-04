module formlight.folio.article_pages;
import formlight.folio.output_manifest;
import formlight.folio.output_path;
import formlight.folio.publication_io;
import std;

namespace formlight::folio
{
namespace
{
namespace fs = std::filesystem;

fs::path reserve_staging(const fs::path& output, const PublicationPreflight& preflight)
{
    fs::create_directories(output);
    if (!preflight.previously_published && !fs::is_empty(output))
        throw fs::filesystem_error("Expected an empty output directory", output,
                                   std::make_error_code(std::errc::invalid_argument));
    for (;;)
    {
        const fs::path name(std::format(".folio-build-{:x}", std::random_device{}()));
        const auto collides = [&](const std::string& file) {
            const auto first = std::string_view(file).substr(0, file.find('/'));
            return compare_output_paths(name, fs::path(std::u8string(first.begin(), first.end()))) == 0;
        };
        const auto& plan = preflight.plan;
        if (std::ranges::any_of(plan.added, collides) || std::ranges::any_of(plan.retained, collides) ||
            std::ranges::any_of(plan.stale, collides))
            continue;
        if (fs::create_directory(output / name))
            return output / name;
    }
}

fs::path native_path(std::string_view utf8)
{
    return fs::path(std::u8string(utf8.begin(), utf8.end()));
}

void stage_files(const SiteOutput& site, const fs::path& assets, const fs::path& staging)
{
    for (const auto& [name, html] : site.pages.html_by_path)
    {
        const auto target = staging / native_path(name);
        fs::create_directories(target.parent_path());
        std::ofstream file(target, std::ios::binary | std::ios::noreplace);
        file << html;
        file.close();
        if (!file)
            throw fs::filesystem_error("Could not write article", target, std::make_error_code(std::errc::io_error));
    }
    for (const auto& name : site.static_files)
    {
        const auto relative = native_path(name);
        const auto target = staging / relative;
        fs::create_directories(target.parent_path());
        fs::copy_file(assets / relative, target);
    }
}

} // namespace

std::expected<std::vector<LinkTargetDiagnostic>, ArticlePageError> publish_site(
    const fs::path& site_root, const fs::path& output_directory, ArticlePageOptions options)
{
    auto site = build_site_output(site_root, std::move(options));
    if (!site)
        return std::unexpected(std::move(site.error()));
    try
    {
        const auto manifest = output_manifest_path(site_root, output_directory);
        fs::path lock_path = manifest;
        lock_path += ".lock";
        fs::create_directories(manifest.parent_path());
        const PublicationLock lock(lock_path);
        const auto preflight = inspect_publication(*site, manifest, output_directory);
        const auto staging = reserve_staging(output_directory, preflight);
        try
        {
            stage_files(*site, site_root / "static", staging / "current");
        }
        catch (...)
        {
            fs::remove_all(staging);
            throw;
        }
        commit_staged_publication(staging, output_directory, preflight);
    }
    catch (const std::exception& error)
    {
        return std::unexpected(std::string(error.what()));
    }
    return std::move(site->pages.diagnostics);
}
} // namespace formlight::folio
