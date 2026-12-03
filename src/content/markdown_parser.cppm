module;
#include <md4c.h>

export module formlight.folio.markdown_parser;
import std;

namespace formlight::folio
{
export constexpr unsigned article_markdown_flags = MD_DIALECT_GITHUB | MD_FLAG_FOLIOMATH | MD_FLAG_FOLIOCONTAINERS |
                                                  MD_FLAG_FOLIOFOOTNOTES;
export std::string_view markdown_body(std::string_view source, std::size_t body_offset);
export MD_SIZE checked_markdown_size(std::string_view body);

export void append_markdown_text(std::string& text, MD_TEXTTYPE type, std::string_view chunk);
export std::string decode_attribute(const MD_ATTRIBUTE& attribute);

// Unused callbacks may be null. A callback that catches an exception must save it and return nonzero.
export void parse_markdown(std::string_view body, MD_PARSER parser, void* userdata, const std::exception_ptr& callback_error);
} // namespace formlight::folio
