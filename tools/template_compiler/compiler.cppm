export module formlight.folio.template_compiler;

import std;

namespace formlight::folio
{
void validate_raw_positions(std::string_view source, std::string_view source_name);
export std::string compile_post_template(std::string_view source, std::string_view source_name);
}
