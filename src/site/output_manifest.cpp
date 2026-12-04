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

module formlight.folio.output_manifest;
import formlight.folio.output_path;
import std;

namespace formlight::folio
{
namespace
{
namespace fs = std::filesystem;

bool valid_manifest_path(std::string_view name)
{
    if (name.empty() || name.find('\0') != name.npos)
        return false;
    for (const auto part : name | std::views::split('/'))
    {
        const std::string_view segment(part);
        if (segment.empty() || segment == "." || segment == "..")
            return false;
#ifdef _WIN32
        if (segment.find_first_of("\\:<>\"|?*") != segment.npos || segment.ends_with('.') || segment.ends_with(' ') ||
            std::ranges::any_of(segment, [](unsigned char c) { return c < 32; }) || is_windows_device_name(segment))
            return false;
#endif
    }
    return true;
}

fs::filesystem_error manifest_error(const fs::path& manifest, std::string detail)
{
    return fs::filesystem_error(std::move(detail), manifest, std::make_error_code(std::errc::invalid_argument));
}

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

fs::path output_manifest_path(const fs::path& site, const fs::path& output)
{
    if (output.empty())
        throw std::invalid_argument("Expected an output directory");
    const auto absolute = fs::absolute(output);
    auto destination = fs::weakly_canonical(absolute);
    for (const auto* name : {"content", "static"})
    {
        const auto input = fs::weakly_canonical(fs::absolute(site / name));
        const auto same_component = [](const fs::path& a, const fs::path& b) { return compare_output_paths(a, b) == 0; };
        if (std::ranges::mismatch(destination, input, same_component).in2 == input.end())
            throw fs::filesystem_error("Output is inside a site input directory", output, input,
                                       std::make_error_code(std::errc::invalid_argument));
    }
    auto prefix = absolute.root_path();
    for (const auto& part : absolute.relative_path())
    {
        prefix /= part;
        const auto status = fs::symlink_status(prefix);
        if (fs::exists(status) && !fs::is_directory(status))
            throw fs::filesystem_error("Expected an output directory without links", prefix,
                                       std::make_error_code(std::errc::not_a_directory));
    }
    if (destination == destination.root_path())
        throw std::invalid_argument("The output manifest requires a directory with a sibling path");
    if (!destination.has_filename())
        destination = destination.parent_path();
    fs::path filename(".");
    filename += destination.filename();
    filename += ".folio-manifest.json";
    return destination.parent_path() / filename;
}

std::optional<OutputManifest> read_output_manifest(const fs::path& manifest)
{
    const auto status = fs::symlink_status(manifest);
    if (status.type() == fs::file_type::not_found)
        return std::nullopt;
    if (!fs::is_regular_file(status))
        throw manifest_error(manifest, "Expected a regular output manifest file");

    std::ifstream input(manifest, std::ios::binary);
    if (!input)
        throw fs::filesystem_error("Could not open output manifest", manifest, std::make_error_code(std::errc::io_error));
    // A literal NUL is invalid JSON, even after a complete array. Read through EOF before parsing.
    std::string source;
    std::getline(input, source, '\0');
    if (input.bad())
        throw fs::filesystem_error("Could not read output manifest", manifest, std::make_error_code(std::errc::io_error));
    if (!input.eof())
        throw manifest_error(manifest, "invalid JSON: unexpected NUL");
    nlohmann::json json;
    try
    {
        json = nlohmann::json::parse(source);
    }
    catch (const nlohmann::json::exception& error)
    {
        throw manifest_error(manifest, std::format("invalid JSON: {}", error.what()));
    }
    if (!json.is_array())
        throw manifest_error(manifest, "Expected an array of output file paths");

    OutputManifest files;
    for (std::size_t i = 0; i < json.size(); ++i)
    {
        const auto* name = json[i].get_ptr<const std::string*>();
        if (!name)
            throw manifest_error(manifest, std::format("Expected a path string at entry {}", i + 1));
        if (!valid_manifest_path(*name))
            throw manifest_error(manifest, std::format("Invalid output path at entry {}: {}", i + 1, json[i].dump()));
        fs::path path(std::u8string(name->begin(), name->end()));
        if (!files.insert(path.make_preferred()).second)
            throw manifest_error(manifest, std::format("Duplicate output path at entry {}: {}", i + 1, *name));
    }
    for (const auto& file : files)
    {
        for (auto parent = file.parent_path(); !parent.empty(); parent = parent.parent_path())
        {
            if (files.contains(parent))
                throw fs::filesystem_error("An output file is also required as a directory", manifest, parent,
                                           std::make_error_code(std::errc::invalid_argument));
        }
    }
    return files;
}

void validate_manifest_entries(const fs::path& manifest, std::span<const std::string_view> files)
{
    for (const auto name : files)
        if (!valid_manifest_path(name))
            throw manifest_error(manifest, std::format("Invalid output path: {}", name));
}

void write_initial_manifest(const fs::path& manifest, std::span<const std::string_view> files)
{
    const auto temporary = manifest.parent_path() / std::format(".folio-manifest-{:x}.tmp", std::random_device{}());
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
