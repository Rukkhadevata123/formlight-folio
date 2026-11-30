export module formlight.folio.template_compiler;

import std;

namespace formlight::folio
{
struct ContentDirective
{
    std::size_t offset;
    std::string_view keyword;
};
void validate_content_positions(std::string_view source, std::string_view source_name,
                                std::span<const ContentDirective> directives);
export std::string compile_post_template(std::string_view source, std::string_view source_name,
                                         std::optional<std::string_view> partial_name = std::nullopt);
}
