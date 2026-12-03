import std;
import formlight.folio.markdown_content;
import formlight.folio.post;

namespace
{
using namespace formlight::folio;

bool matches_body(std::string_view source, std::size_t offset, std::string_view expected,
                  std::string_view title = "<h1>Article</h1>")
{
    auto content = read_markdown_content("article.md", source, offset);
    if (!content)
    {
        std::cerr << content.error().message << '\n';
        return false;
    }
    Post post{"Article", std::move(content->body_html)};
    post.title_html = std::move(content->title_html);
    HtmlWriter page;
    render_post(page, post);

    constexpr std::string_view opening = "<div id=\"article-body\" class=\"article-body\">";
    const auto start = page.view().find(opening);
    if (start != page.view().npos)
    {
        const auto before_body = page.view().substr(0, start);
        if (!before_body.contains(std::format("<article class=\"post\">\n    {}\n", title)) ||
            before_body.find("<h1") != before_body.rfind("<h1") ||
            !before_body.contains("<title>Article</title>"))
        {
            std::cerr << "Unexpected title area: " << before_body;
            return false;
        }
        const auto body = page.view().substr(start + opening.size());
        for (const auto& entry : make_table_of_contents(content->headings))
        {
            if (!body.contains(std::format("class=\"heading-anchor\" href=\"{}\"", entry.href)))
            {
                std::cerr << "No section self-link for " << entry.href << '\n';
                return false;
            }
        }
        if (body.starts_with(expected) && body.substr(expected.size()).starts_with("</div>"))
            return true;
    }
    std::cerr << "Expected article body [" << expected << "], got page:\n" << page.view();
    return false;
}

std::string section(unsigned level, std::string_view id, std::string_view inner, std::string_view href)
{
    return std::format("<h{0} id=\"{1}\">{2} <a class=\"heading-anchor\" href=\"{3}\" "
                       "aria-label=\"\u94fe\u63a5\u5230\u672c\u8282\">#</a></h{0}>\n", level, id, inner, href);
}

std::string code_block(std::string_view escaped_language, std::string_view escaped_code)
{
    const auto label = escaped_language.empty() ? std::string_view("\u7eaf\u6587\u672c") : escaped_language;
    const auto css_class = escaped_language.empty() ? "" : std::format(" class=\"language-{}\"", escaped_language);
    return std::format("<div class=\"code-block\" data-language=\"{}\">\n"
                       "<div class=\"code-toolbar\"><span class=\"code-language\">{}</span></div>\n"
                       "<pre><code{}>{}</code></pre>\n</div>\n", escaped_language, label, css_class, escaped_code);
}

bool check_code_blocks()
{
    constexpr std::string_view source =
        "```c++ title=demo\nif (a < b && c > d) print(\"ok\");\n```\n\n"
        "~~~\nplain &amp; <b>\n~~~\n\n    indented <tag>\n    second\n\n"
        "~~~A&B\"Q\ntext\n~~~\n\n~~~A&amp;B\nentity\n~~~\n\n~~~c\\+\\+\nbackslash\n~~~\n\n"
        "~~~mermaid\ngraph TD\nA --> B\n~~~\n\n~~~c# {#foo}\n~~~\n\n"
        "> ```js\n> quoted\n> ```\n\nInline `code`.";
    const auto expected = code_block("c++", "if (a &lt; b &amp;&amp; c &gt; d) print(&quot;ok&quot;);\n") +
        code_block("", "plain &amp;amp; &lt;b&gt;\n") + code_block("", "indented &lt;tag&gt;\nsecond\n") +
        code_block("A&amp;B&quot;Q", "text\n") + code_block("A&amp;B", "entity\n") +
        code_block("c++", "backslash\n") + code_block("mermaid", "graph TD\nA --&gt; B\n") +
        code_block("c#", "") + "<blockquote>\n" + code_block("js", "quoted\n") + "</blockquote>\n<p>Inline <code>code</code>.</p>\n";
    if (!matches_body(source, 0, expected))
        return false;
    if (!matches_body("- ~~~language-js\n  alert();\n  ~~~", 0,
                      "<ul>\n<li>\n" + code_block("language-js", "alert();\n") + "</li>\n</ul>\n"))
        return false;
    return matches_body("# Title\n\n## Part\n~~~cpp\nx\n~~~", 0,
                        section(2, "part", "Part", "#part") + code_block("cpp", "x\n"), "<h1 id=\"title\">Title</h1>");
}
} // namespace

int main()
{
    if (!check_code_blocks())
        return 1;
    constexpr std::string_view markdown =
        "\u4e2d\u6587 A & B, 1 < 2 > 0. \"quote\" 'tick'.\n\n"
        "Outer *em **strong** tail* and `a < b && c > d`.\n\n"
        "Visible &amp; &#x41; &copy; &unknown; and literal `&amp;` or \\*stars\\*.\n\n"
        "line one\nsoft line  \nhard line";
    constexpr std::string_view expected =
        "<p>\u4e2d\u6587 A &amp; B, 1 &lt; 2 &gt; 0. &quot;quote&quot; &#x27;tick&#x27;.</p>\n"
        "<p>Outer <em>em <strong>strong</strong> tail</em> and <code>a &lt; b &amp;&amp; c &gt; d</code>.</p>\n"
        "<p>Visible &amp; A \u00a9 &amp;unknown; and literal <code>&amp;amp;</code> or *stars*.</p>\n"
        "<p>line one\nsoft line<br />\nhard line</p>\n";
    constexpr std::string_view header = "\xef\xbb\xbf+++\r\ntitle = 'metadata'\r\n+++\r\n";
    if (!matches_body(std::string(header) + std::string(markdown), header.size(), expected))
        return 1;
    if (!matches_body("\xef\xbb\xbf*one*\r\n\r\n<strong>two</strong>", 0, "<p><em>one</em></p>\n<p><strong>two</strong></p>\n"))
        return 1;
    constexpr std::string_view headings =
        "# A *Guide* &amp; `CLI` {#Book}\n\n## \u5b89\u88c5 *Git*\n###### \u5b89\u88c5 **Git**\n"
        "# Appendix {#\u5b89\u88c5-git}\n#### API &amp; CLI {#API_v1.0:\u8282}\n##### {#empty}\n";
    const auto sections =
        section(2, "\u5b89\u88c5-git-2", "\u5b89\u88c5 <em>Git</em>", "#%E5%AE%89%E8%A3%85-git-2") +
        section(6, "\u5b89\u88c5-git-3", "\u5b89\u88c5 <strong>Git</strong>", "#%E5%AE%89%E8%A3%85-git-3") +
        "<h1 id=\"\u5b89\u88c5-git\">Appendix</h1>\n" +
        section(4, "API_v1.0:\u8282", "API &amp; CLI", "#API_v1.0%3A%E8%8A%82") + section(5, "empty", "", "#empty");
    if (!matches_body(std::string(header) + std::string(headings), header.size(), sections,
                      "<h1 id=\"Book\">A <em>Guide</em> &amp; <code>CLI</code></h1>"))
        return 1;
    if (!matches_body("\nA *Guide*\n===\n\n> Next\n> {#_id_}\n> ---", 0,
                      "<blockquote>\n" + section(2, "_id_", "Next", "#_id_") + "</blockquote>\n",
                      "<h1 id=\"a-guide\">A <em>Guide</em></h1>"))
        return 1;
    if (!matches_body("> # Quoted\n\n# Later", 0,
                      "<blockquote>\n<h1 id=\"quoted\">Quoted</h1>\n</blockquote>\n<h1 id=\"later\">Later</h1>\n") ||
        !matches_body("[x]: /demo\n\n# Guide", 0, "<h1 id=\"guide\">Guide</h1>\n") ||
        !matches_body("<h1>Literal</h1>\n\n# Later", 0, "<h1>Literal</h1>\n<h1 id=\"later\">Later</h1>\n"))
        return 1;
    if (!matches_body("Intro\n\n### `{#code}` \\{#literal\\} {#real}", 0,
                      "<p>Intro</p>\n" + section(3, "real", "<code>{#code}</code> {#literal}", "#real")))
        return 1;
    if (!matches_body("#", 0, "", "<h1 id=\"section\"></h1>") ||
        !matches_body("[ref]: /demo\n\nGuide\n===\n", 0, "<h1 id=\"guide\">Guide</h1>\n") ||
        !matches_body("## [Guide](#end) <i>Part</i> {#end}", 0,
                      section(2, "end", "<a href=\"#end\">Guide</a> <i>Part</i>", "#end")))
        return 1;
    return matches_body({}, 0, "") && matches_body(header, header.size(), "") ? 0 : 1;
}
