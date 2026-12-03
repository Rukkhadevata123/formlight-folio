module;
#include <md4c-html.h>
#include <entity.h>

module formlight.folio.markdown_content;
import formlight.folio.markdown_parser;
import formlight.folio.source_text;
import std;

namespace formlight::folio
{
namespace
{
enum class TextTarget { body, heading, raw_html, heading_suffix };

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

bool is_mermaid(std::string_view language)
{
    const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
    return std::ranges::equal(language, std::string_view("mermaid"), {}, lower);
}

bool is_nonreading_label(MD_SPANTYPE type, const void* detail)
{
    return type == MD_SPAN_IMG ||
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
    unsigned nonreading_label_depth = 0;
    bool exclude_block_from_reading = false;
    TextTarget target = TextTarget::body;
    bool previous_break = false;
    MD_PARSER html_renderer{};
    void* html_context{};
    std::string html;
    std::vector<HeadingHtmlRange> heading_ranges;
    HeadingHtmlRange last_break{};
    bool first_block = true;
    bool has_title = false;
    std::exception_ptr error;
};

void append_html(const MD_CHAR* data, MD_SIZE size, void* userdata) noexcept
{
    auto& collector = *static_cast<ContentCollector*>(userdata);
    if (collector.error)
        return;
    try
    {
        collector.html.append(data, size);
    }
    catch (...)
    {
        collector.error = std::current_exception();
    }
}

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

std::string decode_attribute(const MD_ATTRIBUTE& attribute)
{
    std::string value;
    MD_SIZE begin = 0;
    for (std::size_t i = 0; begin < attribute.size; ++i)
    {
        const auto end = attribute.substr_offsets[i + 1];
        const std::string_view part(attribute.text + begin, end - begin);
        switch (attribute.substr_types[i])
        {
        case MD_TEXT_ENTITY:   append_entity(value, part); break;
        case MD_TEXT_NULLCHAR: value.append("\ufffd"); break;
        default:               value.append(part); break;
        }
        begin = end;
    }
    return value;
}

int enter_block(MD_BLOCKTYPE type, void* detail, void* userdata) noexcept
{
    auto& collector = *static_cast<ContentCollector*>(userdata);
    try
    {
        // Tight lists can start a nested block immediately after the parent item's text.
        collector.content.search_text.push_back(' ');
        collector.reading.inside_word = false;
        if (type == MD_BLOCK_HTML)
            collector.target = TextTarget::raw_html;
        const bool first = collector.first_block;
        if (type != MD_BLOCK_DOC && type != MD_BLOCK_BLANK)
            collector.first_block = false;
        if (type == MD_BLOCK_COLON_FENCE)
        {
            const auto& fence = *static_cast<const MD_BLOCK_COLON_FENCE_DETAIL*>(detail);
            append_container_open(collector.html, {fence.kind, fence.kind_size}, decode_attribute(fence.title));
            return 0;
        }
        if (type == MD_BLOCK_CODE)
        {
            const auto& code = *static_cast<const MD_BLOCK_CODE_DETAIL*>(detail);
            if (code.fence_char == '$')
            {
                collector.exclude_block_from_reading = true;
                if (!collector.html.empty() && collector.html.back() != '\n')
                    collector.html.push_back('\n');
                collector.html.append("<div class=\"math\">\n\\[\n");
            }
            else
            {
                const auto language = decode_attribute(code.lang);
                collector.exclude_block_from_reading = is_mermaid(language);
                append_code_block_open(collector.html, language);
            }
            return 0;
        }
        if (type != MD_BLOCK_H)
            return collector.html_renderer.enter_block(type, detail, collector.html_context);
        const auto& heading = *static_cast<const MD_BLOCK_H_DETAIL*>(detail);
        if (first && heading.level == 1)
        {
            // Reference definitions count as earlier blocks but emit no MD4C block callback.
            const auto prefix = collector.body.substr(0, heading.first_line_beg);
            const auto newline = prefix.find_last_of("\r\n");
            collector.has_title = newline == prefix.npos ||
                prefix.substr(0, newline).find_first_not_of(" \t\r\n") == prefix.npos;
        }
        collector.heading_ranges.push_back({collector.html.size(), collector.html.size()});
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

int leave_block(MD_BLOCKTYPE type, void* detail, void* userdata) noexcept
{
    auto& collector = *static_cast<ContentCollector*>(userdata);
    try
    {
        auto& text = collector.content.search_text;
        if (type == MD_BLOCK_H)
        {
            text.append(collector.content.headings.back().text);
            collector.heading_ranges.back().end = collector.html.size();
            collector.html.push_back('\n');
        }
        text.push_back(' ');
        collector.reading.inside_word = false;
        collector.target = TextTarget::body;
        if (type == MD_BLOCK_H)
            return 0;
        if (type == MD_BLOCK_COLON_FENCE)
        {
            const auto& fence = *static_cast<const MD_BLOCK_COLON_FENCE_DETAIL*>(detail);
            collector.html.append(std::string_view(fence.kind, fence.kind_size) == "details" ? "</details>\n" : "</aside>\n");
            return 0;
        }
        if (type == MD_BLOCK_CODE)
        {
            collector.exclude_block_from_reading = false;
            if (static_cast<const MD_BLOCK_CODE_DETAIL*>(detail)->fence_char == '$')
            {
                collector.html.append("\\]</div>\n");
                return 0;
            }
        }
        const int result = collector.html_renderer.leave_block(type, detail, collector.html_context);
        if (type == MD_BLOCK_CODE)
            collector.html.append("</div>\n");
        return result;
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
    if (collector.target == TextTarget::heading_suffix)
        return 0;
    if (collector.target == TextTarget::raw_html || type == MD_TEXT_HTML)
        return collector.html_renderer.text(type, data, size, collector.html_context);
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
                {
                    text.pop_back();
                    const auto range = collector.last_break;
                    collector.html.erase(range.begin, range.end - range.begin);
                }
                text.append(prefix);
                collector.reading.count(prefix);
                collector.markers.push_back({collector.content.headings.size() - 1, marker});
                collector.target = TextTarget::heading_suffix;
                return collector.html_renderer.text(type, data, static_cast<MD_SIZE>(prefix.size()), collector.html_context);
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
        if (!collector.exclude_block_from_reading && collector.nonreading_label_depth == 0 && type != MD_TEXT_LATEXMATH)
            collector.reading.count(std::string_view(text).substr(begin));
        const auto html_begin = collector.html.size();
        const int result = collector.html_renderer.text(type, data, size, collector.html_context);
        if (heading && collector.previous_break)
            collector.last_break = {html_begin, collector.html.size()};
        return result;
    }
    catch (...)
    {
        collector.error = std::current_exception();
        return 1;
    }
}

void setup_callbacks(MD_PARSER* callbacks, void** context, void* userdata) noexcept
{
    auto& state = *static_cast<ContentCollector*>(userdata);
    auto& parser = *callbacks;
    state.html_renderer = parser;
    state.html_context = *context;
    *context = userdata;
    parser.debug_log = nullptr;
    parser.enter_block = enter_block;
    parser.leave_block = leave_block;
    parser.enter_span = [](MD_SPANTYPE type, void* detail, void* userdata) {
        auto& collector = *static_cast<ContentCollector*>(userdata);
        if (is_nonreading_label(type, detail))
            ++collector.nonreading_label_depth;
        if (collector.target == TextTarget::heading)
            ++collector.span_depth;
        if (type == MD_SPAN_LATEXMATH)
        {
            // Image labels carry text in an HTML attribute and cannot contain tags.
            if (collector.target != TextTarget::heading_suffix && collector.nonreading_label_depth == 0)
            {
                constexpr std::string_view open = "<span class=\"math\">\\(";
                append_html(open.data(), static_cast<MD_SIZE>(open.size()), userdata);
            }
            return 0;
        }
        return collector.target == TextTarget::heading_suffix ? 0 :
            collector.html_renderer.enter_span(type, detail, collector.html_context);
    };
    parser.leave_span = [](MD_SPANTYPE type, void* detail, void* userdata) {
        auto& collector = *static_cast<ContentCollector*>(userdata);
        if (is_nonreading_label(type, detail))
            --collector.nonreading_label_depth;
        if (collector.target == TextTarget::heading)
            --collector.span_depth;
        if (type == MD_SPAN_LATEXMATH)
        {
            if (collector.target != TextTarget::heading_suffix && collector.nonreading_label_depth == 0)
            {
                constexpr std::string_view close = "\\)</span>";
                append_html(close.data(), static_cast<MD_SIZE>(close.size()), userdata);
            }
            return 0;
        }
        return collector.target == TextTarget::heading_suffix ? 0 :
            collector.html_renderer.leave_span(type, detail, collector.html_context);
    };
    parser.text = collect_text;
}
} // namespace

std::expected<MarkdownContent, HeadingIdError>
read_markdown_content(std::string_view source_path, std::string_view source, std::size_t body_offset)
{
    const auto body = markdown_body(source, body_offset);
    if (body.empty())
        return MarkdownContent{};
    ContentCollector collector{body};
    const int result = md_html_with_callbacks(body.data(), checked_markdown_size(body), append_html, &collector,
                                              article_markdown_flags, MD_HTML_FLAG_XHTML, setup_callbacks);
    if (collector.error)
        std::rethrow_exception(collector.error);
    if (result != 0)
        throw std::runtime_error("MD4C could not parse the Markdown body");

    auto& content = collector.content;
    if (auto ids = assign_heading_ids(source_path, source, content.headings, collector.markers); !ids)
        return std::unexpected(std::move(ids.error()));
    finish_markdown_html(content, std::move(collector.html), collector.heading_ranges, collector.has_title);
    collapse_unicode_space(content.search_text);
    content.reading_minutes = collector.reading.minutes();
    return std::move(content);
}

} // namespace formlight::folio
