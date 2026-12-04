module formlight.folio.publication;
import :transaction;
import formlight.folio.output_manifest;
import formlight.folio.output_path;
import formlight.folio.publication_io;
import std;

namespace formlight::folio
{
namespace
{
namespace fs = std::filesystem;

fs::path native_path(std::string_view name)
{
    fs::path path(std::u8string(name.begin(), name.end()));
    path.make_preferred();
    return path;
}

fs::path owner_marker(const fs::path& staging)
{
    return staging / ("owner-" + staging.filename().string());
}

bool check_workspace(const fs::path& staging)
{
    const auto status = fs::symlink_status(staging);
    if (status.type() == fs::file_type::not_found)
        return false;
    if (!fs::is_directory(status))
        throw fs::filesystem_error("Expected a staging directory without links", staging, std::make_error_code(std::errc::not_a_directory));
    const auto marker = owner_marker(staging);
    if (fs::is_empty(staging))
        return true; // Interrupted between mkdir and claiming it, or during final cleanup.
    if (!fs::is_directory(fs::symlink_status(marker)) || !fs::is_empty(marker))
        throw fs::filesystem_error("Unrecognized staging directory", staging, std::make_error_code(std::errc::invalid_argument));
    for (const auto& entry : fs::directory_iterator(staging))
    {
        const auto name = entry.path().filename();
        if ((name != marker.filename() && name != "current" && name != "previous") || !fs::is_directory(entry.symlink_status()))
            throw fs::filesystem_error("Unexpected entry in staging directory", entry.path(), std::make_error_code(std::errc::invalid_argument));
    }
    return true;
}
}

fs::path pending_publication_path(fs::path manifest)
{
    manifest += ".pending";
    return manifest;
}

fs::path begin_publication(const fs::path& output, const PublicationPreflight& preflight)
{
    fs::create_directories(output);
    if (!preflight.previously_published && !fs::is_empty(output))
        throw fs::filesystem_error("Expected an empty output directory", output, std::make_error_code(std::errc::invalid_argument));
    const auto pending = pending_publication_path(preflight.manifest);
    for (;;)
    {
        const auto name = std::format(".folio-build-{:x}", std::random_device{}());
        const auto staging = output / name;
        const auto collides = [&](const std::string& file) {
            return compare_output_paths(name, native_path(std::string_view(file).substr(0, file.find('/')))) == 0;
        };
        const auto& plan = preflight.plan;
        if (fs::exists(fs::symlink_status(staging)) || std::ranges::any_of(plan.added, collides) ||
            std::ranges::any_of(plan.retained, collides) || std::ranges::any_of(plan.stale, collides))
            continue;

        write_pending_publication(pending, {name, {}}, InstallMode::create);
        bool created = false;
        try
        {
            created = fs::create_directory(staging);
            if (!created || !fs::create_directory(owner_marker(staging)))
                throw fs::filesystem_error("Could not claim staging directory", staging, std::make_error_code(std::errc::file_exists));
            return staging;
        }
        catch (...)
        {
            if (created)
                fs::remove(staging);
            fs::remove(pending);
            throw;
        }
    }
}

void record_staged_additions(const fs::path& staging, const PublicationPreflight& preflight)
{
    if (preflight.plan.added.empty())
        return;
    PendingPublication pending{staging.filename().string(), {}};
    for (const auto& name : preflight.plan.added)
        pending.additions.emplace(name, publication_file_identity(staging / "current" / native_path(name)));
    write_pending_publication(pending_publication_path(preflight.manifest), pending, InstallMode::replace);
}

void finish_publication(const fs::path& staging, const fs::path& manifest)
{
    if (check_workspace(staging))
    {
        fs::remove_all(staging / "current");
        fs::remove_all(staging / "previous");
        fs::remove(owner_marker(staging));
        fs::remove(staging);
    }
    fs::remove(pending_publication_path(manifest));
}

void recover_publication(const fs::path& output, const fs::path& manifest)
{
    const auto pending = read_pending_publication(pending_publication_path(manifest));
    if (!pending)
        return;
    const auto committed = read_output_manifest(manifest);
    const auto staging = output / pending->staging;
    if (committed && std::ranges::any_of(*committed, [&](const fs::path& file) {
            return compare_output_paths(*file.begin(), staging.filename()) == 0;
        }))
        throw fs::filesystem_error("Staging directory overlaps committed outputs", staging, std::make_error_code(std::errc::file_exists));
    if (!check_workspace(staging) || !fs::is_directory(fs::symlink_status(owner_marker(staging))))
    {
        finish_publication(staging, manifest);
        return;
    }
    std::vector<std::pair<fs::path, std::string_view>> retract;
    std::set<fs::path> parents;
    for (const auto& [name, identity] : pending->additions)
    {
        const auto relative = native_path(name);
        if (committed && committed->contains(relative))
            continue; // The manifest commit succeeded before the process stopped.
        if (!committed)
            for (auto dir = relative.parent_path(); !dir.empty(); dir = dir.parent_path())
                parents.insert(dir);
        const auto target = output / relative;
        if (!fs::is_regular_file(output_path_status(output, relative)) || publication_file_identity(target) != identity)
            continue;
        // A hard-link install can stop with both names still referring to the staged file.
        const auto staged = staging / "current" / relative;
        const auto status = output_path_status(staging / "current", relative);
        if (!fs::exists(status) || (fs::is_regular_file(status) && fs::equivalent(staged, target)))
            retract.emplace_back(relative, identity);
    }
    for (const auto& [relative, identity] : retract)
    {
        const auto target = output / relative;
        if (fs::is_regular_file(output_path_status(output, relative)) && publication_file_identity(target) == identity)
            fs::remove(target);
    }
    // Before a first publication the output was empty. Undo any empty directories it created.
    for (const auto& dir : parents | std::views::reverse)
        if (fs::is_directory(output_path_status(output, dir)) && fs::is_empty(output / dir))
            fs::remove(output / dir);
    finish_publication(staging, manifest);
}
}
