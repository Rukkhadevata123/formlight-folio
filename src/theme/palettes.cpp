module formlight.folio.palettes;
import formlight.folio.source_text;
import std;

namespace formlight::folio
{
std::span<const Palette> builtin_palettes()
{
    static const Palette palettes[]{
        {"atri", "晴空蓝", 256, 0.165, 350, 0x5472E4},
        {"yoimiya", "绯霞红", 26, 0.175, 72, 0xE05D3E},
        {"forest", "森林松绿", 158, 0.125, 230, 0x2E8B67},
        {"gentoo", "紫罗兰", 292, 0.155, 185, 0x8E5CE6},
    };
    return palettes;
}

std::expected<std::string, std::string> palette_css(std::span<const Palette> palettes)
{
    std::string css;
    for (const auto& palette : palettes)
    {
        // Never interpolate an unchecked token or display name into a selector.
        if (!valid_theme_id(palette.id))
            return std::unexpected("invalid palette identifier");
        if (!std::isfinite(palette.hue) || !std::isfinite(palette.chroma) || !std::isfinite(palette.tertiary_hue))
            return std::unexpected(std::format("non-finite color in palette '{}'", palette.id));
        if (palette.id == builtin_palettes().front().id)
            css += ":root, ";
        css += std::format(":root[data-seed=\"{}\"] {{ --seed-h: {}; --seed-c: {}; --tert-h: {}; }}\n",
                           palette.id, palette.hue, palette.chroma, palette.tertiary_hue);
        const auto swatch = palette.swatch_rgb ? std::format("#{:06X}", *palette.swatch_rgb)
                                              : std::format("oklch(0.55 {} {})", palette.chroma, palette.hue);
        css += std::format("[data-seed-option=\"{}\"] .swatch {{ background: {}; }}\n", palette.id, swatch);
    }
    return css;
}
} // namespace formlight::folio
