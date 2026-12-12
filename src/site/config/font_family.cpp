module formlight.folio.font_family;
import formlight.folio.source_text;
import std;

namespace formlight::folio
{
std::optional<FontFamily> FontFamily::parse(std::string_view text)
{
    if (text.find_first_of(",;{}()<>") != text.npos ||
        std::ranges::any_of(text, [](unsigned char c) { return c < 0x20 || c == 0x7f; }))
        return std::nullopt;
    text = trim_unicode_space(text);
    if (text.empty())
        return std::nullopt;
    return FontFamily(text);
}

std::string FontFamily::css() const
{
    std::string quoted{"\""};
    for (const char c : name_)
    {
        if (c == '"' || c == '\\')
            quoted += '\\';
        quoted += c;
    }
    quoted += '"';
    return quoted;
}
}
