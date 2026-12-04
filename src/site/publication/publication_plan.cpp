module formlight.folio.publication;
import :transaction;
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

// Views borrow the paths in site for the duration of preflight.
std::vector<std::string_view> manifest_entries(const SiteOutput& site, const fs::path& manifest)
{
    std::vector<std::string_view> files;
    files.reserve(site.pages.html_by_path.size() + site.pages.search_index.paths().size() + site.pages.assets.size() + site.static_files.size());
    files.append_range(site.pages.html_by_path | std::views::keys);
    files.append_range(site.pages.assets | std::views::keys);
    files.append_range(site.pages.search_index.paths());
    files.append_range(site.static_files);
    std::ranges::sort(files);
    validate_manifest_entries(manifest, files);
    return files;
}
} // namespace

PublicationPreflight inspect_publication(const SiteOutput& site, const fs::path& manifest, const fs::path& output)
{
    auto previous = read_output_manifest(manifest);
    const bool output_exists = fs::exists(output);
    if (output_exists && previous)
        check_previous_paths(output, *previous);

    PublicationPlan plan;
    for (const auto name : manifest_entries(site, manifest))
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
}
