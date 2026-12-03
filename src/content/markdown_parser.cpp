module;
#include <md4c.h>

module formlight.folio.markdown_parser;
import std;

namespace formlight::folio
{
void parse_markdown(std::string_view body, MD_PARSER parser, void* userdata, const std::exception_ptr& callback_error)
{
    if (body.empty())
        return;
    if (body.size() >= std::numeric_limits<MD_SIZE>::max())
        throw std::length_error("Markdown body exceeds the MD4C offset range");

    parser.flags |= MD_DIALECT_GITHUB;
    const auto ignore_block = [](MD_BLOCKTYPE, void*, void*) { return 0; };
    const auto ignore_span = [](MD_SPANTYPE, void*, void*) { return 0; };
    if (!parser.enter_block)
        parser.enter_block = ignore_block;
    if (!parser.leave_block)
        parser.leave_block = ignore_block;
    if (!parser.enter_span)
        parser.enter_span = ignore_span;
    if (!parser.leave_span)
        parser.leave_span = ignore_span;
    if (!parser.text)
        parser.text = [](MD_TEXTTYPE, const MD_CHAR*, MD_SIZE, void*) { return 0; };

    const int result = md_parse(body.data(), static_cast<MD_SIZE>(body.size()), &parser, userdata);
    if (callback_error)
        std::rethrow_exception(callback_error);
    if (result != 0)
        throw std::runtime_error("MD4C could not parse the Markdown body");
}
} // namespace formlight::folio
