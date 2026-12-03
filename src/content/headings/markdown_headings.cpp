module;
#include <md4c.h>
#include <entity.h>

module formlight.folio.markdown_headings;
import formlight.folio.content_urls;
import formlight.folio.heading_id;
import formlight.folio.markdown_parser;
import formlight.folio.source_text;
import std;

namespace formlight::folio
{
namespace
{
struct HeadingCollector
{
    std::string_view body;
    std::vector<MarkdownHeading> headings;
    struct ExplicitMarker
    {
        std::size_t heading_index;
        std::string_view raw;
    };
    std::vector<ExplicitMarker> markers;
    std::string_view candidate;
    unsigned span_depth = 0;
    bool in_heading = false;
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
    if (type != MD_BLOCK_H)
        return 0;
    auto& collector = *static_cast<HeadingCollector*>(userdata);
    try
    {
        const auto& heading = *static_cast<const MD_BLOCK_H_DETAIL*>(detail);
        const auto last_line = collector.body.substr(heading.last_line_beg, heading.last_line_end - heading.last_line_beg);
        collector.candidate = heading_id_marker(last_line);
        collector.headings.push_back({heading.level, {}, {}});
        collector.span_depth = 0;
        collector.previous_break = false;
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
        // The marker is the last raw "{#" on the last content line. Match its
        // address too: an earlier literal may have exactly the same spelling.
        const auto marker = collector.candidate;
        const std::string_view chunk(data, size);
        if (!marker.empty() && type == MD_TEXT_NORMAL && collector.span_depth == 0)
        {
            const auto opener = chunk.rfind("{#");
            if (opener != chunk.npos && data + opener == marker.data())
            {
                const auto prefix = trim_end_unicode_space(chunk.substr(0, opener));
                if (collector.previous_break && prefix.empty())
                    text.pop_back();
                text.append(prefix);
                collector.markers.push_back({collector.headings.size() - 1, marker});
                collector.in_heading = false;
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

void assign_automatic_heading_ids(std::span<MarkdownHeading> headings)
{
    // Every occupied ID can itself be the base of a later heading.
    std::unordered_map<std::string, std::size_t> next_suffix;
    for (const auto& heading : headings)
        if (!heading.id.empty())
            next_suffix.try_emplace(heading.id, 2);

    for (auto& heading : headings)
    {
        if (!heading.id.empty())
            continue;
        auto base = automatic_id_base(heading.text);
        const auto [entry, available] = next_suffix.try_emplace(base, 2);
        if (available)
        {
            heading.id = std::move(base);
            continue;
        }

        // References to map elements remain valid when an insertion rehashes.
        auto& suffix = entry->second;
        do
        {
            heading.id = std::format("{}-{}", base, suffix++);
        } while (!next_suffix.try_emplace(heading.id, 2).second);
    }
}
} // namespace

std::expected<std::vector<MarkdownHeading>, HeadingIdError>
read_markdown_headings(std::string_view source_path, std::string_view source, std::size_t body_offset)
{
    auto body = source.substr(body_offset);
    if (body_offset == 0 && body.starts_with("\xef\xbb\xbf"))
        body.remove_prefix(3);

    MD_PARSER parser{};
    parser.flags = MD_FLAG_LATEXMATHSPANS;
    parser.enter_block = enter_block;
    parser.leave_block = leave_block;
    parser.enter_span = [](MD_SPANTYPE, void*, void* userdata) {
        auto& collector = *static_cast<HeadingCollector*>(userdata);
        if (collector.in_heading)
            ++collector.span_depth;
        return 0;
    };
    parser.leave_span = [](MD_SPANTYPE, void*, void* userdata) {
        auto& collector = *static_cast<HeadingCollector*>(userdata);
        if (collector.in_heading)
            --collector.span_depth;
        return 0;
    };
    parser.text = collect_text;
    HeadingCollector collector{body};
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
        collector.headings[index].id = id;
    }
    assign_automatic_heading_ids(collector.headings);
    return std::move(collector.headings);
}

std::vector<TocEntry> make_table_of_contents(std::span<const MarkdownHeading> headings)
{
    std::vector<TocEntry> entries;
    for (const auto& heading : headings)
        if (heading.level >= 2 && heading.level <= 6 && !heading.id.empty())
            entries.push_back({heading.level, heading.text, fragment_href(heading.id)});
    return entries;
}
} // namespace formlight::folio
