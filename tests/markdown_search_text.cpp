import std;
import formlight.folio.markdown_content;

namespace
{
bool matches(std::string_view source, std::size_t body_offset, std::string_view expected)
{
    const auto content = formlight::folio::read_markdown_content("sample.md", source, body_offset);
    if (!content)
    {
        std::cerr << content.error().message << '\n';
        return false;
    }
    if (content->search_text == expected)
        return true;
    std::cerr << "Expected [" << expected << "], got [" << content->search_text << "]\n";
    return false;
}
} // namespace

int main()
{
    constexpr std::string_view body =
        "# Guide *One* {#guide}\n\n"
        "Search[a label](https://example.com/target \"link title\") and ![\u56fe **A**](image.png \"image title\").\n"
        "See <https://example.org/visible> and <span>inline</span> &amp; `&amp;`.  \nSoft\nbreak. A\u3000 B&nbsp; C.\n\n"
        "<div>\nraw-hidden\n</div>\n\n"
        "- item 1\n  - nested\n- item 2\n\n"
        "| Left | Right |\n| ---- | ----- |\n| A | B |\n\n"
        "Inline $x+y$.\n\n"
        "$$\nu + v\n$$\n\n"
        "~~~cpp\nint   x;\nnext();\n~~~\n\n"
        "~~~mermaid\ngraph TD\nA --> B\n~~~\n\n"
        "## Literal \\{#keep\\}\n\n";
    constexpr std::string_view expected =
        "Guide One Searcha label and \u56fe A. See https://example.org/visible and inline & &amp;. "
        "Soft break. A B C. item 1 nested item 2 Left Right A B Inline x+y. "
        "u + v int x; next(); graph TD A --> B Literal {#keep}";
    constexpr std::string_view header = "\xef\xbb\xbf+++\r\ntitle = 'metadata'\r\n+++\r\n";
    if (!matches(std::string(header) + std::string(body), header.size(), expected))
        return 1;
    if (!matches("\xef\xbb\xbf# A\r\n\r\nB\u0085\t\u202f\u205fC\u00a0\n", 0, "A B C"))
        return 1;
    if (!matches("## `{#literal}`\n\nA<em>B</em>C &#x1f4d6;", 0, "{#literal} ABC \U0001f4d6"))
        return 1;
    return matches("<div>\nignored\n</div>\n", 0, "") && matches("", 0, "") ? 0 : 1;
}
