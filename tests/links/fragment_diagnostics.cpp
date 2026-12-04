#include "diagnostic_cases.hpp"
import formlight.folio.markdown_content;

namespace diagnostic_test
{
using namespace formlight::folio;

bool check_heading_anchors()
{
    constexpr std::string_view page = "notes/start.md";
    const ArticleRoutes routes{{std::string(page), "journal/start.html"}, {"notes/guide.md", "manual/index.html"}};
    auto files = published_files({"opaque.html", "icon.svg"});
    const std::string source =
        "# Start\n\n## Install\n\n"
        "[self](#install) [title](?q=1#start) [wrong case](#Install)\n"
        "[custom](guide.md?q=1#%E5%AE%89%E8%A3%85-2) [missing](guide.md#install)\n"
        "[dir](/blog/manual/#安装) [dir missing](/blog/manual#absent)\n"
        "[one][bad] [two][bad]\n\n[bad]: #absent\n\n"
        "[empty](../empty.html#id) [opaque](../opaque.html#id) [svg](../icon.svg#layer)\n"
        "![image](guide.md#absent) [file](absent.md#id) [case](/blog/MANUAL/#absent)\n"
        "[top](#%54oP) [empty](#) [text](#:~:text=a) [both](#install:~:text=a)\n"
        "[text missing](#absent:~:text=a) [literal](#x%3A~%3Ay) [once](#%2520) [plus](#a+b)\n\n"
        "<div id='x:~:y'></div><div id='%20'></div><div id='a+b'></div>\n";
    const auto register_article = [&](std::string path, const MarkdownContent& content) {
        HtmlWriter html;
        html.append_raw(content.title_html);
        html.append_raw(content.body_html);
        files.add_page(std::move(path), html.view());
    };
    register_article("journal/start.html", read_markdown_content(page, source, 0, &routes));
    register_article("manual/index.html", read_markdown_content("notes/guide.md", "## 安装\n\n## 安装\n"));
    files.add_page("empty.html", "");

    const auto refs = read_markdown_references(source);
    const auto issues = files.check_links(routes, page, refs, "/blog/");
    if (issues.size() != 9)
    {
        std::cerr << "Expected seven missing anchors and two file issues, got " << issues.size() << '\n';
        for (const auto& issue : issues)
            std::cerr << issue.format() << '\n';
        return false;
    }
    struct ExpectedAnchor
    {
        std::size_t index;
        std::string_view output;
        std::string_view id;
    };
    static constexpr ExpectedAnchor expected[]{
        {0, "journal/start.html", "Install"}, {1, "manual/index.html", "install"},
        {2, "manual/index.html", "absent"}, {3, "journal/start.html", "absent"},
        {4, "journal/start.html", "absent"}, {5, "empty.html", "id"}, {8, "journal/start.html", "absent"}};
    for (const auto& item : expected)
    {
        const auto& issue = issues[item.index];
        const auto* anchor = std::get_if<MissingAnchor>(&issue.target);
        if (!anchor || anchor->output_path != item.output || anchor->id != item.id)
        {
            std::cerr << issue.format() << '\n';
            return false;
        }
    }
    return issues[3].reference.column == 1 &&
           issues[4].format() == "notes/start.md(8,12): warning: link target '#absent' "
                                 "has no matching anchor in 'journal/start.html'" &&
           std::holds_alternative<UnpublishedTarget>(issues[6].target) &&
           std::holds_alternative<UnpublishedTarget>(issues[7].target);
}
} // namespace diagnostic_test
