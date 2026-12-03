module;
#include <entity.h>

module formlight.folio.html_entities;
import std;

namespace formlight::folio
{
namespace
{
void append_codepoint(std::string& text, unsigned codepoint)
{
    if (codepoint == 0 || codepoint > 0x10ffff || (codepoint >= 0xd800 && codepoint <= 0xdfff))
        codepoint = 0xfffd;
    if (codepoint < 0x80)
    {
        text.push_back(static_cast<char>(codepoint));
        return;
    }

    unsigned prefix = 0xc0;
    unsigned shift = 6;
    if (codepoint >= 0x10000)
    {
        prefix = 0xf0;
        shift = 18;
    }
    else if (codepoint >= 0x800)
    {
        prefix = 0xe0;
        shift = 12;
    }
    text.push_back(static_cast<char>(prefix | (codepoint >> shift)));
    while (shift != 0)
    {
        shift -= 6;
        text.push_back(static_cast<char>(0x80 | ((codepoint >> shift) & 0x3f)));
    }
}

} // namespace

void append_entity(std::string& text, std::string_view entity)
{
    if (entity.starts_with("&#"))
    {
        auto digits = entity.substr(2, entity.size() - 3);
        const bool hexadecimal = digits.starts_with('x') || digits.starts_with('X');
        if (hexadecimal)
            digits.remove_prefix(1);
        unsigned codepoint{};
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), codepoint, hexadecimal ? 16 : 10);
        append_codepoint(text, error == std::errc{} && end == digits.data() + digits.size() ? codepoint : 0xfffd);
    }
    else if (const auto* named = entity_lookup(entity.data(), entity.size()))
    {
        append_codepoint(text, named->codepoints[0]);
        if (named->codepoints[1])
            append_codepoint(text, named->codepoints[1]);
    }
    else
        text.append(entity);
}

namespace
{
bool ascii_alnum(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

// These HTML names can omit ';' in an attribute when followed by neither an alphanumeric nor '='.
bool permits_missing_semicolon(std::string_view name)
{
    static constexpr std::string_view names =
        " AElig AMP Aacute Acirc Agrave Aring Atilde Auml COPY Ccedil ETH Eacute Ecirc Egrave Euml GT Iacute Icirc"
        " Igrave Iuml LT Ntilde Oacute Ocirc Ograve Oslash Otilde Ouml QUOT REG THORN Uacute Ucirc Ugrave Uuml"
        " Yacute aacute acirc acute aelig agrave amp aring atilde auml brvbar ccedil cedil cent copy curren deg"
        " divide eacute ecirc egrave eth euml frac12 frac14 frac34 gt iacute icirc iexcl igrave iquest iuml laquo"
        " lt macr micro middot nbsp not ntilde oacute ocirc ograve ordf ordm oslash otilde ouml para plusmn pound"
        " quot raquo reg sect shy sup1 sup2 sup3 szlig thorn times uacute ucirc ugrave uml uuml yacute yen yuml ";
    return name.size() <= 6 && names.contains(std::format(" {} ", name));
}

std::size_t append_character_reference(std::string& out, std::string_view input)
{
    if (input.starts_with("&#"))
    {
        const bool hex = input.size() > 2 && (input[2] == 'X' || input[2] == 'x');
        const char* first = input.data() + (hex ? 3 : 2);
        unsigned codepoint{};
        const auto [end, error] = std::from_chars(first, input.data() + input.size(), codepoint, hex ? 16 : 10);
        if (end == first)
            return 0;
        // HTML numeric references in the C1 range use the Windows-1252 replacements.
        static constexpr unsigned c1[]{
            0x20ac, 0x81, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021, 0x02c6, 0x2030, 0x0160, 0x2039,
            0x0152, 0x8d, 0x017d, 0x8f, 0x90, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014,
            0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0x9d, 0x017e, 0x0178};
        if (codepoint >= 0x80 && codepoint <= 0x9f)
            codepoint = c1[codepoint - 0x80];
        append_codepoint(out, error == std::errc{} ? codepoint : 0xfffd);
        const auto size = static_cast<std::size_t>(end - input.data());
        return size + input.substr(size).starts_with(';');
    }

    std::size_t end = 1;
    while (end < input.size() && ascii_alnum(input[end]))
        ++end;
    if (end == 1)
        return 0;
    const auto suffix = input.substr(end);
    if (suffix.starts_with(';'))
    {
        append_entity(out, input.substr(0, end + 1));
        return end + 1;
    }
    if (suffix.starts_with('=') || !permits_missing_semicolon(input.substr(1, end - 1)))
        return 0;
    append_entity(out, std::string(input.substr(0, end)) + ';');
    return end;
}
} // namespace

std::string decode_html_attribute(std::string_view value)
{
    std::string result;
    while (!value.empty())
    {
        if (value.front() == '&')
        {
            const auto size = append_character_reference(result, value);
            if (size)
            {
                value.remove_prefix(size);
                continue;
            }
        }
        if (value.front() == '\r')
        {
            result += '\n';
            value.remove_prefix(value.starts_with("\r\n") ? 2 : 1);
            continue;
        }
        if (value.front() == '\0')
            append_codepoint(result, 0xfffd);
        else
            result += value.front();
        value.remove_prefix(1);
    }
    return result;
}
} // namespace formlight::folio
