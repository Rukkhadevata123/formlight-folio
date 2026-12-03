export module formlight.folio.heading_id;
import formlight.folio.source_text;
import std;

namespace formlight::folio
{
// Inspect raw spelling so escaped braces and entity expansions stay literal.
export std::string_view heading_id_marker(std::string_view last_line)
{
    const auto line = trim_end_unicode_space(last_line);
    if (!line.ends_with('}'))
        return {};
    const auto start = line.rfind("{#");
    if (start == line.npos)
        return {};
    const auto prefix = line.substr(0, start);
    const auto marker = line.substr(start);
    if ((!prefix.empty() && trim_end_unicode_space(prefix).size() == prefix.size()) || marker.contains('\\'))
        return {};
    return marker;
}

bool east_asian_id_character(char32_t c)
{
    return (c >= 0x3400 && c <= 0x4dbf) || (c >= 0x4e00 && c <= 0x9fff) ||
           (c >= 0xf900 && c <= 0xfaff) || (c >= 0x20000 && c <= 0x323af) ||
           (c >= 0x3041 && c <= 0x3096) || (c >= 0x30a1 && c <= 0x30fa) ||
           (c >= 0xac00 && c <= 0xd7a3);
}

export bool valid_heading_id(std::string_view id)
{
    if (id.empty())
        return false;
    while (!id.empty())
    {
        const auto lead = static_cast<unsigned char>(id.front());
        id.remove_prefix(1);
        if (lead < 0x80)
        {
            if ((lead >= 'a' && lead <= 'z') || (lead >= 'A' && lead <= 'Z') ||
                (lead >= '0' && lead <= '9') || std::string_view("-_.:").contains(static_cast<char>(lead)))
                continue;
            return false;
        }

        // Every supported non-ASCII scalar uses three or four UTF-8 bytes.
        if (lead < 0xe0 || lead > 0xf4)
            return false;
        const bool four_bytes = lead >= 0xf0;
        const std::size_t tails = four_bytes ? 3 : 2;
        if (id.size() < tails)
            return false;
        char32_t scalar = lead & (four_bytes ? 0x07 : 0x0f);
        for (unsigned char byte : id.substr(0, tails))
        {
            if ((byte & 0xc0) != 0x80)
                return false;
            scalar = (scalar << 6) | (byte & 0x3f);
        }
        if ((four_bytes && scalar < 0x10000) || !east_asian_id_character(scalar))
            return false;
        id.remove_prefix(tails);
    }
    return true;
}
} // namespace formlight::folio
