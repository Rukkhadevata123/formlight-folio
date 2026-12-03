import std;
import formlight.folio.article_links;
import formlight.folio.markdown_content;

namespace
{
using namespace formlight::folio;

bool check(const ArticleRoutes& routes, std::string_view page, const MarkdownReference& reference,
           std::string_view expected_href, std::optional<std::string_view> expected_path)
{
    const auto result = resolve_article_link(routes, page, reference);
    if (result.href == expected_href && result.output_path == expected_path)
        return true;
    std::cerr << page << " -> " << reference.target << ": expected " << expected_href << " ("
              << expected_path.value_or("<none>") << "), found " << result.href << " ("
              << result.output_path.value_or("<none>") << ")\n";
    return false;
}

bool check_rendered_links()
{
    constexpr std::string_view page = "notes/start.md";
    const ArticleRoutes routes{
        {std::string(page), "journal/deep/index.html"},
        {"guides/A&B.md", "manual/\u5165\u95e8 guide.html"},
    };
    constexpr std::string_view header = "+++\ntitle = '[ignored](unused.md)'\n+++\n";
    const std::string source = std::string(header) +
        "# [Guide][dest]\n\n[**Read**][dest] [draft](draft.MD#later) [here](#part) "
        "[outside](https://example.org/page.md) [![cover](cover.png)][dest]\n\n"
        "`[literal](old.md)` and <a href=\"raw.md\">raw</a>.[^n]\n\n"
        "[dest]: ../guides/A&amp;B.md?x=1&amp;y=2#%E8%8A%82 \"About &amp; more\"\n"
        "[^n]: [guide][dest]\n";
    const auto content = read_markdown_content(page, source, header.size(), &routes);
    if (!content)
        return false;

    constexpr std::string_view link = "<a href=\"../../manual/%E5%85%A5%E9%97%A8%20guide.html?x=1&amp;y=2#%E8%8A%82\""
                                      " title=\"About &amp; more\">";
    HtmlWriter title, body;
    title.append_raw(content->title_html);
    body.append_raw(content->body_html);
    const auto expected = std::format("<p>{}<strong>Read</strong></a> <a href=\"../../notes/draft.html#later\">draft</a> "
                                      "<a href=\"#part\">here</a> <a href=\"https://example.org/page.md\">outside</a> "
                                      "{}<img src=\"../../notes/cover.png\" alt=\"cover\" /></a></p>\n", link, link);
    if (title.view() != std::format("<h1 id=\"guide\">{}Guide</a></h1>", link) ||
        !body.view().starts_with(expected) || !body.view().contains(std::format("{}guide</a>", link)) ||
        !body.view().contains("<code>[literal](old.md)</code> and <a href=\"raw.md\">raw</a>"))
    {
        std::cerr << "Unexpected routed title or body:\n" << title.view() << '\n' << body.view();
        return false;
    }

    const auto references = read_markdown_references(source, header.size());
    if (references.empty() || resolve_article_link(routes, page, references.front()).href !=
                              "../../manual/%E5%85%A5%E9%97%A8%20guide.html?x=1&y=2#%E8%8A%82")
    {
        std::cerr << "The reference checker and the rendered title must resolve the same destination\n";
        return false;
    }
    return true;
}

bool check_rendered_images()
{
    constexpr std::string_view page = "posts/drafts/start.md";
    const ArticleRoutes routes{{std::string(page), "journal/entry.html"}};
    constexpr std::string_view source =
        "![A *plot* &amp; ![detail](inside.png)][chart]\n\n"
        "![remote](https://example.org/img.png) ![root](/shared.png) ![empty]()\n\n"
        "[chart]: ../media/\u56fe%201&amp;2.png?size=2&amp;theme=light#plot \"A &amp; B\"\n";
    const auto content = read_markdown_content(page, source, 0, &routes);
    if (!content)
        return false;
    HtmlWriter body;
    body.append_raw(content->body_html);
    constexpr std::string_view expected =
        "<p><img src=\"../posts/media/%E5%9B%BE%201%262.png?size=2&amp;theme=light#plot\" "
        "alt=\"A plot &amp; detail\" title=\"A &amp; B\" /></p>\n"
        "<p><img src=\"https://example.org/img.png\" alt=\"remote\" /> "
        "<img src=\"/shared.png\" alt=\"root\" /> <img src=\"\" alt=\"empty\" /></p>\n";
    if (body.view() == expected)
        return true;
    std::cerr << "Unexpected image markup:\n" << body.view();
    return false;
}

bool check_static_links(const ArticleRoutes& routes, std::string_view page)
{
    const auto refs = read_markdown_references(
        "![figure](../media/chart%201.png?v=2#plot)\n"
        "[download](downloads/sample%20data.zip?download=1#file)\n"
        "[page](page.html) [image](image.png) [license](LICENSE)\n"
        "[folder](../media/) [root](../../) [current](.)\n");
    if (refs.size() != 8)
    {
        std::cerr << "Expected eight static references, found " << refs.size() << '\n';
        return false;
    }
    return check(routes, page, refs[0], "../../writing/media/chart%201.png?v=2#plot", "writing/media/chart 1.png") &&
           check(routes, page, refs[1], "../../writing/drafts/downloads/sample%20data.zip?download=1#file",
                 "writing/drafts/downloads/sample data.zip") &&
           check(routes, page, refs[2], "../../writing/drafts/page.html", "writing/drafts/page.html") &&
           check(routes, page, refs[3], "../../writing/drafts/image.png", "writing/drafts/image.png") &&
           check(routes, page, refs[4], "../../writing/drafts/LICENSE", "writing/drafts/LICENSE") &&
           check(routes, page, refs[5], "../../writing/media/", "writing/media/") &&
           check(routes, page, refs[6], "../../", "") &&
           check(routes, page, refs[7], "../../writing/drafts/", "writing/drafts/");
}
}

int main()
{
    using namespace formlight::folio;
    const ArticleRoutes routes{
        {"writing/drafts/start.md", "series/part-1/start.html"},
        {"writing/\u5165\u95e8.md", "guides/\u5165\u95e8 guide.html"},
        {"notes/next.MD", "series/part-1/next.html"},
        {"index.md", "index.html"},
    };
    constexpr std::string_view page = "writing/drafts/start.md";
    if (!check_rendered_links() || !check_rendered_images() || !check_static_links(routes, page))
        return 1;
    const auto refs = read_markdown_references(
        "[guide](../%E5%85%A5%E9%97%A8.md?lang=zh#install)\n"
        "[next](../../notes/./next.MD#%E8%8A%82)\n"
        "[missing](../missing.md#top)\n"
        "![image](../%E5%85%A5%E9%97%A8.md)\n");
    if (refs.size() != 4)
    {
        std::cerr << "Expected four parsed Markdown references, found " << refs.size() << '\n';
        return 1;
    }
    if (!check(routes, page, refs[0], "../../guides/%E5%85%A5%E9%97%A8%20guide.html?lang=zh#install",
               "guides/\u5165\u95e8 guide.html") ||
        !check(routes, page, refs[1], "./next.html#%E8%8A%82", "series/part-1/next.html") ||
        !check(routes, page, refs[2], "../../writing/missing.html#top", "writing/missing.html") ||
        !check(routes, page, refs[3], "../../guides/%E5%85%A5%E9%97%A8%20guide.html", "guides/\u5165\u95e8 guide.html"))
        return 1;

    for (std::string_view target : {"", "#here", "?mode=print", "/page.md", "//host/page.md", "https://host/page.md",
                                    "mailto:guide.md", "%ZZ.md", "%2Fpage.md",
                                    "..%5Cfile.md", "%00file.md", "../../../outside.md"})
    {
        MarkdownReference reference{ReferenceKind::link, std::string(target)};
        if (!check(routes, page, reference, target, std::nullopt))
            return 1;
    }

    // An exact source match matters even on a case-insensitive host filesystem.
    MarkdownReference wrong_case{ReferenceKind::link, "../../notes/Next.MD"};
    if (!check(routes, page, wrong_case, "../../notes/Next.html", "notes/Next.html"))
        return 1;
    MarkdownReference self{ReferenceKind::link, "./index.md#top"};
    return check(routes, "index.md", self, "./index.html#top", "index.html") ? 0 : 1;
}
