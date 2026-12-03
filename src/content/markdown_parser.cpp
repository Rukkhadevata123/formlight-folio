module;
#include <md4c.h>
#include <entity.h>

module formlight.folio.markdown_parser;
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

namespace
{
void append_codepoint(std::string& text, unsigned codepoint)
{
    if (codepoint == 0 || codepoint > 0x10ffff || (codepoint >= 0xd800 && codepoint <= 0xdfff))
        codepoint = 0xfffd;
    if (codepoint < 0x80)
    {
        text.push_back(static_cast<char>(codepoint));
        return;
    }

    unsigned prefix = 0xc0;
    unsigned shift = 6;
    if (codepoint >= 0x10000)
    {
        prefix = 0xf0;
        shift = 18;
    }
    else if (codepoint >= 0x800)
    {
        prefix = 0xe0;
        shift = 12;
    }
    text.push_back(static_cast<char>(prefix | (codepoint >> shift)));
    while (shift != 0)
    {
        shift -= 6;
        text.push_back(static_cast<char>(0x80 | ((codepoint >> shift) & 0x3f)));
    }
}

void append_entity(std::string& text, std::string_view entity)
{
    if (entity.starts_with("&#"))
    {
        auto digits = entity.substr(2, entity.size() - 3);
        const bool hexadecimal = digits.starts_with('x') || digits.starts_with('X');
        if (hexadecimal)
            digits.remove_prefix(1);
        unsigned codepoint{};
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), codepoint, hexadecimal ? 16 : 10);
        append_codepoint(text, error == std::errc{} && end == digits.data() + digits.size() ? codepoint : 0xfffd);
    }
    else if (const auto* named = entity_lookup(entity.data(), entity.size()))
    {
        append_codepoint(text, named->codepoints[0]);
        if (named->codepoints[1])
            append_codepoint(text, named->codepoints[1]);
    }
    else
        text.append(entity);
}
} // namespace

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
