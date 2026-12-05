import std;
import formlight.folio.link_diagnostics;
import formlight.folio.markdown_content;
import formlight.folio.theme_pages;

namespace
{
using namespace formlight::folio;

bool check_html_attributes()
{
    constexpr std::string_view html = R"html(
<!-- <div id=comment> --><DIV data-id=no ID='real&amp;id' id=duplicate title="> <i id=fake>">
<A NaMe=bookmark ID="&#x5B89;&#35013;">link</A><span name=not-an-anchor></span>
<div id id=ignored></div><div id=unquoted/path></div><div id="&amp;lt;"></div>
<div id="&#128-&copy-&copycat-&copy=x"></div><b id="&NotEqualTilde;"></b>
<script id=script>"</scriptlike><i id=script-text>"</SCRIPT >
<style>.x::after {content:"<a id=style-text>"}</style>
<textarea><p id=textarea-text></textarea><title><i id=title-text></title>
<template id=outer><template id=inner><a name=nested></template><b id=inert></b></template>
<div id=after></div><span id='unfinished
)html";
    const auto ids = read_html_anchors(html);
    const std::set<std::string, std::less<>> expected{
        "real&id", "bookmark", "安装", "unquoted/path", "&lt;", "€-©-&copycat-&copy=x",
        "\u2242\u0338", "script", "outer", "after"};
    if (ids == expected)
        return true;
    for (const auto& id : ids)
        std::cerr << "Found ID '" << id << "'\n";
    return false;
}

bool check_article_page()
{
    constexpr std::string_view page = "notes/post.md";
    const ArticleRoutes routes{{std::string(page), "articles/post.html"}};
    const std::string source =
        "# Example\n\n### Details\n\nOne[^note] and again[^note].\n\n"
        "<span id='作者&amp;图'>图</span>\n\n"
        "[heading](#details) [note](#fn:1) [back](#fnref:1-2) [layout](#article-body)\n"
        "[raw](#作者%26图) [missing](#fn:2) [code](#literal)\n\n"
        "~~~html\n<b id=literal>example</b>\n~~~\n\n"
        "[^note]: Footnote.\n";
    auto content = read_markdown_content(page, source, 0, &routes);
    Post post{"Example", std::move(content.body_html)};
    post.title_html = std::move(content.title_html);
    post.sidebar.shortcuts.links.push_back({"正文", "#article-body"});
    HtmlWriter out;
    render_post(out, post);

    const auto& path = routes.at(std::string(page));
    PublishedTargets published;
    published.add_page(path, "<i id='literal'></i>");
    published.add_page(path, out.view()); // Replace obsolete anchors with the final page.
    published.add_file(path);             // Registering its path again must retain the inventory.
    const auto refs = read_markdown_references(source);
    const auto issues = published.check_links(routes, page, refs);
    if (issues.size() == 2 && issues[0].reference.target == "#fn:2" && issues[1].reference.target == "#literal" &&
        std::holds_alternative<MissingAnchor>(issues[0].target) && std::holds_alternative<MissingAnchor>(issues[1].target))
        return true;
    for (const auto& issue : issues)
        std::cerr << issue.format() << '\n';
    return false;
}
} // namespace

int main()
{
    return check_html_attributes() && check_article_page() ? 0 : 1;
}
