export module formlight.folio.theme_assets;
import std;

namespace formlight::folio
{
export enum class ThemeAssetKind { stylesheet, script, content_script, other };

// All views refer to bytes embedded in the generator.
export struct ThemeAsset
{
    ThemeAssetKind kind;
    std::string_view source_path, output_path, bytes;
};

export std::span<const ThemeAsset> theme_assets();
}
