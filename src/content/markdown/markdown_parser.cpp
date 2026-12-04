module;
#include <md4c.h>

module formlight.folio.markdown_parser;
import formlight.folio.html_entities;
import std;

namespace formlight::folio
{
std::string_view markdown_body(std::string_view source, std::size_t body_offset)
{
    auto body = source.substr(body_offset);
    if (body_offset == 0 && body.starts_with("\xef\xbb\xbf"))
        body.remove_prefix(3);
    return body;
}

MD_SIZE checked_markdown_size(std::string_view body)
{
    if (body.size() >= std::numeric_limits<MD_SIZE>::max())
        throw std::length_error("Markdown body exceeds the MD4C offset range");
    return static_cast<MD_SIZE>(body.size());
}

void parse_markdown(std::string_view body, MD_PARSER parser, void* userdata, const std::exception_ptr& callback_error)
{
    if (body.empty())
        return;

    parser.flags |= article_markdown_flags;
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

    const int result = md_parse(body.data(), checked_markdown_size(body), &parser, userdata);
    if (callback_error)
        std::rethrow_exception(callback_error);
    if (result != 0)
        throw std::runtime_error("MD4C could not parse the Markdown body");
}

void append_markdown_text(std::string& text, MD_TEXTTYPE type, std::string_view chunk)
{
    switch (type)
    {
    case MD_TEXT_BR:
    case MD_TEXT_SOFTBR:   text.push_back(' '); break;
    case MD_TEXT_NULLCHAR: text.append("\ufffd"); break;
    case MD_TEXT_ENTITY:   append_entity(text, chunk); break;
    default:               text.append(chunk); break;
    }
}

std::string decode_attribute(const MD_ATTRIBUTE& attribute)
{
    std::string value;
    MD_SIZE begin = 0;
    for (std::size_t i = 0; begin < attribute.size; ++i)
    {
        const auto end = attribute.substr_offsets[i + 1];
        append_markdown_text(value, attribute.substr_types[i], {attribute.text + begin, end - begin});
        begin = end;
    }
    return value;
}

} // namespace formlight::folio
