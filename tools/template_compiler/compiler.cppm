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
export struct PostPage {};
export struct PostLayout {};
export struct PostPartial { std::string_view name; std::string_view model = "Post"; };
export using PostTemplate = std::variant<PostPage, PostLayout, PostPartial>;

export std::string compile_post_template(std::string_view source, std::string_view source_name,
                                         PostTemplate target = PostPage{});
}
