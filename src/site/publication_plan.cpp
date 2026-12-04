module formlight.folio.article_pages;
import formlight.folio.output_manifest;
import std;

namespace formlight::folio
{
namespace fs = std::filesystem;

namespace
{
void check_added_path(const fs::path& output, const fs::path& relative, std::string_view name)
{
    auto parent = output;
    for (const auto& component : relative.parent_path())
    {
        parent /= component;
        const auto status = fs::symlink_status(parent);
        if (status.type() == fs::file_type::not_found)
            return;
        if (!fs::is_directory(status))
            throw fs::filesystem_error(std::format("Cannot add '{}': expected a directory without links", name),
                                       parent, std::make_error_code(std::errc::not_a_directory));
    }

    const auto target = parent / relative.filename();
    if (fs::exists(fs::symlink_status(target)))
        throw fs::filesystem_error(std::format("New output '{}' is already occupied", name), target,
                                   std::make_error_code(std::errc::file_exists));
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

PublicationPreflight inspect_publication(const SiteOutput& site, const fs::path& site_root, const fs::path& output)
{
    const auto manifest = output_manifest_path(site_root, output);
    auto previous = read_output_manifest(manifest);
    const bool output_exists = fs::exists(output);
    PublicationPlan plan;
    for (const auto name : site.manifest_entries(manifest))
    {
        fs::path path(std::u8string(name.begin(), name.end()));
        path.make_preferred();
        if (previous && previous->erase(path))
        {
            plan.retained.emplace_back(name);
            continue;
        }
        if (output_exists)
            check_added_path(output, path, name);
        plan.added.emplace_back(name);
    }

    if (previous)
    {
        for (const auto& path : *previous)
        {
            const auto name = path.generic_u8string();
            plan.stale.emplace_back(name.begin(), name.end());
        }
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
        return inspect_publication(*site, site_root, output_directory).plan;
    }
    catch (const std::exception& error)
    {
        return std::unexpected(std::string(error.what()));
    }
}
}
