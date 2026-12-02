export module formlight.folio.source_text;

import std;

namespace formlight::folio
{
export std::string_view next_line(std::string_view source, std::size_t& offset);
export std::string_view trim_ascii_space(std::string_view text);
export std::string_view trim_unicode_space(std::string_view text);
export std::size_t utf16_column(std::string_view source, std::size_t source_line, std::size_t scalar_column);
} // namespace formlight::folio
