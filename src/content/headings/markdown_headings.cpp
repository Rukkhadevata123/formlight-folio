module formlight.folio.markdown_headings;
import formlight.folio.content_urls;
import std;

namespace formlight::folio
{
std::vector<TocEntry> make_table_of_contents(std::span<const MarkdownHeading> headings)
{
    std::vector<TocEntry> entries;
    for (const auto& heading : headings)
        if (heading.level >= 2 && heading.level <= 6 && !heading.id.empty())
            entries.push_back({heading.level, heading.text, fragment_href(heading.id)});
    return entries;
}
} // namespace formlight::folio
