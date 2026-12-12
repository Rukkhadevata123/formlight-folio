module formlight.folio.source_text;
import std;

namespace formlight::folio
{
namespace
{
bool east_asian_character(char32_t c)
{
    return (c >= 0x3400 && c <= 0x4dbf) || (c >= 0x4e00 && c <= 0x9fff) ||
           (c >= 0xf900 && c <= 0xfaff) || (c >= 0x20000 && c <= 0x323af) ||
           (c >= 0x3041 && c <= 0x3096) || (c >= 0x30a1 && c <= 0x30fa) ||
           (c >= 0xac00 && c <= 0xd7a3);
}

} // namespace

bool valid_theme_id(std::string_view text)
{
    constexpr std::string_view letters = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
    return !text.empty() && letters.contains(text.front()) && std::ranges::all_of(text, [letters](char c) {
        return letters.contains(c) || (c >= '0' && c <= '9') || c == '_' || c == '-';
    });
}

std::size_t word_character_size(std::string_view text)
{
    if (text.empty())
        return 0;
    const auto lead = static_cast<unsigned char>(text.front());
    if (lead < 0x80)
        return (lead >= 'a' && lead <= 'z') || (lead >= 'A' && lead <= 'Z') || (lead >= '0' && lead <= '9') ? 1 : 0;

    // Every supported non-ASCII scalar uses three or four UTF-8 bytes.
    if (lead < 0xe0 || lead > 0xf4)
        return 0;
    const std::size_t width = lead >= 0xf0 ? 4 : 3;
    if (text.size() < width)
        return 0;
    char32_t scalar = lead & (width == 4 ? 0x07 : 0x0f);
    for (unsigned char byte : text.substr(1, width - 1))
    {
        if ((byte & 0xc0) != 0x80)
            return 0;
        scalar = (scalar << 6) | (byte & 0x3f);
    }
    if ((width == 4 && scalar < 0x10000) || !east_asian_character(scalar))
        return 0;
    return width;
}

std::string_view next_line(std::string_view source, std::size_t& offset)
{
    const auto start = offset;
    const auto end = source.find_first_of("\r\n", start);
    if (end == source.npos)
        offset = source.size();
    else
        offset = end + (source.substr(end).starts_with("\r\n") ? 2 : 1);
    return source.substr(start, end - start);
}

std::string_view trim_ascii_space(std::string_view text)
{
    constexpr std::string_view spaces = " \t\r\n\f\v";
    const auto first = text.find_first_not_of(spaces);
    if (first == text.npos)
        return {};
    return text.substr(first, text.find_last_not_of(spaces) - first + 1);
}

namespace
{
    constexpr std::string_view non_ascii_spaces[]{
        "\u0085", "\u00a0", "\u1680", "\u2000", "\u2001", "\u2002", "\u2003", "\u2004", "\u2005", "\u2006",
        "\u2007", "\u2008", "\u2009", "\u200a", "\u2028", "\u2029", "\u202f", "\u205f", "\u3000"
    };

    std::size_t leading_space_size(std::string_view text)
    {
        const auto byte = static_cast<unsigned char>(text.front());
        if (byte < 0x80)
            return std::string_view(" \t\r\n\f\v").contains(text.front()) ? 1 : 0;
        if ((byte & 0xc0) == 0xc0)
            for (auto space : non_ascii_spaces)
                if (text.starts_with(space))
                    return space.size();
        return 0;
    }
}

static std::string_view trim_end_unicode_space(std::string_view text)
{
    for (;;)
    {
        const auto last = text.find_last_not_of(" \t\r\n\f\v");
        if (last == text.npos)
            return {};
        text = text.substr(0, last + 1);
        const auto size = text.size();
        for (auto space : non_ascii_spaces)
            if (text.ends_with(space))
                text.remove_suffix(space.size());
        if (text.size() == size)
            return text;
    }
}

std::string_view trim_unicode_space(std::string_view text)
{
    text = trim_end_unicode_space(text);
    while (!text.empty())
    {
        const auto width = leading_space_size(text);
        if (width == 0)
            break;
        text.remove_prefix(width);
    }
    return text;
}

void collapse_unicode_space(std::string& text)
{
    std::string_view remaining(text);
    std::size_t written = 0;
    bool pending_space = false;
    while (!remaining.empty())
    {
        const auto width = leading_space_size(remaining);
        if (width != 0)
        {
            pending_space = written != 0;
            remaining.remove_prefix(width);
            continue;
        }
        if (pending_space)
            text[written++] = ' ';
        text[written++] = remaining.front();
        remaining.remove_prefix(1);
        pending_space = false;
    }
    text.resize(written);
}

SourceCursor::SourceCursor(std::string_view source)
    : source_(source), offset_(source.starts_with("\xef\xbb\xbf") ? 3 : 0)
{
}

SourcePosition SourceCursor::advance_to(std::size_t offset)
{
    while (offset_ < offset)
    {
        const auto byte = static_cast<unsigned char>(source_[offset_++]);
        if (byte == '\r' || byte == '\n')
        {
            if (byte == '\r' && offset_ < source_.size() && source_[offset_] == '\n')
                ++offset_;
            ++position_.line;
            position_.column = 1;
        }
        else if ((byte & 0xc0) != 0x80)
        {
            // Only supplementary scalars occupy two UTF-16 code units.
            position_.column += byte >= 0xf0 ? 2 : 1;
        }
    }
    return position_;
}

std::size_t utf16_column(std::string_view source, std::size_t source_line, std::size_t scalar_column)
{
    std::size_t start = 0;
    for (std::size_t line = 1; line < source_line && start < source.size(); ++line)
        next_line(source, start);
    const auto text = next_line(source, start);
    // toml++ counts Unicode scalars. Each supplementary scalar adds a second editor column.
    std::size_t column = scalar_column;
    std::size_t scalar = 1;
    for (unsigned char byte : text)
    {
        if (scalar >= scalar_column)
            break;
        if ((byte & 0xc0) != 0x80)
        {
            ++scalar;
            if (byte >= 0xf0)
                ++column;
        }
    }
    return column;
}
} // namespace formlight::folio
