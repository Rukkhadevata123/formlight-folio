export module formlight.folio.license;

import std;

namespace formlight::folio
{
export struct UnspecifiedLicense {};
export struct HiddenLicense {};
export struct NamedLicense
{
    std::string name;
    std::optional<std::string> url;
};

export using License = std::variant<UnspecifiedLicense, HiddenLicense, NamedLicense>;
} // namespace formlight::folio
