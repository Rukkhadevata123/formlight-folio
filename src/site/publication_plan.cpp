module formlight.folio.article_pages;
import formlight.folio.output_manifest;
import std;

namespace formlight::folio
{
namespace fs = std::filesystem;

namespace
{
std::string output_name(const fs::path& relative)
{
    const auto utf8 = relative.generic_u8string();
    return {utf8.begin(), utf8.end()};
}
} // namespace

fs::file_status output_path_status(const fs::path& output, const fs::path& relative)
{
    auto parent = output;
    for (const auto& component : relative.parent_path())
    {
        parent /= component;
        const auto status = fs::symlink_status(parent);
        if (status.type() == fs::file_type::not_found)
            return status;
        if (!fs::is_directory(status))
            throw fs::filesystem_error(std::format("Cannot use '{}': expected a directory without links", output_name(relative)),
                                       parent, std::make_error_code(std::errc::not_a_directory));
    }

    return fs::symlink_status(parent / relative.filename());
}

namespace
{
void check_previous_paths(const fs::path& output, const OutputManifest& previous)
{
    for (const auto& relative : previous)
    {
        const auto status = output_path_status(output, relative);
        if (status.type() != fs::file_type::not_found && !fs::is_regular_file(status))
            throw fs::filesystem_error(std::format("Expected a regular file at previous output '{}'", output_name(relative)),
                                       output / relative, std::make_error_code(std::errc::invalid_argument));
    }
}
}

std::vector<std::string_view> SiteOutput::manifest_entries(const fs::path& manifest) const &
{
    std::vector<std::string_view> files;
    files.reserve(pages.html_by_path.size() + static_files.size());
    std::ranges::merge(pages.html_by_path | std::views::keys, static_files, std::back_inserter(files));
    validate_manifest_entries(manifest, files);
    return files;
}

PublicationPreflight inspect_publication(const SiteOutput& site, const fs::path& manifest, const fs::path& output)
{
    auto previous = read_output_manifest(manifest);
    const bool output_exists = fs::exists(output);
    if (output_exists && previous)
        check_previous_paths(output, *previous);

    PublicationPlan plan;
    for (const auto name : site.manifest_entries(manifest))
    {
        fs::path path(std::u8string(name.begin(), name.end()));
        path.make_preferred();
        if (previous)
        {
            const auto owned = previous->find(path);
            if (owned != previous->end())
            {
#ifdef _WIN32
                // A case-sensitive directory can contain two physical files for one manifest key.
                if (output_exists && *owned != path)
                {
                    const bool old_exists = fs::exists(output_path_status(output, *owned));
                    const bool new_exists = fs::exists(output_path_status(output, path));
                    if (old_exists != new_exists || (old_exists && !fs::equivalent(output / *owned, output / path)))
                        throw fs::filesystem_error("Case-equivalent outputs refer to distinct paths", output / *owned,
                                                   output / path, std::make_error_code(std::errc::file_exists));
                }
#endif
                previous->erase(owned);
                plan.retained.emplace_back(name);
                continue;
            }
        }
        if (output_exists && fs::exists(output_path_status(output, path)))
            throw fs::filesystem_error(std::format("New output '{}' is already occupied", name), output / path,
                                       std::make_error_code(std::errc::file_exists));
        plan.added.emplace_back(name);
    }

    if (previous)
    {
        for (const auto& path : *previous)
            plan.stale.push_back(output_name(path));
        std::ranges::sort(plan.stale);
    }
    return {manifest, previous.has_value(), std::move(plan)};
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
        if (fs::exists(fs::symlink_status(pending_publication_path(manifest))))
            throw fs::filesystem_error("Publication pending; retry publishing before previewing", manifest,
                                       std::make_error_code(std::errc::operation_in_progress));
        return inspect_publication(*site, manifest, output_directory).plan;
    }
    catch (const std::exception& error)
    {
        return std::unexpected(std::string(error.what()));
    }
}
}
