module;
#include <toml++/toml.hpp>

export module formlight.folio.config_file;
import formlight.folio.config_error;
import std;

namespace formlight::folio
{
export struct ConfigFile
{
    std::filesystem::path path;
    std::string source;
    toml::table root;

    std::unexpected<SiteConfigError> error_at(toml::source_position pos, std::string_view message) const;
};

export std::expected<ConfigFile, SiteConfigError> read_config_file(const std::filesystem::path& path);
} // namespace formlight::folio
