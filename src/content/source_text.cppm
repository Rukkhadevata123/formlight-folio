export module formlight.folio.source_text;

import std;

namespace formlight::folio
{
// Byte length of a leading ASCII letter/digit or supported East Asian scalar; zero for other input.
export std::size_t word_character_size(std::string_view text);
// Theme identifiers are case-sensitive ASCII tokens: [A-Za-z][A-Za-z0-9_-]*.
export bool valid_theme_id(std::string_view text);
export std::string_view next_line(std::string_view source, std::size_t& offset);
export std::string_view trim_ascii_space(std::string_view text);
export std::string_view trim_unicode_space(std::string_view text);
export void collapse_unicode_space(std::string& text);
export struct SourcePosition
{
    std::size_t line = 1;
    std::size_t column = 1; // One-based UTF-16 code units.
};

// Visit original UTF-8 byte offsets in ascending order.
export class SourceCursor
{
public:
    explicit SourceCursor(std::string_view source);
    SourcePosition advance_to(std::size_t offset);

private:
    std::string_view source_;
    std::size_t offset_;
    SourcePosition position_;
};
export std::size_t utf16_column(std::string_view source, std::size_t source_line, std::size_t scalar_column);
} // namespace formlight::folio
