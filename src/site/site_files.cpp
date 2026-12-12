module formlight.folio.site_files;
import formlight.folio.asset_files;
import formlight.folio.content_urls;
import formlight.folio.output_path;
import std;

namespace formlight::folio
{
namespace fs = std::filesystem;

std::string utf8_path(const fs::path& path)
{
    const auto bytes = path.generic_u8string();
    return {bytes.begin(), bytes.end()};
}

std::expected<std::string, std::string> read_file_bytes(const fs::path& path)
{
    std::string bytes;
    std::ifstream input(path, std::ios::binary);
    if (!input)
        return std::unexpected(std::format("Could not open '{}'", utf8_path(path)));

    std::array<char, 8192> buffer{};
    do
    {
        input.read(buffer.data(), buffer.size());
        bytes.append(buffer.data(), static_cast<std::size_t>(input.gcount()));
    } while (input);
    if (input.bad() || !input.eof())
        return std::unexpected(std::format("Could not read '{}'", utf8_path(path)));
    return bytes;
}

namespace
{
fs::path native_path(std::string_view utf8)
{
    return fs::path(std::u8string(utf8.begin(), utf8.end()));
}

std::expected<void, std::string> collect_static_files(const fs::path& directory, StaticFilePaths& files,
                                                      const ThemePack* pack = nullptr)
{
    try
    {
        const auto status = fs::symlink_status(directory);
        if (status.type() == fs::file_type::not_found)
            return {};
        if (!fs::is_directory(status))
            return std::unexpected(std::format("Expected a directory at '{}'", utf8_path(directory)));

        for (const auto& entry : fs::recursive_directory_iterator(directory))
        {
            const auto type = entry.symlink_status();
            if (fs::is_directory(type))
                continue;
            if (!fs::is_regular_file(type))
            {
                if (pack)
                    return std::unexpected(std::format("Expected a regular pack file without links at '{}'", utf8_path(entry.path())));
                continue;
            }
            auto path = utf8_path(entry.path().lexically_relative(directory));
            if (pack)
            {
                if (!valid_output_path(path, ""))
                    return std::unexpected(std::format("Invalid pack asset path '{}'", utf8_path(entry.path())));
                if (!pack->allow_scripts && (valid_output_path(path, ".js") || valid_output_path(path, ".mjs") ||
                                             valid_output_path(path, ".cjs")))
                    continue;
            }
            files.insert(std::move(path));
        }
    }
    catch (const fs::filesystem_error& error)
    {
        return std::unexpected(std::format("Could not enumerate '{}': {}", utf8_path(directory), error.what()));
    }
    return {};
}

std::expected<void, std::string> load_linked_assets(const fs::path& directory, const AssetConfig& config,
    StaticFilePaths& files, std::vector<SiteAsset>& assets, const ThemePack* pack = nullptr)
{
    using Kind = SiteAsset::Kind;
    const auto prefix = pack ? pack->output_prefix() : std::string{};
    const auto custom = pack ? std::string_view{} : find_static_file(files, "custom.css");
    for (const auto kind : {Kind::stylesheet, Kind::script})
    {
        const bool stylesheet = kind == Kind::stylesheet;
        if (pack && !stylesheet && !pack->allow_scripts)
            continue;
        const auto& paths = stylesheet ? config.stylesheets : config.scripts;
        const auto field = stylesheet ? "stylesheets" : "scripts";
        for (std::size_t i = 0; i < paths.size(); ++i)
        {
            const auto& path = paths[i];
            // Exact inventory matches exclude links, case mismatches and caller-supplied virtual files.
            if (!files.contains(path))
                return std::unexpected(std::format("{}: assets.{}[{}] requires a regular file at 'static/{}' "
                    "(check case and avoid symbolic links)", utf8_path(directory.parent_path() / "theme.toml"), field, i, path));
            if (path == custom)
                return std::unexpected(std::format("theme.toml: assets.{}[{}]: 'static/{}' is already loaded automatically",
                                                   field, i, path));
            auto bytes = read_file_bytes(directory / native_path(path));
            if (!bytes)
                return std::unexpected(std::move(bytes.error()));
            assets.push_back({kind, fingerprint_file(prefix + path, std::move(*bytes))});
            files.erase(path);
        }
    }
    if (!custom.empty())
    {
        auto bytes = read_file_bytes(directory / native_path(custom));
        if (!bytes)
            return std::unexpected(std::move(bytes.error()));
        // Preserve the canonical fingerprint and the original Windows alias spelling.
        auto file = fingerprint_file("custom.css", std::move(*bytes));
        file.alias = custom;
        files.erase(file.alias);
        assets.push_back({Kind::stylesheet, std::move(file)});
    }
    return {};
}

std::expected<void, std::string> load_pack_assets(const fs::path& root, const SiteConfig& site,
                                                  StaticFilePaths& reserved, StaticAssets& assets)
{
    const auto& pack = *site.pack;
    const auto directory = root / "themes" / pack.name / "static";
    StaticFilePaths files;
    if (auto result = collect_static_files(directory, files, &pack); !result)
        return result;
    const auto prefix = pack.output_prefix();
    for (const auto& path : files)
        if (!reserved.insert(prefix + path).second)
            return std::unexpected(std::format("Pack 'themes/{}/static/{}' conflicts with 'static/{}{}'",
                                               pack.name, path, prefix, path));

    const auto check_image = [&](const std::optional<std::string>& url) -> std::expected<void, std::string> {
        if (url && url->starts_with(prefix))
        {
            const auto path = decode_url_path(std::string_view(*url).substr(0, url->find_first_of("?#")));
            if (!path || !files.contains(path->substr(prefix.size())))
                return std::unexpected(std::format("themes/{}/theme.toml: missing pack image '{}'", pack.name, *url));
        }
        return {};
    };
    if (auto result = check_image(site.theme.brand.image); !result)
        return result;
    if (site.theme.hero)
    {
        if (auto result = check_image(site.theme.hero->image); !result)
            return result;
        if (auto result = check_image(site.theme.hero->background.image); !result)
            return result;
    }
    if (site.theme.profile)
    {
        if (auto result = check_image(site.theme.profile->avatar); !result)
            return result;
    }

    if (auto result = load_linked_assets(directory, pack.assets, files, assets.linked, &pack); !result)
        return result;
    for (const auto& path : files)
    {
        auto bytes = read_file_bytes(directory / native_path(path));
        if (!bytes)
            return std::unexpected(std::move(bytes.error()));
        assets.pack_files.emplace(prefix + path, std::move(*bytes));
    }
    return {};
}
} // namespace

std::string_view find_static_file(const StaticFilePaths& files, std::string_view filename)
{
    if (const auto it = files.find(filename); it != files.end())
        return *it;
#ifdef _WIN32
    // Preserve the spelling that will be served, even on a case-sensitive web host.
    const fs::path expected(filename);
    for (const auto& path : files)
        if (!path.contains('/') && compare_output_paths(native_path(path), expected) == 0)
            return path;
#endif
    return {};
}

std::expected<StaticAssets, std::string> load_static_assets(const fs::path& root, const SiteConfig& config,
                                                          StaticFilePaths& reserved)
{
    StaticAssets assets;
    if (auto result = collect_static_files(root / "static", assets.to_copy); !result)
        return std::unexpected(std::move(result.error()));
    reserved.insert_range(assets.to_copy);

    if (config.pack)
    {
        if (auto result = load_pack_assets(root, config, reserved, assets); !result)
            return std::unexpected(std::move(result.error()));
    }
    if (auto result = load_linked_assets(root / "static", config.theme.assets, assets.to_copy, assets.linked); !result)
        return std::unexpected(std::move(result.error()));
    return assets;
}
} // namespace formlight::folio
