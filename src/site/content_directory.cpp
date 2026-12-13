module formlight.folio.site_pages;
import formlight.folio.article_links;
import formlight.folio.site_files;
import formlight.folio.file_io;
import std;

namespace formlight::folio
{
namespace fs = std::filesystem;

std::expected<SiteOutput, SitePageError> build_site_output(
    const std::filesystem::path& site_root, const SiteBuildOptions& options, SiteFileInputs inputs)
{
    std::error_code ec;
    auto root = fs::absolute(site_root, ec);
    if (ec)
        return std::unexpected(std::format("Could not resolve '{}': {}", utf8_path(site_root), ec.message()));

    auto config = load_site_config(root);
    if (!config)
        return std::unexpected(std::move(config.error()));

    const auto content = root / "content";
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
    auto assets = load_static_assets(root, *config, inputs.static_files);
    if (!assets)
        return std::unexpected(std::move(assets.error()));
    const bool strict_links = config->strict_links;
    auto pages = render_site_pages(sources, options, std::move(*config), inputs, std::move(assets->linked));
    if (!pages)
        return std::unexpected(std::move(pages.error()));
    pages->pack_files = std::move(assets->pack_files);
    return SiteOutput{std::move(root), std::move(*pages), std::move(assets->to_copy), strict_links};
}
} // namespace formlight::folio
