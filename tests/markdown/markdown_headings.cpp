import std;
import formlight.folio.markdown_content;

namespace
{
using namespace formlight::folio;

bool matches(std::string_view source, std::size_t offset, std::initializer_list<MarkdownHeading> expected)
{
    const auto result = read_markdown_content("guide.md", source, offset);
    const auto& headings = result.headings;
    if (headings.size() != expected.size())
    {
        std::cerr << "Expected " << expected.size() << " headings, got " << headings.size() << '\n';
        return false;
    }
    for (const auto& [actual, wanted] : std::views::zip(headings, expected))
    {
        if (actual.level != wanted.level || actual.text != wanted.text || actual.id != wanted.id)
        {
            std::cerr << "Expected H" << wanted.level << " [" << wanted.text << "], got H"
                      << actual.level << " [" << actual.text << "], expected ID [" << wanted.id
                      << "], got [" << actual.id << "]\n";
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
    if (!matches(document, header.size(), {{1, "First heading", "first-heading"}, {2, "Install Git and C++", "install-git-and-c"},
                 {3, "A tag and diagram", "a-tag-and-diagram"}, {4, "Literal * and x+y", "literal-and-x-y"},
                 {5, "Quoted", "quoted"}, {6, "", "section"}}))
        return 1;

    constexpr auto setext = "\xef\xbb\xbfTwo\nlines\n===\n\nHard  \nbreak\n---\n\n"
                            "~~~md\n# fenced\n~~~\n\n    ## indented code\n\n<div>\n# HTML block\n</div>\n\n"
                            "\\# escaped\n\n---\n"sv;
    if (!matches(setext, 0, {{1, "Two lines", "two-lines"}, {2, "Hard break", "hard-break"}}))
        return 1;

    constexpr auto entities = "## &amp; &copy; &NotEqualTilde; &#65; &#x1F4D6; &unknown; `&amp;`\n"
                              "## &#0; &#xD800; &#x110000; \0\n"sv;
    if (!matches(entities, 0, {{2, "& \u00a9 \u2242\u0338 A \U0001f4d6 &unknown; &amp;", "a-unknown-amp"},
                                {2, "\ufffd \ufffd \ufffd \ufffd", "section"}}))
        return 1;
    constexpr auto repeated = "## \u5b89\u88c5 *Git*\n## \u5b89\u88c5 *Git*\n"sv;
    if (!matches(repeated, 0, {{2, "\u5b89\u88c5 Git", "\u5b89\u88c5-git"}, {2, "\u5b89\u88c5 Git", "\u5b89\u88c5-git-2"}}))
        return 1;
    constexpr auto collisions = "## !!!\n## Section\n## Section 2\n## ???\n## Section-3\n"sv;
    if (!matches(collisions, 0, {{2, "!!!", "section"}, {2, "Section", "section-2"}, {2, "Section 2", "section-2-2"},
                                 {2, "???", "section-3"}, {2, "Section-3", "section-3-2"}}))
        return 1;
    constexpr auto mixed = "## ...A\u00e9\U0001f4d6:\u3042\u30ab\ud55c\U00020000_42!!\n"sv;
    if (!matches(mixed, 0, {{2, "...A\u00e9\U0001f4d6:\u3042\u30ab\ud55c\U00020000_42!!",
                                "a-\u3042\u30ab\ud55c\U00020000-42"}}))
        return 1;

    if (!matches("## Guide {#custom}\n## {#id} and {#bad/id}", 0,
                 {{2, "Guide {#custom}", "guide-custom"}, {2, "{#id} and {#bad/id}", "id-and-bad-id"}}))
        return 1;
    return matches({}, 0, {}) && matches(document, document.size(), {}) ? 0 : 1;
}
