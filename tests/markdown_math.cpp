import std;
import formlight.folio.markdown_content;
import formlight.folio.markdown_references;

namespace
{
using namespace formlight::folio;

bool matches(std::string_view markdown, std::string_view expected)
{
    const auto content = read_markdown_content("math.md", markdown);
    if (!content)
    {
        std::cerr << content.error().message << '\n';
        return false;
    }
    HtmlWriter html;
    html.append_raw(content->body_html);
    if (html.view() == expected)
        return true;
    std::cerr << "Expected:\n" << expected << "Got:\n" << html.view();
    return false;
}
}

int main()
{
    if (!matches("A $\\frac{x}{y} < z$ and $$  b & c  $$.\n\nCost $5 and $10; \\$x\\$, `$x$`.",
                 "<p>A <span class=\"math\">\\(\\frac{x}{y} &lt; z\\)</span> and "
                 "<span class=\"math\">\\(b &amp; c\\)</span>.</p>\n<p>Cost $5 and $10; $x$, <code>$x$</code>.</p>\n"))
        return 1;
    if (!matches("| A | B |\n| --- | --- |\n| 1 | $x \\| y$ |\n| 2 | $x | y$ |",
                 "<table>\n<thead>\n<tr>\n<th>A</th>\n<th>B</th>\n</tr>\n</thead>\n<tbody>\n"
                 "<tr>\n<td>1</td>\n<td><span class=\"math\">\\(x \\| y\\)</span></td>\n</tr>\n"
                 "<tr>\n<td>2</td>\n<td><span class=\"math\">\\(x | y\\)</span></td>\n</tr>\n</tbody>\n</table>\n"))
        return 1;
    if (!matches("Before.\r\n$$\r\n\\begin{aligned}\r\n  a &= b \\\\\r\n\r\n  c &< d\r\n\\end{aligned}\r\n$$\r\nAfter.",
                 "<p>Before.</p>\n<div class=\"math\">\n\\[\n\\begin{aligned}\n  a &amp;= b \\\\\n\n  c &amp;&lt; d\n"
                 "\\end{aligned}\n\\]</div>\n<p>After.</p>\n"))
        return 1;
    if (!matches("> $$\n>  x\n>\n> z\n> $$\n\n- $$\n  a\n  $$",
                 "<blockquote>\n<div class=\"math\">\n\\[\n x\n\nz\n\\]</div>\n</blockquote>\n"
                 "<ul>\n<li>\n<div class=\"math\">\n\\[\na\n\\]</div>\n</li>\n</ul>\n"))
        return 1;
    if (!matches("$$\n$$\n\n  $$\n    a\n  b", "<div class=\"math\">\n\\[\n\\]</div>\n"
                 "<div class=\"math\">\n\\[\n    a\n  b\n\\]</div>\n") ||
        !matches("~~~tex\n$$\nx\n$$\n~~~", "<div class=\"code-block\" data-language=\"tex\">\n"
                 "<div class=\"code-toolbar\"><span class=\"code-language\">tex</span></div>\n"
                 "<pre><code class=\"language-tex\">$$\nx\n$$\n</code></pre>\n</div>\n"))
        return 1;

    if (!matches("$$\n\ta\tb  \n\n$$", "<div class=\"math\">\n\\[\n\ta\tb  \n\n\\]</div>\n") ||
        !matches("![alt $a < b$](p.svg)", "<p><img src=\"p.svg\" alt=\"alt a &lt; b\" /></p>\n") ||
        !matches("<div>\n$$\nx\n$$\n</div>", "<div>\n$$\nx\n$$\n</div>\n") ||
        !matches("$a\nb$ and $ x$; $x $.", "<p>$a\nb$ and $ x$; $x $.</p>\n"))
        return 1;

    constexpr std::string_view source = "$[inline](x.md)$\r\n$$\r\n# not a heading\r\n[block](y.md)\r\n$$\r\n[real](z.md)";
    const auto refs = formlight::folio::read_markdown_references(source);
    if (refs.size() != 1 || refs[0].line != 6 || refs[0].column != 1 || refs[0].target != "z.md")
    {
        std::cerr << "Expected only the link after the display formula at line 6, column 1\n";
        return 1;
    }
    return 0;
}
