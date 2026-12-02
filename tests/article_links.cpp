import std;
import formlight.folio.article_links;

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
    if (!check_static_links(routes, page))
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
