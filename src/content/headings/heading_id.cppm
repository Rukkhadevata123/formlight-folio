export module formlight.folio.heading_id;
import formlight.folio.markdown_headings;
import std;

namespace formlight::folio
{
export std::string_view heading_id_marker(std::string_view last_line);
export bool valid_heading_id(std::string_view id);
export void assign_automatic_heading_ids(std::span<MarkdownHeading> headings);
} // namespace formlight::folio
