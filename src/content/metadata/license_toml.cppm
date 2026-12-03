module;
#include <toml++/toml.hpp>

export module formlight.folio.license_toml;
import formlight.folio.license;
import std;

namespace formlight::folio
{
export struct LicenseFieldError
{
    toml::source_position position;
    std::string_view message;
};

export std::expected<License, LicenseFieldError> read_license(const toml::node& node);
} // namespace formlight::folio
