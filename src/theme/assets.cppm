export module formlight.folio.theme_assets;
import std;

namespace formlight::folio
{
// All views refer to bytes embedded in the generator.
export struct ThemeAsset
{
    std::string_view source_path, output_path, bytes;
};

export std::span<const ThemeAsset> theme_stylesheets();
}
