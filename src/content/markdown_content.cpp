module;
#include <md4c.h>
#include <entity.h>

module formlight.folio.markdown_content;
import formlight.folio.markdown_parser;
import formlight.folio.source_text;
import std;

namespace formlight::folio
{
namespace
{
enum class TextTarget { body, heading, skip };

struct ReadingTime
{
    std::uint64_t characters = 0;
    std::uint64_t words = 0;
    bool inside_word = false;

    void count(std::string_view text)
    {
        while (!text.empty())
        {
            const auto width = word_character_size(text);
            if (width > 1)
                ++characters;
            else if (width == 1 && !inside_word)
                ++words;
            inside_word = width == 1;
            text.remove_prefix(width == 0 ? 1 : width);
        }
    }

    std::uint64_t minutes() const
    {
        // Use the common denominator of 300 characters/min and 200 words/min; round only once.
        return std::max<std::uint64_t>(1, (2 * characters + 3 * words + 599) / 600);
    }
};

bool mermaid_fence(const MD_BLOCK_CODE_DETAIL& code)
{
    if (code.lang.size == 0)
        return false;
    const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
    return std::ranges::equal(std::string_view(code.lang.text, code.lang.size), std::string_view("mermaid"), {}, lower);
}

bool excluded_reading_span(MD_SPANTYPE type, const void* detail)
{
    return type == MD_SPAN_IMG || type == MD_SPAN_LATEXMATH || type == MD_SPAN_LATEXMATH_DISPLAY ||
           (type == MD_SPAN_A && static_cast<const MD_SPAN_A_DETAIL*>(detail)->is_autolink);
}

struct ContentCollector
{
    std::string_view body;
    MarkdownContent content;
    std::vector<ExplicitHeadingMarker> markers;
    std::string_view candidate;
    unsigned span_depth = 0;
    ReadingTime reading;
    unsigned excluded_reading_spans = 0;
    bool in_mermaid = false;
    TextTarget target = TextTarget::body;
    bool previous_break = false;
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
    auto& collector = *static_cast<ContentCollector*>(userdata);
    try
    {
        // Tight lists can start a nested block immediately after the parent item's text.
        collector.content.search_text.push_back(' ');
        collector.reading.inside_word = false;
        if (type == MD_BLOCK_CODE)
            collector.in_mermaid = mermaid_fence(*static_cast<const MD_BLOCK_CODE_DETAIL*>(detail));
        if (type == MD_BLOCK_HTML)
            collector.target = TextTarget::skip;
        if (type != MD_BLOCK_H)
            return 0;
        const auto& heading = *static_cast<const MD_BLOCK_H_DETAIL*>(detail);
        const auto last_line = collector.body.substr(heading.last_line_beg, heading.last_line_end - heading.last_line_beg);
        collector.candidate = heading_id_marker(last_line);
        collector.content.headings.push_back({heading.level, {}, {}});
        collector.span_depth = 0;
        collector.previous_break = false;
        collector.target = TextTarget::heading;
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
    auto& collector = *static_cast<ContentCollector*>(userdata);
    try
    {
        auto& text = collector.content.search_text;
        if (type == MD_BLOCK_H)
            text.append(collector.content.headings.back().text);
        text.push_back(' ');
        collector.reading.inside_word = false;
        if (type == MD_BLOCK_CODE)
            collector.in_mermaid = false;
        collector.target = TextTarget::body;
        return 0;
    }
    catch (...)
    {
        collector.error = std::current_exception();
        return 1;
    }
}

int collect_text(MD_TEXTTYPE type, const MD_CHAR* data, MD_SIZE size, void* userdata) noexcept
{
    auto& collector = *static_cast<ContentCollector*>(userdata);
    if (collector.target == TextTarget::skip || type == MD_TEXT_HTML)
        return 0;
    try
    {
        const bool heading = collector.target == TextTarget::heading;
        auto& text = heading ? collector.content.headings.back().text : collector.content.search_text;
        // The marker is the last raw "{#" on the last content line. Match its
        // address too: an earlier literal may have exactly the same spelling.
        const auto marker = collector.candidate;
        const std::string_view chunk(data, size);
        if (heading && !marker.empty() && type == MD_TEXT_NORMAL && collector.span_depth == 0)
        {
            const auto opener = chunk.rfind("{#");
            if (opener != chunk.npos && data + opener == marker.data())
            {
                const auto prefix = trim_end_unicode_space(chunk.substr(0, opener));
                if (collector.previous_break && prefix.empty())
                    text.pop_back();
                text.append(prefix);
                collector.reading.count(prefix);
                collector.markers.push_back({collector.content.headings.size() - 1, marker});
                collector.target = TextTarget::skip;
                return 0;
            }
        }
        collector.previous_break = type == MD_TEXT_BR || type == MD_TEXT_SOFTBR;
        const auto begin = text.size();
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
        if (!collector.in_mermaid && collector.excluded_reading_spans == 0)
            collector.reading.count(std::string_view(text).substr(begin));
        return 0;
    }
    catch (...)
    {
        collector.error = std::current_exception();
        return 1;
    }
}

} // namespace

std::expected<MarkdownContent, HeadingIdError>
read_markdown_content(std::string_view source_path, std::string_view source, std::size_t body_offset)
{
    auto body = source.substr(body_offset);
    if (body_offset == 0 && body.starts_with("\xef\xbb\xbf"))
        body.remove_prefix(3);

    MD_PARSER parser{};
    parser.flags = MD_FLAG_LATEXMATHSPANS;
    parser.enter_block = enter_block;
    parser.leave_block = leave_block;
    parser.enter_span = [](MD_SPANTYPE type, void* detail, void* userdata) {
        auto& collector = *static_cast<ContentCollector*>(userdata);
        if (excluded_reading_span(type, detail))
            ++collector.excluded_reading_spans;
        if (collector.target == TextTarget::heading)
            ++collector.span_depth;
        return 0;
    };
    parser.leave_span = [](MD_SPANTYPE type, void* detail, void* userdata) {
        auto& collector = *static_cast<ContentCollector*>(userdata);
        if (excluded_reading_span(type, detail))
            --collector.excluded_reading_spans;
        if (collector.target == TextTarget::heading)
            --collector.span_depth;
        return 0;
    };
    parser.text = collect_text;
    ContentCollector collector{body};
    parse_markdown(body, parser, &collector, collector.error);

    auto& content = collector.content;
    if (auto ids = assign_heading_ids(source_path, source, content.headings, collector.markers); !ids)
        return std::unexpected(std::move(ids.error()));
    collapse_unicode_space(content.search_text);
    content.reading_minutes = collector.reading.minutes();
    return std::move(content);
}

} // namespace formlight::folio
