module formlight.folio.article_pages;
import formlight.folio.article_links;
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

std::expected<ArticleSource, std::string> read_article_source(const fs::path& content, const fs::path& path)
{
    ArticleSource source{utf8_path(path.lexically_relative(content)), {}};
    std::ifstream input(path, std::ios::binary);
    if (!input)
        return std::unexpected(std::format("Could not open article '{}'", source.path));

    std::array<char, 8192> buffer;
    do
    {
        input.read(buffer.data(), buffer.size());
        source.markdown.append(buffer.data(), static_cast<std::size_t>(input.gcount()));
    } while (input);
    if (input.bad() || !input.eof())
        return std::unexpected(std::format("Could not read article '{}'", source.path));
    return source;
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

std::expected<SiteOutput, ArticlePageError> build_site_output(
    const std::filesystem::path& site_root, ArticlePageOptions options)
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
            auto source = read_article_source(content, entry.path());
            if (!source)
                return std::unexpected(std::move(source.error()));
            sources.push_back(std::move(*source));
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
    auto pages = build_article_pages(sources, options, *config);
    if (!pages)
        return std::unexpected(std::move(pages.error()));
    return SiteOutput{std::move(*pages), std::move(files)};
}

std::expected<ArticlePages, ArticlePageError> build_article_pages_from_site(
    const std::filesystem::path& site_root, ArticlePageOptions options)
{
    auto output = build_site_output(site_root, std::move(options));
    if (!output)
        return std::unexpected(std::move(output.error()));
    return std::move(output->pages);
}
} // namespace formlight::folio
