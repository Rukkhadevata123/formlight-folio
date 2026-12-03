import std;
import formlight.folio.markdown_content;

namespace
{
using namespace formlight::folio;

bool matches(std::string_view source, std::size_t offset, std::initializer_list<MarkdownHeading> expected)
{
    const auto result = read_markdown_content("guide.md", source, offset);
    if (!result)
    {
        std::cerr << result.error().message << '\n';
        return false;
    }
    const auto& headings = result->headings;
    if (headings.size() != expected.size())
    {
        std::cerr << "Expected " << expected.size() << " headings, got " << headings.size() << '\n';
        return false;
    }
    for (auto [actual, wanted] : std::views::zip(headings, expected))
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

bool check_error(std::string_view source, std::size_t offset, std::size_t line, std::size_t column,
                 std::string_view message)
{
    const auto result = read_markdown_content("notes/guide.md", source, offset);
    if (result)
    {
        std::cerr << "Missing diagnostic: " << message << '\n';
        return false;
    }
    const auto& error = result.error();
    if (error.source_path == "notes/guide.md" && error.line == line && error.column == column && error.message == message)
        return true;
    std::cerr << error.source_path << '(' << error.line << ',' << error.column << "): " << error.message << '\n';
    return false;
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
    constexpr auto explicit_ids = "## Install *Git*\u3000{#\u5b89\u88c5} ###\r\n"
                                  "> First\n> line {#Api-2_v1.0:GET}\n> ---\n\n"
                                  "## {#\u3042\u30ab\ud55c\U00020000}\u00a0\n"
                                  "## Literal \\{#escape\\}\n## Text {#close\\}\n"
                                  "## Code `{#code}`\n## Math $a {#math}$\n"
                                  "## [Label {#link}](x) and ![Alt {#image}](x)\n"
                                  "## &#123;#entity} and attached{#text}\n## {#middle} stays\n"
                                  "## [_Name_](url) {#_id_}\n## Upper {#API}\n## Lower {#api}\n"sv;
    if (!matches(explicit_ids, 0, {{2, "Install Git", "\u5b89\u88c5"}, {2, "First line", "Api-2_v1.0:GET"},
                                  {2, "", "\u3042\u30ab\ud55c\U00020000"}, {2, "Literal {#escape}", "literal-escape"},
                                  {2, "Text {#close}", "text-close"}, {2, "Code {#code}", "code-code"},
                                  {2, "Math a {#math}", "math-a-math"}, {2, "Label {#link} and Alt {#image}", "label-link-and-alt-image"},
                                  {2, "{#entity} and attached{#text}", "entity-and-attached-text"},
                                  {2, "{#middle} stays", "middle-stays"}, {2, "Name", "_id_"}, {2, "Upper", "API"}, {2, "Lower", "api"}}))
        return 1;

    constexpr auto repeated = "## \u5b89\u88c5 *Git*\n## \u5b89\u88c5 *Git*\n"sv;
    if (!matches(repeated, 0, {{2, "\u5b89\u88c5 Git", "\u5b89\u88c5-git"}, {2, "\u5b89\u88c5 Git", "\u5b89\u88c5-git-2"}}))
        return 1;
    const auto reserved = std::string(repeated) + "# Guide {#\u5b89\u88c5-git}\n";
    if (!matches(reserved, 0, {{2, "\u5b89\u88c5 Git", "\u5b89\u88c5-git-2"}, {2, "\u5b89\u88c5 Git", "\u5b89\u88c5-git-3"},
                               {1, "Guide", "\u5b89\u88c5-git"}}))
        return 1;
    constexpr auto collisions = "## !!!\n## Section\n## Section 2\n## ???\n## Taken {#section-3}\n"sv;
    if (!matches(collisions, 0, {{2, "!!!", "section"}, {2, "Section", "section-2"}, {2, "Section 2", "section-2-2"},
                                 {2, "???", "section-4"}, {2, "Taken", "section-3"}}))
        return 1;
    constexpr auto mixed = "## ...A\u00e9\U0001f4d6:\u3042\u30ab\ud55c\U00020000_42!!\n"sv;
    if (!matches(mixed, 0, {{2, "...A\u00e9\U0001f4d6:\u3042\u30ab\ud55c\U00020000_42!!",
                                "a-\u3042\u30ab\ud55c\U00020000-42"}}))
        return 1;

    const std::string duplicate = std::string(header) + "# \U0001f4d6 {#id}\r\n\r\n> Title\r\n> \u4e2d {#id}\r\n> ---\r\n";
    if (!matches("> Title\n> {#quoted}\n> ---\n\n## `a ` {#space}\n## &nbsp; {#entity}\n", 0,
                 {{2, "Title", "quoted"}, {2, "a ", "space"}, {2, "\u00a0", "entity"}}))
        return 1;
    if (!check_error(duplicate, header.size(), 7, 5, "Duplicate heading ID 'id' (first defined at line 4, column 6)"))
        return 1;
    for (auto id : {""sv, "bad/id"sv, "a b"sv, "\u00e9"sv, "\U0001f4d6"sv, "\xf0\x83\x81\x81"sv})
    {
        const auto invalid = std::format("\xef\xbb\xbf## \U0001f4d6 {{#{}}} ###\n", id);
        if (!check_error(invalid, 0, 1, 7, std::format("Invalid heading ID '{}'", id)))
            return 1;
    }
    return matches({}, 0, {}) && matches(document, document.size(), {}) ? 0 : 1;
}
