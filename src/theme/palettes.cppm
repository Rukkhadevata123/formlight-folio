export module formlight.folio.palettes;
import std;

namespace formlight::folio
{
export struct Palette
{
    std::string id, name;
    double hue{}, chroma{}, tertiary_hue{};
    // Preserve the original RGB swatches. New palettes derive theirs from OKLCH.
    std::optional<std::uint32_t> swatch_rgb;
};

export std::span<const Palette> builtin_palettes();
export std::expected<std::string, std::string> palette_css(std::span<const Palette> palettes);
} // namespace formlight::folio
