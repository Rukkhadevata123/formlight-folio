#include "markdown_checks.hpp"
import formlight.folio.markdown_references;

namespace
{
using markdown_test::matches_body;
using formlight::folio::read_markdown_references;

bool check_positions()
{
    constexpr std::string_view header = "\xef\xbb\xbf+++\r\ntitle = 'page'\r\n+++\r\n";
    const auto source = std::string(header) +
        "::: warning [not a link](title.md)\r\n\U0001f4d6 [guide](guide.md)\r\n:::\r\n[after](end.md)";
    const auto refs = read_markdown_references(source, header.size());
    if (refs.size() == 2 && refs[0].target == "guide.md" && refs[0].line == 5 && refs[0].column == 4 &&
        refs[0].byte_offset == source.find("[guide]") && refs[1].target == "end.md" && refs[1].line == 7 &&
        refs[1].column == 1 && refs[1].byte_offset == source.find("[after]"))
        return true;
    std::cerr << "Expected only the body links at 5:4 and 7:1\n";
    return false;
}

bool check_details()
{
    if (!matches_body("::: details\n:::\n\n::::details A &amp; B <C> *literal* `code`\n"
                 ":::warning\nInner **body**.\n:::\nAfter.\n::::",
                 "<details class=\"custom-container details\">\n<summary>\u8be6\u60c5</summary>\n</details>\n"
                 "<details class=\"custom-container details\">\n<summary>A &amp; B &lt;C&gt; *literal* <code>code</code></summary>\n"
                 "<aside class=\"custom-container warning\">\n<p class=\"custom-container-title\">\u6ce8\u610f</p>\n"
                 "<p>Inner <strong>body</strong>.</p>\n</aside>\n<p>After.</p>\n</details>\n", "Inner body. After."))
        return false;
    return matches_body("::::tip Outer\n:::details Summary\n~~~md\n:::\n~~~\n:::\nAfter\n::::",
                   "<aside class=\"custom-container tip\">\n<p class=\"custom-container-title\">Outer</p>\n"
                   "<details class=\"custom-container details\">\n<summary>Summary</summary>\n"
                   "<div class=\"code-block\" data-language=\"md\">\n<div class=\"code-toolbar\"><span class=\"code-language\">"
                   "md</span></div>\n<pre><code class=\"language-md\">:::\n</code></pre>\n</div>\n"
                   "</details>\n<p>After</p>\n</aside>\n", "::: After");
}
} // namespace

int main()
{
    static constexpr char null_in_code[] = ":::details `a\0b`\n:::";
    if (!matches_body({null_in_code, sizeof(null_in_code) - 1},
                      "<details class=\"custom-container details\">\n<summary><code>a\ufffdb</code></summary>\n</details>\n", ""))
        return 1;
    if (!matches_body(R"(:::tip `static/custom.css` and `` a`b &amp; <x> `` \` &#96; `open
:::)",
                 "<aside class=\"custom-container tip\">\n<p class=\"custom-container-title\">"
                 "<code>static/custom.css</code> and <code>a`b &amp;amp; &lt;x&gt;</code> ` ` `open</p>\n</aside>\n", ""))
        return 1;

    if (!matches_body("Intro\n::: tip\nFirst **strong**.\n:::\n:::warning\n:::\nDone.",
                 "<p>Intro</p>\n<aside class=\"custom-container tip\">\n"
                 "<p class=\"custom-container-title\">\u63d0\u793a</p>\n<p>First <strong>strong</strong>.</p>\n</aside>\n"
                 "<aside class=\"custom-container warning\">\n<p class=\"custom-container-title\">\u6ce8\u610f</p>\n"
                 "</aside>\n<p>Done.</p>\n", "Intro First strong. Done."))
        return 1;

    if (!matches_body("::::tip A &amp; <B> \"C\" *literal*\n:::warning Inner\n- one\n- two\n:::\nAfter.",
                 "<aside class=\"custom-container tip\">\n<p class=\"custom-container-title\">"
                 "A &amp; &lt;B&gt; &quot;C&quot; *literal*</p>\n<aside class=\"custom-container warning\">\n"
                 "<p class=\"custom-container-title\">Inner</p>\n<ul>\n<li>one</li>\n<li>two</li>\n</ul>\n"
                 "</aside>\n<p>After.</p>\n</aside>\n", "one two After."))
        return 1;

    if (!matches_body("> :::tip Quote\n> A\n> :::\n\n- :::warning Item\n  B\n  :::\n- next",
                 "<blockquote>\n<aside class=\"custom-container tip\">\n<p class=\"custom-container-title\">Quote</p>\n"
                 "<p>A</p>\n</aside>\n</blockquote>\n<ul>\n<li>\n<aside class=\"custom-container warning\">\n"
                 "<p class=\"custom-container-title\">Item</p>\nB</aside>\n</li>\n<li>next</li>\n</ul>\n", "A B next"))
        return 1;

    if (!matches_body(":::tip Literal\n~~~md\n:::warning\n:::\n~~~\n\n`::: tip`\n:::",
                 "<aside class=\"custom-container tip\">\n<p class=\"custom-container-title\">Literal</p>\n"
                 "<div class=\"code-block\" data-language=\"md\">\n<div class=\"code-toolbar\"><span class=\"code-language\">md"
                 "</span></div>\n<pre><code class=\"language-md\">:::warning\n:::\n</code></pre>\n</div>\n"
                 "<p><code>::: tip</code></p>\n</aside>\n", ":::warning ::: ::: tip"))
        return 1;
    return check_details() && check_positions() ? 0 : 1;
}
