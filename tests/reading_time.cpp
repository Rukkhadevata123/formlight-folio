import std;
import formlight.folio.markdown_content;

namespace
{
std::string repeat(std::string_view text, std::size_t count)
{
    std::string result;
    for (std::size_t i = 0; i < count; ++i)
        result.append(text);
    return result;
}

bool check(std::string_view name, std::string_view source, std::uint64_t expected, std::size_t body_offset = 0)
{
    const auto content = formlight::folio::read_markdown_content("article.md", source, body_offset);
    if (!content)
    {
        std::cerr << name << ": " << content.error().message << '\n';
        return false;
    }
    if (content->reading_minutes == expected)
        return true;
    std::cerr << name << ": expected " << expected << " minutes, got " << content->reading_minutes << '\n';
    return false;
}
} // namespace

int main()
{
    const auto page = repeat("\u5b57", 300);
    const auto words = repeat("word ", 200);
    if (!check("empty", "", 1) || !check("300 characters", page, 1) || !check("301 characters", page + "\u5b57", 2))
        return 1;
    if (!check("200 words", words, 1) || !check("201 words", words + "x", 2))
        return 1;
    const auto mixed = repeat("\u3042\u30ab\ud55c\U00020000\u4e00", 30) + repeat(" a1", 100);
    if (!check("one mixed minute", mixed, 1) || !check("one more character", mixed + "&#x20000;", 2))
        return 1;
    if (!check("word across inline elements", repeat("a ", 199) + "pre**123**&#120;end", 1) ||
        !check("block separates words", repeat("a ", 199) + "pre\n\nend", 2))
        return 1;

    const auto excluded = "\n\n![**" + page + "**](pic.png) <https://example.org/" + repeat("x/", 400) + ">\n\n" +
        "$" + page + "$\n\n$$\n" + page + "\n$$\n\n~~~MeRmAiD\ngraph TD\n" + page + "\n~~~\n\n<div>\n" + page + "\n</div>";
    if (!check("images, autolinks, math, Mermaid and HTML", page + excluded, 1) ||
        !check("resume after exclusions", page + excluded + "\n\na", 2))
        return 1;
    if (!check("link label", page + "\n\n[label](https://example.org/)", 2) ||
        !check("fenced code", page + "\n\n~~~cpp\nx\n~~~", 2) ||
        !check("inline code", page + " `x`", 2))
        return 1;

    const auto header = "+++\ntitle = '" + page + "'\n+++\n";
    const auto heading = "# " + page + " {#" + page + "}\n";
    return check("frontmatter and explicit ID", header + heading, 1, header.size()) &&
           check("heading text counted once", heading + "\nx", 2) ? 0 : 1;
}
