#include <md4c.h>
#include <nlohmann/json.hpp>
#include <toml++/toml.hpp>

#include <iostream>
#include <string_view>

namespace {
bool parses_markdown_heading()
{
    bool saw_heading = false;
    MD_PARSER parser{};
    parser.enter_block = [](MD_BLOCKTYPE type, void*, void* user) {
        if (type == MD_BLOCK_H) {
            *static_cast<bool*>(user) = true;
        }
        return 0;
    };
    parser.leave_block = [](MD_BLOCKTYPE, void*, void*) { return 0; };
    parser.enter_span = [](MD_SPANTYPE, void*, void*) { return 0; };
    parser.leave_span = parser.enter_span;
    parser.text = [](MD_TEXTTYPE, const MD_CHAR*, MD_SIZE, void*) { return 0; };

    constexpr std::string_view markdown = "# Folio\n";
    return md_parse(markdown.data(), static_cast<MD_SIZE>(markdown.size()), &parser, &saw_heading) == 0 && saw_heading;
}
} // namespace

int main()
{
    const auto site = toml::parse("title = 'Folio'");
    if (site["title"].value<std::string_view>() != "Folio") {
        std::cerr << "toml++ did not read the site title\n";
        return 1;
    }

    const auto manifest = nlohmann::json::array({"index.html"});
    if (manifest.dump() != R"(["index.html"])") {
        std::cerr << "nlohmann/json did not serialize the output path\n";
        return 1;
    }

    if (!parses_markdown_heading()) {
        std::cerr << "MD4C did not recognize the heading\n";
        return 1;
    }
}
