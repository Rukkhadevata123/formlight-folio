module formlight.folio.markdown_content;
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

} // namespace formlight::folio
