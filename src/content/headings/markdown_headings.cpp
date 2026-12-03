module;
#include <md4c.h>
#include <entity.h>

module formlight.folio.markdown_headings;
import formlight.folio.markdown_parser;
import std;

namespace formlight::folio
{
namespace
{
struct HeadingCollector
{
    std::vector<MarkdownHeading> headings;
    bool in_heading = false;
    std::exception_ptr error;
};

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

int enter_block(MD_BLOCKTYPE type, void* detail, void* userdata) noexcept
{
    if (type != MD_BLOCK_H)
        return 0;
    auto& collector = *static_cast<HeadingCollector*>(userdata);
    try
    {
        collector.headings.push_back({static_cast<const MD_BLOCK_H_DETAIL*>(detail)->level, {}});
        collector.in_heading = true;
        return 0;
    }
    catch (...)
    {
        collector.error = std::current_exception();
        return 1;
    }
}

int leave_block(MD_BLOCKTYPE type, void*, void* userdata) noexcept
{
    if (type == MD_BLOCK_H)
        static_cast<HeadingCollector*>(userdata)->in_heading = false;
    return 0;
}

int collect_text(MD_TEXTTYPE type, const MD_CHAR* data, MD_SIZE size, void* userdata) noexcept
{
    auto& collector = *static_cast<HeadingCollector*>(userdata);
    if (!collector.in_heading || type == MD_TEXT_HTML)
        return 0;
    try
    {
        auto& text = collector.headings.back().text;
        switch (type)
        {
        case MD_TEXT_BR:
        case MD_TEXT_SOFTBR:
            text.push_back(' ');
            break;
        case MD_TEXT_NULLCHAR:
            text.append("\ufffd");
            break;
        case MD_TEXT_ENTITY:
            append_entity(text, {data, size});
            break;
        default:
            text.append(data, size);
        }
        return 0;
    }
    catch (...)
    {
        collector.error = std::current_exception();
        return 1;
    }
}
} // namespace

std::vector<MarkdownHeading> read_markdown_headings(std::string_view source, std::size_t body_offset)
{
    auto body = source.substr(body_offset);
    if (body_offset == 0 && body.starts_with("\xef\xbb\xbf"))
        body.remove_prefix(3);

    MD_PARSER parser{};
    parser.flags = MD_FLAG_LATEXMATHSPANS;
    parser.enter_block = enter_block;
    parser.leave_block = leave_block;
    parser.text = collect_text;
    HeadingCollector collector{};
    parse_markdown(body, parser, &collector, collector.error);
    return std::move(collector.headings);
}
} // namespace formlight::folio
