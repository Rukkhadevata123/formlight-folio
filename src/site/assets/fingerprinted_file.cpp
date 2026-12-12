module;
#include <sha256.h>

module formlight.folio.asset_files;
import std;

namespace formlight::folio
{
FingerprintedFile fingerprint_file(std::string_view filename, std::string bytes)
{
    std::string path(filename);
    const auto extension = path.rfind('.');
    path.insert(extension == path.npos ? path.size() : extension, "." + SHA256{}(bytes).substr(0, 16));
    return {std::string(filename), std::move(path), std::move(bytes)};
}
}
