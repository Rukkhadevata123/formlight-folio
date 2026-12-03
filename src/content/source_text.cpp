module formlight.folio.source_text;
import std;

namespace formlight::folio
{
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
}

std::string_view trim_end_unicode_space(std::string_view text)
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
        const auto first = text.find_first_not_of(" \t\r\n\f\v");
        text.remove_prefix(first);
        const auto space = std::ranges::find_if(non_ascii_spaces, [&](auto s) { return text.starts_with(s); });
        if (space == std::end(non_ascii_spaces))
            break;
        text.remove_prefix(space->size());
    }
    return text;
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
