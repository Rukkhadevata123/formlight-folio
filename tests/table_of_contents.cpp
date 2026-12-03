import std;
import formlight.folio.markdown_content;

namespace
{
using namespace formlight::folio;

bool matches(std::string_view markdown, std::initializer_list<TocEntry> expected)
{
    const auto content = read_markdown_content("guide.md", markdown);
    if (!content)
    {
        std::cerr << content.error().message << '\n';
        return false;
    }
    const auto entries = make_table_of_contents(content->headings);
    if (entries.size() != expected.size())
    {
        std::cerr << "Expected " << expected.size() << " TOC entries, got " << entries.size() << '\n';
        return false;
    }
    for (auto [entry, wanted] : std::views::zip(entries, expected))
    {
        if (entry.level != wanted.level || entry.text != wanted.text || entry.href != wanted.href)
        {
            std::cerr << std::format("Expected H{} [{}] {}, got H{} [{}] {}\n",
                                     wanted.level, wanted.text, wanted.href, entry.level, entry.text, entry.href);
            return false;
        }
    }
    return true;
}
} // namespace

int main()
{
    constexpr std::string_view article =
        "# Guide\n\n## \u5b89\u88c5 *Git*\n###### \u5b89\u88c5 **Git**\n"
        "# Appendix {#\u5b89\u88c5-git}\n"
        "#### API &amp; CLI {#API_v1.0:\u8282}\n"
        "### [Notes](notes.md)\n##### {#empty}\n";
    if (!matches(article, {{2, "\u5b89\u88c5 Git", "#%E5%AE%89%E8%A3%85-git-2"},
                           {6, "\u5b89\u88c5 Git", "#%E5%AE%89%E8%A3%85-git-3"},
                           {4, "API & CLI", "#API_v1.0%3A%E8%8A%82"},
                           {3, "Notes", "#notes"}, {5, "", "#empty"}}))
        return 1;
    return matches("Title\n=====\n\n# Another title\n", {}) && matches("Plain paragraph\n", {}) ? 0 : 1;
}
