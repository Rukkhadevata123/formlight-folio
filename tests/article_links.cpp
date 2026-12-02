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
        !check(routes, page, refs[3], refs[3].target, std::nullopt))
        return 1;

    for (std::string_view target : {"", "#here", "?mode=print", "/page.md", "//host/page.md", "https://host/page.md",
                                    "mailto:guide.md", "page.html", "image.png", "%ZZ.md", "%2Fpage.md",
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
