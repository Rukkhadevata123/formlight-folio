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

struct InstalledChange
{
    fs::path relative;
    std::optional<InstallMode> restore_mode; // Absent when this installation created the file.
};

class OutputChanges
{
public:
    OutputChanges(const fs::path& output, const fs::path& staging) : output_(output), staging_(staging) {}

    void apply(const PublicationPlan& plan)
    {
        installed_.reserve(plan.added.size() + plan.retained.size() + plan.stale.size());
        for (const auto& name : plan.added)
            install(name, InstallMode::create);
        for (const auto& name : plan.retained)
            install(name, InstallMode::replace);
        for (const auto& name : plan.stale)
            retire(name);
    }

    void rollback() const
    {
        for (const auto& change : installed_ | std::views::reverse)
        {
            const auto target = output_ / change.relative;
            const auto status = output_path_status(output_, change.relative);
            if (fs::exists(status) && !fs::is_regular_file(status))
                throw fs::filesystem_error("Unexpected output during rollback", target, std::make_error_code(std::errc::invalid_argument));
            if (change.restore_mode)
                install_file(staging_ / "previous" / change.relative, target, *change.restore_mode);
            else
                fs::remove(target);
        }
        for (const auto& dir : created_directories_ | std::views::reverse)
            if (fs::is_directory(output_path_status(output_, dir)) && fs::is_empty(output_ / dir))
                fs::remove(output_ / dir);
    }

private:
    void install(const std::string& name, InstallMode mode)
    {
        InstalledChange change{fs::path(std::u8string(name.begin(), name.end())), std::nullopt};
        const auto& relative = change.relative;
        const auto target = output_ / relative;
        const auto status = output_path_status(output_, relative);
        if (fs::exists(status))
        {
            if (mode == InstallMode::create || !fs::is_regular_file(status))
                throw fs::filesystem_error("Cannot replace occupied output", target, std::make_error_code(std::errc::file_exists));
            const auto backup = staging_ / "previous" / relative;
            fs::create_directories(backup.parent_path());
            fs::copy_file(target, backup);
            change.restore_mode = InstallMode::replace;
        }
        else
        {
            create_parents(relative.parent_path());
        }
        install_file(staging_ / "current" / relative, target, change.restore_mode.value_or(InstallMode::create));
        installed_.push_back(std::move(change));
    }

    void retire(const std::string& name)
    {
        InstalledChange change{fs::path(std::u8string(name.begin(), name.end())), InstallMode::create};
        const auto status = output_path_status(output_, change.relative);
        if (status.type() == fs::file_type::not_found)
            return;
        const auto target = output_ / change.relative;
        if (!fs::is_regular_file(status))
            throw fs::filesystem_error("Expected an ordinary stale output", target, std::make_error_code(std::errc::invalid_argument));
        const auto backup = staging_ / "previous" / change.relative;
        fs::create_directories(backup.parent_path());
        install_file(target, backup, InstallMode::create);
        installed_.push_back(std::move(change));
    }

    void create_parents(const fs::path& directory)
    {
        fs::path relative;
        for (const auto& part : directory)
        {
            relative /= part;
            const auto parent = output_ / relative;
            if (fs::is_directory(fs::symlink_status(parent)))
                continue;

            // Allocate the rollback record before creating anything on disk.
            created_directories_.push_back(relative);
            std::error_code error;
            if (fs::create_directory(parent, error))
                continue;
            created_directories_.pop_back();
            if (error || !fs::is_directory(fs::symlink_status(parent)))
                throw fs::filesystem_error("Could not create output directory", parent,
                                           error ? error : std::make_error_code(std::errc::not_a_directory));
        }
    }

    const fs::path& output_;
    const fs::path& staging_;
    std::vector<InstalledChange> installed_;
    std::vector<fs::path> created_directories_;
};
}

void commit_staged_publication(const fs::path& staging, const fs::path& output, const PublicationPreflight& preflight)
{
    const auto& plan = preflight.plan;
    OutputChanges changes(output, staging);
    try
    {
        changes.apply(plan);
        std::vector<std::string_view> files;
        files.reserve(plan.added.size() + plan.retained.size());
        std::ranges::merge(plan.added, plan.retained, std::back_inserter(files));
        write_output_manifest(preflight.manifest, files, preflight.previously_published ? InstallMode::replace : InstallMode::create);
    }
    catch (const IncompleteFileMove&)
    {
        // Recovery checks the manifest and disk identities before touching these outputs.
        throw;
    }
    catch (const std::exception& failure)
    {
        try
        {
            changes.rollback();
            finish_publication(staging, preflight.manifest);
        }
        catch (const std::exception& recovery)
        {
            throw std::runtime_error(std::format("{}; rollback failed: {}; staging: {}", failure.what(), recovery.what(), staging.string()));
        }
        throw;
    }
    finish_publication(staging, preflight.manifest);
}
}
