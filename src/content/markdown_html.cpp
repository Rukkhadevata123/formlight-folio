module formlight.folio.markdown_content;
import formlight.folio.content_urls;
import formlight.folio.source_text;
import std;

namespace formlight::folio
{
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
