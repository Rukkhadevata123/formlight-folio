module;
#include <cstdio>

module formlight.folio.commands;
import formlight.folio.site_config;
import std;

namespace formlight::folio
{
namespace
{
namespace fs = std::filesystem;

struct FileStamp
{
    fs::file_type type;
    fs::file_time_type modified{};
    std::uintmax_t size{};
    bool operator==(const FileStamp&) const = default;
};

struct Snapshot
{
    std::map<fs::path, FileStamp> files;
    std::optional<std::string> pack;
    bool operator==(const Snapshot&) const = default;
};

Snapshot scan_inputs(const fs::path& site, const Snapshot* previous = nullptr)
{
    Snapshot snapshot;
    const auto record = [&](const fs::directory_entry& entry) {
        const auto status = entry.symlink_status();
        FileStamp stamp{status.type()};
        if (fs::is_regular_file(status))
        {
            stamp.modified = entry.last_write_time();
            stamp.size = entry.file_size();
        }
        snapshot.files.emplace(entry.path(), stamp);
        return fs::is_directory(status);
    };
    const auto inspect = [&](const fs::path& path) {
        return fs::exists(fs::symlink_status(path)) && record(fs::directory_entry(path));
    };
    const auto tree = [&](const fs::path& path) {
        if (!inspect(path))
            return;
        for (const auto& entry : fs::recursive_directory_iterator(path))
            record(entry);
    };
    const auto config = site / "folio.toml";
    inspect(config);
    inspect(site / "theme.toml");
    tree(site / "content");
    tree(site / "static");

    // Follow a new selection even if the build fails. Saving a missing pack must recover it.
    if (snapshot.files.contains(config))
    {
        if (previous && previous->files.contains(config) && previous->files.at(config) == snapshot.files.at(config))
            snapshot.pack = previous->pack;
        else
            snapshot.pack = selected_theme_name(site);
    }
    if (snapshot.pack && inspect(site / "themes"))
    {
        const auto root = site / "themes" / *snapshot.pack;
        if (inspect(root))
        {
            inspect(root / "theme.toml");
            tree(root / "static");
        }
    }
    return snapshot;
}

void build_dev(const fs::path& site, LivePages& live)
{
    // A browser reconnecting after a server restart must also see a new revision.
    auto next = std::make_shared<DevPages>();
    if (const auto previous = live.load())
        next->revision = previous->revision + 1;
    else
        next->revision = static_cast<std::uint64_t>(std::chrono::system_clock::now().time_since_epoch().count());

    publish_drafts(site, *next);
    const auto count = next->html.size();
    live.store(std::move(next));
    std::println("Built {} page(s) in {}/", count, dev_directory);
    std::fflush(stdout);
}

void watch_inputs(std::stop_token stop, const fs::path& site, Snapshot previous, LivePages& live)
{
    bool pending = false;
    bool scan_failed = false;
    while (!stop.stop_requested())
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        try
        {
            auto current = scan_inputs(site, &previous);
            scan_failed = false;
            if (current != previous)
            {
                previous = std::move(current);
                pending = true;
                continue;
            }
        }
        catch (const fs::filesystem_error& error)
        {
            // An editor may replace a file between enumeration and reading its metadata.
            if (!scan_failed)
                std::cerr << "Could not scan inputs: " << error.what() << '\n';
            scan_failed = true;
            pending = true;
            continue;
        }

        // Rebuild once the inputs settle. Keep the pre-build snapshot to catch edits during publication.
        if (!pending || stop.stop_requested())
            continue;
        pending = false;
        try
        {
            build_dev(site, live);
        }
        catch (const std::exception& error)
        {
            std::cerr << "Rebuild failed: " << error.what() << '\n';
        }
    }
}
}

void dev_site(std::span<const std::string> args)
{
    fs::path site = ".";
    std::optional<std::uint16_t> port;
    Arguments options(args);
    while (!options.empty())
    {
        const auto key = options.option();
        if (key == "--site")
            site = directory_argument(options.value(key));
        else if (key == "--port")
            port = port_argument(options.value(key));
        else
            throw std::invalid_argument(std::format("unknown dev option: {}", key));
    }

    site = fs::absolute(site);
    auto initial = scan_inputs(site);
    const auto config = load_site_config(site);
    if (!config)
        throw std::runtime_error(config_message(config.error()));
    LivePages live;
    build_dev(site, live);
    std::jthread watcher(watch_inputs, site, std::move(initial), std::ref(live));
    serve_directory(site / dev_directory, "/", port.value_or(config->port), &live);
}
}
