module formlight.folio.site_pages;
import formlight.folio.article_links;
import formlight.folio.output_path;
import std;

namespace formlight::folio
{
namespace
{
namespace fs = std::filesystem;

std::string utf8_path(const fs::path& path)
{
    const auto bytes = path.generic_u8string();
    return {bytes.begin(), bytes.end()};
}

fs::path native_path(std::string_view utf8)
{
    return fs::path(std::u8string(utf8.begin(), utf8.end()));
}

std::expected<std::string, std::string> read_file_bytes(const fs::path& path)
{
    std::string bytes;
    std::ifstream input(path, std::ios::binary);
    if (!input)
        return std::unexpected(std::format("Could not open '{}'", utf8_path(path)));

    std::array<char, 8192> buffer;
    do
    {
        input.read(buffer.data(), buffer.size());
        bytes.append(buffer.data(), static_cast<std::size_t>(input.gcount()));
    } while (input);
    if (input.bad() || !input.eof())
        return std::unexpected(std::format("Could not read '{}'", utf8_path(path)));
    return bytes;
}

std::expected<void, std::string> collect_static_files(const fs::path& directory, StaticFilePaths& files)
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
            if (fs::is_regular_file(entry.symlink_status()))
                files.insert(utf8_path(entry.path().lexically_relative(directory)));
        }
    }
    catch (const fs::filesystem_error& error)
    {
        return std::unexpected(std::format("Could not enumerate '{}': {}", utf8_path(directory), error.what()));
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

std::expected<SiteOutput, SitePageError> build_site_output(
    const std::filesystem::path& site_root, SitePageOptions options)
{
    auto config = load_site_config(site_root);
    if (!config)
        return std::unexpected(std::move(config.error()));

    const auto content = site_root / "content";
    std::vector<ArticleSource> sources;
    try
    {
        for (const auto& entry : fs::recursive_directory_iterator(content))
        {
            if (!fs::is_regular_file(entry.symlink_status()) || !is_markdown_path(utf8_path(entry.path().extension())))
                continue;
            auto source = read_file_bytes(entry.path());
            if (!source)
                return std::unexpected(std::move(source.error()));
            sources.push_back({utf8_path(entry.path().lexically_relative(content)), std::move(*source)});
        }
    }
    catch (const fs::filesystem_error& error)
    {
        return std::unexpected(std::format("Could not enumerate '{}': {}", utf8_path(content), error.what()));
    }

    // Directory enumeration order must not decide which invalid frontmatter is reported first.
    std::ranges::sort(sources, {}, &ArticleSource::path);
    StaticFilePaths files;
    if (auto result = collect_static_files(site_root / "static", files); !result)
        return std::unexpected(std::move(result.error()));
    options.static_files.insert_range(files);

    std::optional<FingerprintedFile> stylesheet;
    if (const auto name = find_static_file(files, "custom.css"); !name.empty())
    {
        auto bytes = read_file_bytes(site_root / "static" / native_path(name));
        if (!bytes)
            return std::unexpected(std::move(bytes.error()));
        stylesheet = fingerprint_file("custom.css", std::move(*bytes));
        stylesheet->alias = name;
        // Stage both names from the same snapshot, even if an editor saves during publication.
        files.erase(files.find(name));
    }

    auto pages = render_site_pages(sources, options, *config, std::move(stylesheet));
    if (!pages)
        return std::unexpected(std::move(pages.error()));
    return SiteOutput{std::move(*pages), std::move(files)};
}

std::expected<SitePages, SitePageError> build_site_pages_from_site(
    const std::filesystem::path& site_root, SitePageOptions options)
{
    auto output = build_site_output(site_root, std::move(options));
    if (!output)
        return std::unexpected(std::move(output.error()));
    return std::move(output->pages);
}
} // namespace formlight::folio
