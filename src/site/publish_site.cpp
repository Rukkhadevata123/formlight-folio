module formlight.folio.article_pages;
import formlight.folio.output_manifest;
import formlight.folio.output_path;
import std;

namespace formlight::folio
{
namespace
{
namespace fs = std::filesystem;

bool same_component(const fs::path& left, const fs::path& right)
{
    return compare_output_paths(left, right) == 0;
}

fs::path prepare_output(const fs::path& site, const fs::path& output)
{
    if (output.empty())
        throw std::invalid_argument("Expected an output directory");
    const auto destination = fs::weakly_canonical(fs::absolute(output));
    for (const auto* name : {"content", "static"})
    {
        const auto input = fs::weakly_canonical(fs::absolute(site / name));
        if (std::ranges::mismatch(destination, input, same_component).in2 == input.end())
            throw fs::filesystem_error("Output is inside a site input directory", output, input,
                                       std::make_error_code(std::errc::invalid_argument));
    }

    const auto absolute = fs::absolute(output);
    auto prefix = absolute.root_path();
    for (const auto& part : absolute.relative_path())
    {
        prefix /= part;
        const auto status = fs::symlink_status(prefix);
        if (fs::exists(status) && !fs::is_directory(status))
            throw fs::filesystem_error("Expected an output directory without links", prefix,
                                       std::make_error_code(std::errc::not_a_directory));
    }
    const auto manifest = output_manifest_path(destination);
    if (read_output_manifest(manifest))
        throw fs::filesystem_error("Output already published", manifest, std::make_error_code(std::errc::file_exists));
    fs::create_directories(output);
    if (!fs::is_empty(output))
        throw fs::filesystem_error("Expected an empty output directory", output,
                                   std::make_error_code(std::errc::invalid_argument));
    return manifest;
}

fs::path native_path(std::string_view utf8)
{
    return fs::path(std::u8string(utf8.begin(), utf8.end()));
}

std::vector<std::string_view> stage_files(const SiteOutput& site, const fs::path& assets, const fs::path& staging)
{
    std::vector<std::string_view> files;
    files.reserve(site.pages.html_by_path.size() + site.static_files.size());
    for (const auto& [name, html] : site.pages.html_by_path)
    {
        const auto target = staging / native_path(name);
        fs::create_directories(target.parent_path());
        std::ofstream file(target, std::ios::binary | std::ios::noreplace);
        file << html;
        file.close();
        if (!file)
            throw fs::filesystem_error("Could not write article", target, std::make_error_code(std::errc::io_error));
        files.push_back(name);
    }
    for (const auto& name : site.static_files)
    {
        const auto relative = native_path(name);
        const auto target = staging / relative;
        fs::create_directories(target.parent_path());
        fs::copy_file(assets / relative, target);
        files.push_back(name);
    }
    return files;
}

void install_files(const fs::path& staging, const fs::path& output, const fs::path& manifest,
                   std::vector<std::string_view> files)
{
    // Snapshot before renaming: changes during directory iteration have unspecified visibility.
    std::vector<fs::path> entries;
    for (const auto& entry : fs::directory_iterator(staging))
        entries.push_back(entry.path().filename());

    std::size_t installed = 0;
    try
    {
        for (const auto& name : entries)
        {
            if (fs::exists(fs::symlink_status(output / name)))
                throw fs::filesystem_error("Output path already exists", output / name,
                                           std::make_error_code(std::errc::file_exists));
            fs::rename(staging / name, output / name);
            ++installed;
        }
        fs::remove(staging);
        write_initial_manifest(manifest, std::move(files));
    }
    catch (...)
    {
        if (installed > 0)
            fs::create_directory(staging);
        while (installed > 0)
        {
            const auto& name = entries[--installed];
            fs::rename(output / name, staging / name);
        }
        throw;
    }
}
} // namespace

std::expected<std::vector<LinkTargetDiagnostic>, ArticlePageError> publish_site(
    const fs::path& site_root, const fs::path& output_directory, ArticlePageOptions options)
{
    auto site = build_site_output(site_root, std::move(options));
    if (!site)
        return std::unexpected(std::move(site.error()));
    try
    {
        const auto manifest = prepare_output(site_root, output_directory);
        const auto staging = output_directory / std::format(".folio-build-{:x}", std::random_device{}());
        if (!fs::create_directory(staging))
            return std::unexpected("Could not reserve a staging directory");
        try
        {
            // Concurrent publishers can both observe an empty destination before either creates its staging directory.
            for (const auto& entry : fs::directory_iterator(output_directory))
                if (entry.path().filename() != staging.filename())
                    throw fs::filesystem_error("Output directory is no longer empty", output_directory,
                                               std::make_error_code(std::errc::directory_not_empty));

            auto files = stage_files(*site, site_root / "static", staging);
            install_files(staging, output_directory, manifest, std::move(files));
        }
        catch (...)
        {
            fs::remove_all(staging);
            throw;
        }
    }
    catch (const std::exception& error)
    {
        return std::unexpected(std::string(error.what()));
    }
    return std::move(site->pages.diagnostics);
}
} // namespace formlight::folio
