module;
#include <nlohmann/json.hpp>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <stdio.h>
#endif

module formlight.folio.article_pages;
import std;

namespace formlight::folio
{
namespace
{
namespace fs = std::filesystem;

// A first publication must never replace another output's or the user's existing state.
void install_initial_manifest(const fs::path& temporary, const fs::path& manifest)
{
#ifdef _WIN32
    if (MoveFileExW(temporary.c_str(), manifest.c_str(), 0))
        return;
    const std::error_code error(static_cast<int>(GetLastError()), std::system_category());
#else
    if (renameat2(AT_FDCWD, temporary.c_str(), AT_FDCWD, manifest.c_str(), RENAME_NOREPLACE) == 0)
        return;
    const std::error_code error(errno, std::generic_category());
#endif
    throw fs::filesystem_error("Could not install initial output manifest", manifest, error);
}
}

void write_initial_manifest(const fs::path& output_directory, std::vector<std::string_view> files)
{
    const auto output = fs::canonical(output_directory);
    if (output == output.root_path())
        throw std::invalid_argument("The output manifest requires a directory with a sibling path");
    fs::path filename(".");
    filename += output.filename();
    filename += ".folio-manifest.json";
    const auto manifest = output.parent_path() / filename;
    const auto temporary = output.parent_path() / std::format(".folio-manifest-{:x}.tmp", std::random_device{}());

    std::ranges::sort(files);
    const auto json = nlohmann::json(files).dump(2);
    std::ofstream stream(temporary, std::ios::binary | std::ios::noreplace);
    if (!stream)
        throw fs::filesystem_error("Could not create temporary output manifest", temporary,
                                   std::make_error_code(std::errc::io_error));
    try
    {
        stream << json << '\n';
        stream.close();
        if (!stream)
            throw fs::filesystem_error("Could not write output manifest", temporary, std::make_error_code(std::errc::io_error));
        install_initial_manifest(temporary, manifest);
    }
    catch (...)
    {
        fs::remove(temporary);
        throw;
    }
}
} // namespace formlight::folio
