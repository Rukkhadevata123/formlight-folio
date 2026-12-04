export module formlight.folio.output_manifest;
import formlight.folio.output_path;
import formlight.folio.publication_io;
import std;

namespace formlight::folio
{
export using OutputManifest = std::set<std::filesystem::path, OutputPathLess>;
export struct PendingPublication
{
    std::string staging;
    std::map<std::string, std::string> additions; // Output-relative path to staged file identity.
};
export std::optional<PendingPublication> read_pending_publication(const std::filesystem::path& path);
export void write_pending_publication(const std::filesystem::path& path, const PendingPublication& pending, InstallMode mode);

export std::filesystem::path output_manifest_path(const std::filesystem::path& site, const std::filesystem::path& output);
// A missing manifest and a successful publication with zero files are distinct states.
export std::optional<OutputManifest> read_output_manifest(const std::filesystem::path& manifest);
export void validate_manifest_entries(const std::filesystem::path& manifest, std::span<const std::string_view> files);
export void write_output_manifest(const std::filesystem::path& manifest, std::span<const std::string_view> files, InstallMode mode);
}
