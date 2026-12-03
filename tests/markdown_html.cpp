import std;
import formlight.folio.markdown_content;
import formlight.folio.post;

namespace
{
using namespace formlight::folio;

bool matches_body(std::string_view source, std::size_t offset, std::string_view expected)
{
    Post post{"Article", render_markdown_body(source, offset)};
    HtmlWriter page;
    render_post(page, post);

    constexpr std::string_view opening = "<div id=\"article-body\" class=\"article-body\">";
    const auto start = page.view().find(opening);
    if (start != page.view().npos)
    {
        const auto body = page.view().substr(start + opening.size());
        if (body.starts_with(expected) && body.substr(expected.size()).starts_with("</div>"))
            return true;
    }
    std::cerr << "Expected article body [" << expected << "], got page:\n" << page.view();
    return false;
}
} // namespace

int main()
{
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
    return matches_body({}, 0, "") && matches_body(header, header.size(), "") ? 0 : 1;
}
