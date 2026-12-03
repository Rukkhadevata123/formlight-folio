export module formlight.folio.heading_id;
import std;

namespace formlight::folio
{
export std::string_view heading_id_marker(std::string_view last_line);
export bool valid_heading_id(std::string_view id);
export std::string automatic_id_base(std::string_view text);
} // namespace formlight::folio
