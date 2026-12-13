export module formlight.folio.file_io;
import std;

namespace formlight::folio
{
export enum class FileReadError { open, read };

// Callers decide which files may be opened and supply context for diagnostics.
export std::expected<std::string, FileReadError> read_binary_file(const std::filesystem::path& path);
export std::string utf8_path(const std::filesystem::path& path);
export std::filesystem::path native_path(std::string_view utf8);
}
