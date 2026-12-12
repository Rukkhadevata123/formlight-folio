import std;
import formlight.folio.markdown_content;
import formlight.folio.theme_pages;

namespace
{
using namespace formlight::folio;

bool matches_body(std::string_view source, std::size_t offset, std::string_view expected,
                  std::string_view title = "<h1>Article</h1>")
{
    auto content = read_markdown_content("article.md", source, offset);
    Post post{"Article", std::move(content.body_html)};
    post.title_html = std::move(content.title_html);
    HtmlWriter page;
    render_post(page, post);

    constexpr std::string_view opening = R"(<div id="article-body" class="article-body" data-folio="prose">)";
    const auto start = page.view().find(opening);
    if (start != page.view().npos)
    {
        const auto before_body = page.view().substr(0, start);
        const auto header_start = before_body.find("<header class=\"article-header\">");
        const auto header_end = before_body.find("</header>", header_start);
        if (header_end == before_body.npos || !before_body.substr(header_start, header_end - header_start).contains(title) ||
            before_body.find("<h1") != before_body.rfind("<h1") ||
            !before_body.contains("<title>Article</title>"))
        {
            std::cerr << "Unexpected title area: " << before_body;
            return false;
        }
        const auto body = page.view().substr(start + opening.size());
        for (const auto& entry : make_table_of_contents(content.headings))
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
        "# A *Guide* &amp; `CLI`\n\n## \u5b89\u88c5 *Git*\n###### \u5b89\u88c5 **Git**\n"
        "# Appendix\n#### API &amp; CLI\n#####\n";
    const auto sections =
        section(2, "\u5b89\u88c5-git", "\u5b89\u88c5 <em>Git</em>", "#%E5%AE%89%E8%A3%85-git") +
        section(6, "\u5b89\u88c5-git-2", "\u5b89\u88c5 <strong>Git</strong>", "#%E5%AE%89%E8%A3%85-git-2") +
        "<h1 id=\"appendix\">Appendix</h1>\n" +
        section(4, "api-cli", "API &amp; CLI", "#api-cli") + section(5, "section", "", "#section");
    if (!matches_body(std::string(header) + std::string(headings), header.size(), sections,
                      "<h1 id=\"a-guide-cli\">A <em>Guide</em> &amp; <code>CLI</code></h1>"))
        return 1;
    if (!matches_body("\nA *Guide*\n===\n\n> Next\n> line\n> ---", 0,
                      "<blockquote>\n" + section(2, "next-line", "Next\nline", "#next-line") + "</blockquote>\n",
                      "<h1 id=\"a-guide\">A <em>Guide</em></h1>"))
        return 1;
    if (!matches_body("> # Quoted\n\n# Later", 0,
                      "<blockquote>\n<h1 id=\"quoted\">Quoted</h1>\n</blockquote>\n<h1 id=\"later\">Later</h1>\n") ||
        !matches_body("[x]: /demo\n\n# Guide", 0, "<h1 id=\"guide\">Guide</h1>\n") ||
        !matches_body("<h1>Literal</h1>\n\n# Later", 0, "<h1>Literal</h1>\n<h1 id=\"later\">Later</h1>\n"))
        return 1;
    if (!matches_body("Intro\n\n### `{#code}` \\{#literal\\} {#real}", 0,
                      "<p>Intro</p>\n" + section(3, "code-literal-real", "<code>{#code}</code> {#literal} {#real}", "#code-literal-real")))
        return 1;
    if (!matches_body("#", 0, "", "<h1 id=\"section\"></h1>") ||
        !matches_body("[ref]: /demo\n\nGuide\n===\n", 0, "<h1 id=\"guide\">Guide</h1>\n") ||
        !matches_body("## [Guide](#end) <i>Part</i>", 0,
                      section(2, "guide-part", "<a href=\"#end\">Guide</a> <i>Part</i>", "#guide-part")))
        return 1;
    return matches_body({}, 0, "") && matches_body(header, header.size(), "") ? 0 : 1;
}
