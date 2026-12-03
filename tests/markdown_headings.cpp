import std;
import formlight.folio.markdown_headings;

namespace
{
using namespace formlight::folio;

bool matches(std::string_view source, std::size_t offset, std::initializer_list<MarkdownHeading> expected)
{
    const auto headings = read_markdown_headings(source, offset);
    if (headings.size() != expected.size())
    {
        std::cerr << "Expected " << expected.size() << " headings, got " << headings.size() << '\n';
        return false;
    }
    for (auto [actual, wanted] : std::views::zip(headings, expected))
    {
        if (actual.level != wanted.level || actual.text != wanted.text)
        {
            std::cerr << "Expected H" << wanted.level << " [" << wanted.text << "], got H"
                      << actual.level << " [" << actual.text << "]\n";
            return false;
        }
    }
    return true;
}
} // namespace

int main()
{
    using namespace std::string_view_literals;
    constexpr auto header = "\xef\xbb\xbf+++\r\n# metadata\r\n+++\r\n"sv;
    const std::string document = std::string(header) +
        "# First *heading*\r\n\r\n## Install **[Git](guide.md \"title\")** and `C++` ###\r\n"
        "### A <em>tag</em> and ![diagram](pic.svg)\r\n"
        "#### Literal \\* and $x+y$\r\n> ##### Quoted\r\n\r\n######\r\n";
    if (!matches(document, header.size(), {{1, "First heading"}, {2, "Install Git and C++"},
                 {3, "A tag and diagram"}, {4, "Literal * and x+y"}, {5, "Quoted"}, {6, ""}}))
        return 1;

    constexpr auto setext = "\xef\xbb\xbfTwo\nlines\n===\n\nHard  \nbreak\n---\n\n"
                            "~~~md\n# fenced\n~~~\n\n    ## indented code\n\n<div>\n# HTML block\n</div>\n\n"
                            "\\# escaped\n\n---\n"sv;
    if (!matches(setext, 0, {{1, "Two lines"}, {2, "Hard break"}}))
        return 1;

    constexpr auto entities = "## &amp; &copy; &NotEqualTilde; &#65; &#x1F4D6; &unknown; `&amp;`\n"
                              "## &#0; &#xD800; &#x110000; \0\n"sv;
    if (!matches(entities, 0, {{2, "& \u00a9 \u2242\u0338 A \U0001f4d6 &unknown; &amp;"},
                                {2, "\ufffd \ufffd \ufffd \ufffd"}}))
        return 1;
    return matches({}, 0, {}) && matches(document, document.size(), {}) ? 0 : 1;
}
