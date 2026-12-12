export module formlight.folio.font_family;

import std;

namespace formlight::folio
{
// A single family, never a font shorthand, a stack or an asset URL.
export class FontFamily
{
public:
    static std::optional<FontFamily> parse(std::string_view text);
    std::string css() const;

private:
    explicit FontFamily(std::string_view name) : name_(name) {}
    std::string name_;
};
}
