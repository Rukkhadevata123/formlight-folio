export module formlight.folio.site_assets;
import std;

namespace formlight::folio
{
export struct FingerprintedFile
{
    std::string alias, path, bytes;
    std::array<std::string_view, 2> paths() const & { return {alias, path}; }
};

export struct SiteAsset
{
    enum class Kind { stylesheet, script };
    Kind kind = Kind::stylesheet;
    FingerprintedFile file;
};
}
