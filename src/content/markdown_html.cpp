module formlight.folio.markdown_content;
import formlight.folio.content_urls;
import formlight.folio.source_text;
import std;

namespace formlight::folio
{
void FootnoteHtml::reference(std::string& html, unsigned note)
{
    if (counts_.size() < note)
        counts_.resize(note);
    // One byte reserves a position even at a heading boundary; resolve() uses offsets, not a text search.
    insertions_.push_back({html.size(), note, ++counts_[note - 1]});
    html.push_back('\0');
}

void FootnoteHtml::backlinks(std::string& html, unsigned note)
{
    insertions_.push_back({html.size(), note, 0});
    html.push_back('\0');
}

void FootnoteHtml::resolve(std::string& html, std::span<HeadingHtmlRange> headings) const
{
    if (insertions_.empty())
        return;

    // Each note owns a contiguous range of reference IDs, including citations from later notes.
    std::vector<unsigned> first(counts_.size());
    std::exclusive_scan(counts_.begin(), counts_.end(), first.begin(), 1u);

    std::string result;
    result.reserve(html.size());
    std::size_t cursor = 0;
    auto next = insertions_.begin();
    const auto copy_until = [&](std::size_t end) {
        while (next != insertions_.end() && next->offset < end)
        {
            const auto [offset, note, occurrence] = *next++;
            result.append(html, cursor, offset - cursor);
            cursor = offset + 1;
            const auto start = first[note - 1];
            if (occurrence != 0)
                std::format_to(std::back_inserter(result),
                               "<a id=\"fnref:{0}\" href=\"#fn:{1}\" class=\"footnote-ref\"><sup>{1}</sup></a>",
                               start + occurrence - 1, note);
            else
            {
                for (unsigned i = 0; i < counts_[note - 1]; ++i)
                    std::format_to(std::back_inserter(result),
                                   "<a href=\"#fnref:{}\" class=\"footnote-back-ref\">&#8617;</a>", start + i);
            }
        }
        result.append(html, cursor, end - cursor);
        cursor = end;
        return result.size();
    };

    for (auto& heading : headings)
    {
        heading.begin = copy_until(heading.begin);
        heading.end = copy_until(heading.end);
    }
    copy_until(html.size());
    html = std::move(result);
}

void append_container_open(std::string& html, std::string_view kind, std::string_view title)
{
    if (!html.empty() && html.back() != '\n')
        html.push_back('\n');
    const bool details = kind == "details";
    if (trim_unicode_space(title).empty())
    {
        if (details)
            title = "\u8be6\u60c5";
        else
            title = kind == "tip" ? "\u63d0\u793a" : "\u6ce8\u610f";
    }
    HtmlWriter escaped;
    escaped.append_html(title);
    if (details)
    {
        std::format_to(std::back_inserter(html), "<details class=\"custom-container details\">\n"
                       "<summary>{}</summary>\n", escaped.view());
        return;
    }
    std::format_to(std::back_inserter(html), "<aside class=\"custom-container {}\">\n"
                   "<p class=\"custom-container-title\">{}</p>\n", kind, escaped.view());
}

void append_code_block_open(std::string& html, std::string_view language)
{
    if (!html.empty() && html.back() != '\n')
        html.push_back('\n');

    HtmlWriter escaped;
    escaped.append_html(language);
    const auto name = escaped.view();
    std::format_to(std::back_inserter(html),
                   "<div class=\"code-block\" data-language=\"{}\">\n"
                   "<div class=\"code-toolbar\"><span class=\"code-language\">{}</span></div>\n",
                   name, name.empty() ? std::string_view("\u7eaf\u6587\u672c") : name);
    if (name.empty())
        html.append("<pre><code>");
    else
        std::format_to(std::back_inserter(html), "<pre><code class=\"language-{}\">", name);
}

void finish_markdown_html(MarkdownContent& content, std::string html,
                          std::span<const HeadingHtmlRange> ranges, bool has_title)
{
    if (ranges.empty())
    {
        content.body_html = HtmlFragment{std::move(html)};
        return;
    }

    // IDs are final only after all explicit IDs have been reserved. The recorded
    // ranges let us wrap inline HTML without interpreting author-supplied tags.
    const std::string_view rendered(html);
    std::string body;
    body.reserve(rendered.size());
    std::size_t cursor = 0;
    for (std::size_t i = 0; i < ranges.size(); ++i)
    {
        const auto [begin, end] = ranges[i];
        const auto& heading = content.headings[i];
        body.append(rendered.substr(cursor, begin - cursor));
        cursor = end;

        std::string title;
        const bool is_title = has_title && i == 0;
        auto& out = is_title ? title : body;
        // Both explicit and automatic IDs have passed the heading ID character rules.
        std::format_to(std::back_inserter(out), "<h{} id=\"{}\">", heading.level, heading.id);
        out.append(rendered.substr(begin, end - begin));
        if (heading.level >= 2)
            std::format_to(std::back_inserter(out), " <a class=\"heading-anchor\" href=\"{}\" aria-label=\"\u94fe\u63a5\u5230\u672c\u8282\">#</a>",
                           fragment_href(heading.id));
        std::format_to(std::back_inserter(out), "</h{}>", heading.level);
        if (is_title)
        {
            content.title_html = HtmlFragment{std::move(title)};
            ++cursor; // The title's block-ending newline belongs outside the body.
        }
    }
    body.append(rendered.substr(cursor));
    content.body_html = HtmlFragment{std::move(body)};
}
} // namespace formlight::folio
