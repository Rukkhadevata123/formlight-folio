module formlight.folio.markdown_content;
import formlight.folio.content_urls;
import formlight.folio.source_text;
import std;

namespace formlight::folio
{
namespace
{
std::string automatic_id_base(std::string_view text)
{
    std::string base;
    bool separator = false;
    while (!text.empty())
    {
        const auto width = word_character_size(text);
        if (width == 0)
        {
            separator = !base.empty();
            text.remove_prefix(1);
            continue;
        }
        if (separator)
            base.push_back('-');
        const char first = text.front();
        if (first >= 'A' && first <= 'Z')
            base.push_back(static_cast<char>(first - 'A' + 'a'));
        else
            base.append(text.substr(0, width));
        text.remove_prefix(width);
        separator = false;
    }
    if (base.empty())
        return "section";
    return base;
}

} // namespace

void HeadingCapture::begin(unsigned level, std::string_view prefix, bool first, std::size_t html_size)
{
    current_ = {level, {}, {}};
    inline_begin_ = html_size;
    is_title_ = first && level == 1;
    if (is_title_)
    {
        // A preceding reference definition counts as a block but has no MD4C callback.
        const auto newline = prefix.find_last_of("\r\n");
        is_title_ = newline == prefix.npos || prefix.substr(0, newline).find_first_not_of(" \t\r\n") == prefix.npos;
    }
}

void HeadingCapture::end(MarkdownContent& content, std::string& html)
{
    auto base = automatic_id_base(current_.text);
    const auto [entry, available] = next_suffix_.try_emplace(base, 2);
    if (available)
        current_.id = std::move(base);
    else
    {
        // A generated suffix may already be occupied by a heading such as "Part 2".
        auto& suffix = entry->second;
        do
            current_.id = std::format("{}-{}", base, suffix++);
        while (!next_suffix_.try_emplace(current_.id, 2).second);
    }

    const auto level = current_.level;
    auto heading = std::format("<h{} id=\"{}\">", level, current_.id);
    heading.append(html, inline_begin_, std::string::npos);
    if (level >= 2)
        std::format_to(std::back_inserter(heading), " <a class=\"heading-anchor\" href=\"{}\" aria-label=\"\u94fe\u63a5\u5230\u672c\u8282\">#</a>",
                       fragment_href(current_.id));
    std::format_to(std::back_inserter(heading), "</h{}>", level);

    html.resize(inline_begin_);
    if (is_title_)
        content.title_html = HtmlFragment{std::move(heading)};
    else
        html.append(heading).push_back('\n');
    content.search_text.append(current_.text);
    content.headings.push_back(std::move(current_));
}

std::set<std::string, std::less<>> MarkdownContent::heading_ids() const
{
    std::set<std::string, std::less<>> ids;
    for (const auto& heading : headings)
        ids.insert(heading.id);
    return ids;
}

std::vector<TocEntry> make_table_of_contents(std::span<const MarkdownHeading> headings)
{
    std::vector<TocEntry> entries;
    for (const auto& heading : headings)
        if (heading.level >= 2 && heading.level <= 6 && !heading.id.empty())
            entries.push_back({heading.level, heading.text, fragment_href(heading.id)});
    return entries;
}
} // namespace formlight::folio
