export module formlight.folio.html_entities;

import std;

namespace formlight::folio
{
export void append_entity(std::string& text, std::string_view entity);
export std::string decode_html_attribute(std::string_view value);
}
