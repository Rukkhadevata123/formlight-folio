module formlight.folio.publication;
import :transaction;
import formlight.folio.output_manifest;
import formlight.folio.publication_io;
import std;

namespace formlight::folio
{
namespace
{
namespace fs = std::filesystem;

fs::path native_path(std::string_view utf8)
{
    return fs::path(std::u8string(utf8.begin(), utf8.end()));
}

void write_output(const fs::path& target, std::string_view bytes)
{
    fs::create_directories(target.parent_path());
    std::ofstream file(target, std::ios::binary | std::ios::noreplace);
    file << bytes;
    file.close();
    if (!file)
        throw fs::filesystem_error("Could not write output", target, std::make_error_code(std::errc::io_error));
}

void stage_files(const SiteOutput& site, const fs::path& assets, const fs::path& staging)
{
    site.pages.for_each_generated_file([&](std::string_view name, std::string_view bytes) {
        write_output(staging / native_path(name), bytes);
    });
    for (const auto& name : site.static_files)
    {
        const auto relative = native_path(name);
        const auto target = staging / relative;
        fs::create_directories(target.parent_path());
        fs::copy_file(assets / relative, target);
    }
}

} // namespace

std::expected<PublicationPlan, std::string> plan_site_publication(const SiteOutput& site, const fs::path& output_directory)
{
    try
    {
        const auto manifest = output_manifest_path(site.site_root, output_directory);
        if (fs::exists(fs::symlink_status(pending_publication_path(manifest))))
            throw fs::filesystem_error("Publication pending; retry publishing before previewing", manifest,
                                       std::make_error_code(std::errc::operation_in_progress));
        return inspect_publication(site, manifest, output_directory).plan;
    }
    catch (const std::exception& error)
    {
        return std::unexpected(std::string(error.what()));
    }
}

std::expected<void, std::string> publish_site(const SiteOutput& site, const fs::path& output_directory)
{
    try
    {
        const auto manifest = output_manifest_path(site.site_root, output_directory);
        fs::path lock_path = manifest;
        lock_path += ".lock";
        fs::create_directories(manifest.parent_path());
        const PublicationLock lock(lock_path);
        recover_publication(output_directory, manifest);
        const auto preflight = inspect_publication(site, manifest, output_directory);
        const auto staging = begin_publication(output_directory, preflight);
        try
        {
            stage_files(site, site.site_root / "static", staging / "current");
            record_staged_additions(staging, preflight);
        }
        catch (...)
        {
            finish_publication(staging, manifest);
            throw;
        }
        commit_staged_publication(staging, output_directory, preflight);
    }
    catch (const std::exception& error)
    {
        return std::unexpected(std::string(error.what()));
    }
    return {};
}

std::expected<std::vector<LinkTargetDiagnostic>, SitePageError> publish_site(
    const fs::path& site_root, const fs::path& output_directory, const SiteBuildOptions& options)
{
    auto site = build_site_output(site_root, options);
    if (!site)
        return std::unexpected(std::move(site.error()));
    if (auto result = publish_site(*site, output_directory); !result)
        return std::unexpected(std::move(result.error()));
    return std::move(site->pages.diagnostics);
}
} // namespace formlight::folio
