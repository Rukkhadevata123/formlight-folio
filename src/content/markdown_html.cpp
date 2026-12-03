module formlight.folio.markdown_content;
import formlight.folio.content_urls;
import std;

namespace formlight::folio
{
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
            content.title_html = HtmlFragment{std::move(title)};
        else
            body.push_back('\n');
    }
    body.append(rendered.substr(cursor));
    content.body_html = HtmlFragment{std::move(body)};
}
} // namespace formlight::folio
