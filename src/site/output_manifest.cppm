export module formlight.folio.output_manifest;
import formlight.folio.output_path;
import std;

namespace formlight::folio
{
export using OutputManifest = std::set<std::filesystem::path, OutputPathLess>;

export std::filesystem::path output_manifest_path(std::filesystem::path output_directory);
// A missing manifest and a successful publication with zero files are distinct states.
export std::optional<OutputManifest> read_output_manifest(const std::filesystem::path& manifest);
export void write_initial_manifest(const std::filesystem::path& manifest, std::vector<std::string_view> files);
}
