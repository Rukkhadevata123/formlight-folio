export module formlight.folio.config_error;

import std;

namespace formlight::folio
{
export struct SiteConfigError
{
    std::filesystem::path source_path;
    std::size_t line;
    std::size_t column; // One-based UTF-16 code units.
    std::string message;
};
} // namespace formlight::folio
