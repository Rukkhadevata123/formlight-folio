module;
#include <md4c.h>
#include <entity.h>

module formlight.folio.markdown_content;
import formlight.folio.heading_id;
import formlight.folio.markdown_parser;
import formlight.folio.source_text;
import std;

namespace formlight::folio
{
namespace
{
enum class TextTarget { body, heading, skip };

struct ContentCollector
{
    std::string_view body;
    MarkdownContent content;
    struct ExplicitMarker
    {
        std::size_t heading_index;
        std::string_view raw;
    };
    std::vector<ExplicitMarker> markers;
    std::string_view candidate;
    unsigned span_depth = 0;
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
                collector.markers.push_back({collector.content.headings.size() - 1, marker});
                collector.target = TextTarget::skip;
                return 0;
            }
        }
        collector.previous_break = type == MD_TEXT_BR || type == MD_TEXT_SOFTBR;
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
    parser.enter_span = [](MD_SPANTYPE, void*, void* userdata) {
        auto& collector = *static_cast<ContentCollector*>(userdata);
        if (collector.target == TextTarget::heading)
            ++collector.span_depth;
        return 0;
    };
    parser.leave_span = [](MD_SPANTYPE, void*, void* userdata) {
        auto& collector = *static_cast<ContentCollector*>(userdata);
        if (collector.target == TextTarget::heading)
            --collector.span_depth;
        return 0;
    };
    parser.text = collect_text;
    ContentCollector collector{body};
    parse_markdown(body, parser, &collector, collector.error);

    // Footnote bodies can be emitted late. Diagnose the second definition in source order.
    std::ranges::sort(collector.markers, {}, [](const auto& marker) { return marker.raw.data(); });
    SourceCursor cursor(source);
    std::unordered_map<std::string_view, SourcePosition> definitions;
    for (const auto& [index, raw] : collector.markers)
    {
        const auto id = raw.substr(2, raw.size() - 3);
        const auto position = cursor.advance_to(static_cast<std::size_t>(raw.data() - source.data()));
        const auto error = [&](std::string message) {
            return std::unexpected(HeadingIdError{std::string(source_path), position.line, position.column, std::move(message)});
        };
        if (!valid_heading_id(id))
            return error(std::format("Invalid heading ID '{}'", id));
        const auto [first, inserted] = definitions.emplace(id, position);
        if (!inserted)
            return error(std::format("Duplicate heading ID '{}' (first defined at line {}, column {})",
                                     id, first->second.line, first->second.column));
        collector.content.headings[index].id = id;
    }
    assign_automatic_heading_ids(collector.content.headings);
    collapse_unicode_space(collector.content.search_text);
    return std::move(collector.content);
}

} // namespace formlight::folio
