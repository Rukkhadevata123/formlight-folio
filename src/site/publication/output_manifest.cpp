module;
#include <nlohmann/json.hpp>

module formlight.folio.output_manifest;
import formlight.folio.output_path;
import formlight.folio.publication_io;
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

namespace
{
std::optional<nlohmann::json> read_state_json(const fs::path& manifest)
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
    try
    {
        return nlohmann::json::parse(source);
    }
    catch (const nlohmann::json::exception& error)
    {
        throw manifest_error(manifest, std::format("invalid JSON: {}", error.what()));
    }
}
}

std::optional<OutputManifest> read_output_manifest(const fs::path& manifest)
{
    const auto document = read_state_json(manifest);
    if (!document)
        return std::nullopt;
    const auto& json = *document;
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

namespace
{
void write_state_json(const fs::path& manifest, const nlohmann::json& document, InstallMode mode)
{
    const auto temporary = manifest.parent_path() / std::format(".folio-manifest-{:x}.tmp", std::random_device{}());
    const auto json = document.dump(2);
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
        install_file(temporary, manifest, mode);
    }
    catch (...)
    {
        fs::remove(temporary);
        throw;
    }
}
}

void write_output_manifest(const fs::path& manifest, std::span<const std::string_view> files, InstallMode mode)
{
    write_state_json(manifest, nlohmann::json(files), mode);
}

void write_pending_publication(const fs::path& path, const PendingPublication& pending, InstallMode mode)
{
    write_state_json(path, {{"staging", pending.staging}, {"additions", pending.additions}}, mode);
}

std::optional<PendingPublication> read_pending_publication(const fs::path& path)
{
    const auto doc = read_state_json(path);
    if (!doc)
        return std::nullopt;
    if (!doc->is_object() || doc->size() != 2 || !doc->contains("staging") || !doc->at("staging").is_string() ||
        !doc->contains("additions") || !doc->at("additions").is_object())
        throw manifest_error(path, "Invalid pending publication");
    PendingPublication pending{doc->at("staging").get<std::string>(), {}};
    constexpr std::string_view prefix = ".folio-build-";
    if (!pending.staging.starts_with(prefix) || pending.staging.size() <= prefix.size() ||
        pending.staging.size() > prefix.size() + 8 ||
        pending.staging.find_first_not_of("0123456789abcdef", prefix.size()) != std::string::npos)
        throw manifest_error(path, "Invalid pending staging directory");
    for (const auto& [name, identity] : doc->at("additions").items())
    {
        const auto* id = identity.get_ptr<const std::string*>();
        if (!valid_manifest_path(name) || !id || id->empty() || id->size() > 128 ||
            id->find_first_not_of("0123456789abcdef.-") != std::string::npos)
            throw manifest_error(path, "Invalid pending output entry");
        const auto first = std::string_view(name).substr(0, name.find('/'));
        if (compare_output_paths(fs::path(std::u8string(first.begin(), first.end())), pending.staging) == 0)
            throw manifest_error(path, "Pending output overlaps its staging directory");
        pending.additions.emplace(name, *id);
    }
    return pending;
}
} // namespace formlight::folio
