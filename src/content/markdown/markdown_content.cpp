module;
#include <md4c-html.h>

module formlight.folio.markdown_content;
import formlight.folio.article_links;
import formlight.folio.markdown_parser;
import formlight.folio.source_text;
import std;

namespace formlight::folio
{
namespace
{
enum class TextTarget { body, heading, raw_html };

struct ReadingTime
{
    std::uint64_t characters = 0;
    std::uint64_t words = 0;
    bool inside_word = false;
    bool excluded_block = false;

    void block_boundary(bool excluded = false)
    {
        inside_word = false;
        excluded_block = excluded;
    }

    void count(std::string_view text)
    {
        if (excluded_block)
            return;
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

std::string_view table_cell_alignment(MD_ALIGN align)
{
    switch (align)
    {
    case MD_ALIGN_LEFT:   return "left";
    case MD_ALIGN_CENTER: return "center";
    case MD_ALIGN_RIGHT:  return "right";
    default:              return {};
    }
}

struct FootnoteSection
{
    struct Note
    {
        std::string body;
        unsigned references = 0;
    };
    std::vector<Note> notes;
    std::string article_html;

    void reference(std::string& html, const MD_SPAN_FOOTNOTE_REF_DETAIL& ref)
    {
        if (notes.size() < ref.id)
            notes.resize(ref.id);
        notes[ref.id - 1].references = ref.ref_id;
        std::format_to(std::back_inserter(html),
                       "<a id=\"fnref:{0}-{1}\" href=\"#fn:{0}\" class=\"footnote-ref\"><sup>{0}</sup></a>",
                       ref.id, ref.ref_id);
    }

    void finish(std::string& html)
    {
        // A later definition may cite an earlier one. Emit the list once all references are known.
        html = std::move(article_html);
        html.append("<div class=\"footnotes\">\n<hr />\n<ol>\n");
        for (std::size_t i = 0; i < notes.size(); ++i)
        {
            const auto& note = notes[i];
            std::format_to(std::back_inserter(html), "<li id=\"fn:{}\">\n<p>", i + 1);
            html.append(note.body);
            for (unsigned j = 0; j < note.references; ++j)
                std::format_to(std::back_inserter(html), "<a href=\"#fnref:{}-{}\" class=\"footnote-back-ref\">&#8617;</a>", i + 1, j + 1);
            html.append("</p>\n</li>\n");
        }
        html.append("</ol>\n</div>\n");
    }
};

HtmlWriter container_title(const MD_ATTRIBUTE& title)
{
    HtmlWriter html;
    std::string decoded;
    for (std::size_t i = 0; title.size && title.substr_offsets[i] < title.size; ++i)
    {
        const auto begin = title.substr_offsets[i];
        const std::string_view chunk(title.text + begin, title.substr_offsets[i + 1] - begin);
        if (title.substr_types[i] == MD_TEXT_CODE)
        {
            html.append_literal("<code>");
            bool first = true;
            for (auto part : chunk | std::views::split('\0'))
            {
                if (!first)
                    html.append_literal("\ufffd");
                html.append_html(std::string_view(part));
                first = false;
            }
            html.append_literal("</code>");
        }
        else
        {
            decoded.clear();
            append_markdown_text(decoded, title.substr_types[i], chunk);
            html.append_html(decoded);
        }
    }
    return html;
}

struct HtmlRenderer
{
    std::string_view source_page;
    const ArticleRoutes* routes{};
    MD_PARSER callbacks{};
    void* context{};
    std::string output;
    FootnoteSection footnotes;
    std::string_view paragraph_checkbox;

    void open_code(bool math, std::string_view language)
    {
        if (math)
        {
            if (!output.empty() && output.back() != '\n')
                output.push_back('\n');
            output.append("<div class=\"math\">\n\\[\n");
        }
        else
            append_code_block_open(output, language);
    }

    void open_task_list(bool ordered, unsigned start)
    {
        if (!output.empty() && output.back() != '\n')
            output.push_back('\n');
        output.append(ordered ? "<ol" : "<ul");
        if (ordered && start != 1)
            std::format_to(std::back_inserter(output), " start=\"{}\"", start);
        output.append(" class=\"contains-task-list\">\n");
    }

    int enter_block(MD_BLOCKTYPE type, void* detail)
    {
        if (type == MD_BLOCK_UL && static_cast<const MD_BLOCK_UL_DETAIL*>(detail)->contains_tasks)
        {
            open_task_list(false, 1);
            return 0;
        }
        if (type == MD_BLOCK_OL && static_cast<const MD_BLOCK_OL_DETAIL*>(detail)->contains_tasks)
        {
            open_task_list(true, static_cast<const MD_BLOCK_OL_DETAIL*>(detail)->start);
            return 0;
        }
        if (type == MD_BLOCK_LI && static_cast<const MD_BLOCK_LI_DETAIL*>(detail)->is_task)
        {
            const auto& item = *static_cast<const MD_BLOCK_LI_DETAIL*>(detail);
            const std::string_view checkbox = item.task_mark == ' '
                ? "<input disabled=\"disabled\" type=\"checkbox\" />"
                : "<input disabled=\"disabled\" type=\"checkbox\" checked=\"checked\" />";
            output.append("<li class=\"task-list-item\">");
            if (item.task_in_paragraph)
                paragraph_checkbox = checkbox;
            else
                output.append(checkbox);
            return 0;
        }
        if (type == MD_BLOCK_P && !paragraph_checkbox.empty())
        {
            output.append("<p>").append(std::exchange(paragraph_checkbox, {}));
            return 0;
        }
        if (type == MD_BLOCK_FOOTNOTE_DEF_SECTION)
        {
            output.swap(footnotes.article_html);
            return 0;
        }
        if (type == MD_BLOCK_FOOTNOTE_DEF)
            return 0; // The list item is written with its complete backlinks at section end.
        if (type == MD_BLOCK_COLON_FENCE)
        {
            const auto& fence = *static_cast<const MD_BLOCK_COLON_FENCE_DETAIL*>(detail);
            append_container_open(output, {fence.kind, fence.kind_size}, container_title(fence.title));
            return 0;
        }
        if (type == MD_BLOCK_TH || type == MD_BLOCK_TD)
        {
            const auto align = table_cell_alignment(static_cast<const MD_BLOCK_TD_DETAIL*>(detail)->align);
            if (!align.empty())
            {
                const auto tag = type == MD_BLOCK_TH ? "th" : "td";
                std::format_to(std::back_inserter(output), "<{} style=\"text-align: {};\">", tag, align);
                return 0;
            }
        }
        return callbacks.enter_block(type, detail, context);
    }

    int leave_block(MD_BLOCKTYPE type, void* detail)
    {
        if (type == MD_BLOCK_FOOTNOTE_DEF_SECTION)
        {
            footnotes.finish(output);
            return 0;
        }
        if (type == MD_BLOCK_FOOTNOTE_DEF)
        {
            const auto id = static_cast<const MD_BLOCK_FOOTNOTE_DEF_DETAIL*>(detail)->id;
            output.swap(footnotes.notes[id - 1].body);
            return 0;
        }
        if (type == MD_BLOCK_COLON_FENCE)
        {
            const auto& fence = *static_cast<const MD_BLOCK_COLON_FENCE_DETAIL*>(detail);
            output.append(std::string_view(fence.kind, fence.kind_size) == "details" ? "</details>\n" : "</aside>\n");
            return 0;
        }
        if (type == MD_BLOCK_CODE && static_cast<const MD_BLOCK_CODE_DETAIL*>(detail)->fence_char == '$')
        {
            output.append("\\]</div>\n");
            return 0;
        }
        const int result = callbacks.leave_block(type, detail, context);
        if (type == MD_BLOCK_CODE)
            output.append("</div>\n");
        return result;
    }

    int open_reference(MD_SPANTYPE type, void* detail, MD_ATTRIBUTE& destination)
    {
        const auto kind = type == MD_SPAN_IMG ? ReferenceKind::image : ReferenceKind::link;
        const MarkdownReference reference{kind, decode_attribute(destination)};
        const auto resolved = resolve_article_link(*routes, source_page, reference);
        if (!resolved.output_path)
            return callbacks.enter_span(type, detail, context);

        // MD4C escapes the resolved URL as one text segment during this callback.
        const auto size = checked_markdown_size(resolved.href);
        constexpr MD_TEXTTYPE text_type = MD_TEXT_NORMAL;
        const MD_OFFSET offsets[]{0, size};
        destination = {resolved.href.data(), size, &text_type, offsets};
        return callbacks.enter_span(type, detail, context);
    }

    int span(MD_SPANTYPE type, void* detail, bool entering, bool in_label)
    {
        if (routes && entering && !in_label)
        {
            if (type == MD_SPAN_IMG)
            {
                auto image = *static_cast<const MD_SPAN_IMG_DETAIL*>(detail);
                return open_reference(type, &image, image.src);
            }
            if (type == MD_SPAN_A)
            {
                auto link = *static_cast<const MD_SPAN_A_DETAIL*>(detail);
                if (!link.is_autolink)
                    return open_reference(type, &link, link.href);
            }
        }
        if (type == MD_SPAN_FOOTNOTE_REF)
        {
            if (entering)
                footnotes.reference(output, *static_cast<const MD_SPAN_FOOTNOTE_REF_DETAIL*>(detail));
            return 0;
        }
        if (type == MD_SPAN_LATEXMATH)
        {
            // Image labels carry text inside an attribute, where math tags must be suppressed.
            if (!in_label)
                output.append(entering ? "<span class=\"math\">\\(" : "\\)</span>");
            return 0;
        }
        const auto callback = entering ? callbacks.enter_span : callbacks.leave_span;
        return callback(type, detail, context);
    }

    int text(MD_TEXTTYPE type, std::string_view chunk)
    {
        return callbacks.text(type, chunk.data(), static_cast<MD_SIZE>(chunk.size()), context);
    }
};

struct ContentCollector
{
    std::string_view body;
    HeadingCapture headings;
    HtmlRenderer html;
    ReadingTime reading;
    MarkdownContent content;
    TextTarget target = TextTarget::body;
    unsigned nonreading_label_depth = 0;
    bool first_block = true;
    std::exception_ptr error;
};

void append_html(const MD_CHAR* data, MD_SIZE size, void* userdata) noexcept
{
    auto& collector = *static_cast<ContentCollector*>(userdata);
    if (collector.error)
        return;
    try
    {
        collector.html.output.append(data, size);
    }
    catch (...)
    {
        collector.error = std::current_exception();
    }
}

int enter_block(MD_BLOCKTYPE type, void* detail, void* userdata) noexcept
{
    auto& state = *static_cast<ContentCollector*>(userdata);
    try
    {
        // A nested tight list may start immediately after its parent item's text.
        state.content.search_text.push_back(' ');
        const bool first = state.first_block;
        if (type != MD_BLOCK_DOC && type != MD_BLOCK_BLANK)
            state.first_block = false;

        if (type == MD_BLOCK_CODE)
        {
            const auto& code = *static_cast<const MD_BLOCK_CODE_DETAIL*>(detail);
            const auto language = decode_attribute(code.lang);
            const bool math = code.fence_char == '$';
            state.reading.block_boundary(math || is_mermaid(language));
            state.html.open_code(math, language);
            return 0;
        }
        state.reading.block_boundary();
        if (type == MD_BLOCK_H)
        {
            const auto& h = *static_cast<const MD_BLOCK_H_DETAIL*>(detail);
            state.headings.begin(h.level, state.body.substr(0, h.first_line_beg), first, state.html.output.size());
            state.target = TextTarget::heading;
            return 0;
        }
        if (type == MD_BLOCK_HTML)
            state.target = TextTarget::raw_html;
        return state.html.enter_block(type, detail);
    }
    catch (...)
    {
        state.error = std::current_exception();
        return 1;
    }
}

int leave_block(MD_BLOCKTYPE type, void* detail, void* userdata) noexcept
{
    auto& state = *static_cast<ContentCollector*>(userdata);
    try
    {
        if (type == MD_BLOCK_H)
            state.headings.end(state.content, state.html.output);
        state.content.search_text.push_back(' ');
        state.reading.block_boundary();
        state.target = TextTarget::body;
        return type == MD_BLOCK_H ? 0 : state.html.leave_block(type, detail);
    }
    catch (...)
    {
        state.error = std::current_exception();
        return 1;
    }
}

int collect_text(MD_TEXTTYPE type, const MD_CHAR* data, MD_SIZE size, void* userdata) noexcept
{
    auto& state = *static_cast<ContentCollector*>(userdata);
    try
    {
        const std::string_view chunk(data, size);
        if (state.target == TextTarget::raw_html || type == MD_TEXT_HTML)
            return state.html.text(type, chunk);

        const bool heading = state.target == TextTarget::heading;
        auto& text = heading ? state.headings.text() : state.content.search_text;
        const auto begin = text.size();
        append_markdown_text(text, type, chunk);
        if (state.nonreading_label_depth == 0 && type != MD_TEXT_LATEXMATH)
            state.reading.count(std::string_view(text).substr(begin));

        return state.html.text(type, chunk);
    }
    catch (...)
    {
        state.error = std::current_exception();
        return 1;
    }
}

int span_event(MD_SPANTYPE type, void* detail, void* userdata, bool entering) noexcept
{
    auto& state = *static_cast<ContentCollector*>(userdata);
    try
    {
        const bool in_label = state.nonreading_label_depth != 0;
        if (is_nonreading_label(type, detail))
        {
            if (entering)
                ++state.nonreading_label_depth;
            else
                --state.nonreading_label_depth;
        }
        return state.html.span(type, detail, entering, in_label);
    }
    catch (...)
    {
        state.error = std::current_exception();
        return 1;
    }
}

void setup_callbacks(MD_PARSER* callbacks, void** context, void* userdata) noexcept
{
    auto& state = *static_cast<ContentCollector*>(userdata);
    state.html.callbacks = *callbacks;
    state.html.context = *context;
    *context = userdata;
    callbacks->debug_log = nullptr;
    callbacks->enter_block = enter_block;
    callbacks->leave_block = leave_block;
    callbacks->enter_span = [](MD_SPANTYPE type, void* detail, void* data) { return span_event(type, detail, data, true); };
    callbacks->leave_span = [](MD_SPANTYPE type, void* detail, void* data) { return span_event(type, detail, data, false); };
    callbacks->text = collect_text;
}
} // namespace

MarkdownContent read_markdown_content(std::string_view source_path, std::string_view source,
                                      std::size_t body_offset, const ArticleRoutes* routes)
{
    const auto body = markdown_body(source, body_offset);
    if (body.empty())
        return MarkdownContent{};
    ContentCollector collector{.body = body, .html = {.source_page = source_path, .routes = routes}};
    const int result = md_html_with_callbacks(body.data(), checked_markdown_size(body), append_html, &collector,
                                              article_markdown_flags, MD_HTML_FLAG_XHTML, setup_callbacks);
    if (collector.error)
        std::rethrow_exception(collector.error);
    if (result != 0)
        throw std::runtime_error("MD4C could not parse the Markdown body");

    collector.content.body_html = HtmlFragment{std::move(collector.html.output)};
    collapse_unicode_space(collector.content.search_text);
    collector.content.reading_minutes = collector.reading.minutes();
    return std::move(collector.content);
}
} // namespace formlight::folio
