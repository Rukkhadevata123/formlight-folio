module;
#include <md4c.h>

export module formlight.folio.markdown_parser;
import std;

namespace formlight::folio
{
// Unused callbacks may be null. A callback that catches an exception must save it and return nonzero.
export void parse_markdown(std::string_view body, MD_PARSER parser, void* userdata, const std::exception_ptr& callback_error);
} // namespace formlight::folio
