module formlight.folio.markdown_content;
import formlight.folio.content_urls;
import formlight.folio.source_text;
import std;

namespace formlight::folio
{
namespace
{
// Inspect raw spelling so escaped braces and entity expansions stay literal.
std::string_view heading_id_marker(std::string_view last_line)
{
    const auto line = trim_end_unicode_space(last_line);
    if (!line.ends_with('}'))
        return {};
    const auto start = line.rfind("{#");
    if (start == line.npos)
        return {};
    const auto prefix = line.substr(0, start);
    const auto marker = line.substr(start);
    if ((!prefix.empty() && trim_end_unicode_space(prefix).size() == prefix.size()) || marker.contains('\\'))
        return {};
    return marker;
}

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

bool valid_heading_id(std::string_view id)
{
    if (id.empty())
        return false;
    while (!id.empty())
    {
        const auto width = std::string_view("-_.:").contains(id.front()) ? 1 : word_character_size(id);
        if (width == 0)
            return false;
        id.remove_prefix(width);
    }
    return true;
}

void assign_automatic_heading_ids(std::span<MarkdownHeading> headings)
{
    // Every occupied ID can itself be the base of a later heading.
    std::unordered_map<std::string, std::size_t> next_suffix;
    for (const auto& heading : headings)
        if (!heading.id.empty())
            next_suffix.try_emplace(heading.id, 2);

    for (auto& heading : headings)
    {
        if (!heading.id.empty())
            continue;
        auto base = automatic_id_base(heading.text);
        const auto [entry, available] = next_suffix.try_emplace(base, 2);
        if (available)
        {
            heading.id = std::move(base);
            continue;
        }

        // References to map elements remain valid when an insertion rehashes.
        auto& suffix = entry->second;
        do
        {
            heading.id = std::format("{}-{}", base, suffix++);
        } while (!next_suffix.try_emplace(heading.id, 2).second);
    }
}

} // namespace

void HeadingCapture::begin(unsigned level, std::string_view prefix, std::string_view last_line,
                          bool first, std::size_t html_size)
{
    if (first && level == 1)
    {
        // A preceding reference definition counts as a block but has no MD4C callback.
        const auto newline = prefix.find_last_of("\r\n");
        has_title_ = newline == prefix.npos || prefix.substr(0, newline).find_first_not_of(" \t\r\n") == prefix.npos;
    }
    headings_.push_back({level, {}, {}});
    ranges_.push_back({html_size, html_size});
    candidate_ = heading_id_marker(last_line);
    span_depth_ = 0;
    last_break_.reset();
}

void HeadingCapture::rendered_text(bool is_break, HeadingHtmlRange range)
{
    if (is_break)
        last_break_ = range;
    else
        last_break_.reset();
}

std::optional<std::string_view> HeadingCapture::take_marker(std::string_view chunk, std::string& html)
{
    if (candidate_.empty() || span_depth_ != 0)
        return std::nullopt;

    // Match the original opener, even when earlier text has the same spelling.
    const auto opener = chunk.rfind("{#");
    if (opener == chunk.npos || chunk.data() + opener != candidate_.data())
        return std::nullopt;

    const auto prefix = trim_end_unicode_space(chunk.substr(0, opener));
    if (last_break_ && prefix.empty())
    {
        text().pop_back();
        html.erase(last_break_->begin, last_break_->end - last_break_->begin);
    }
    markers_.push_back({headings_.size() - 1, candidate_});
    return prefix;
}

void HeadingCapture::end(std::string& search_text, std::string& html)
{
    search_text.append(text());
    ranges_.back().end = html.size();
    html.push_back('\n');
}

std::expected<void, HeadingIdError> HeadingCapture::finish(std::string_view path, std::string_view source,
                                                           MarkdownContent& content, std::string html, const FootnoteHtml& footnotes)
{
    // Footnote bodies can be emitted late. Diagnose the second definition in source order.
    std::ranges::sort(markers_, {}, [](const auto& marker) { return marker.raw.data(); });
    SourceCursor cursor(source);
    std::unordered_map<std::string_view, SourcePosition> definitions;
    for (const auto& [index, raw] : markers_)
    {
        const auto id = raw.substr(2, raw.size() - 3);
        const auto position = cursor.advance_to(static_cast<std::size_t>(raw.data() - source.data()));
        const auto error = [&](std::string message) {
            return std::unexpected(HeadingIdError{std::string(path), position.line, position.column, std::move(message)});
        };
        if (!valid_heading_id(id))
            return error(std::format("Invalid heading ID '{}'", id));
        const auto [first, inserted] = definitions.emplace(id, position);
        if (!inserted)
            return error(std::format("Duplicate heading ID '{}' (first defined at line {}, column {})",
                                     id, first->second.line, first->second.column));
        headings_[index].id = id;
    }
    assign_automatic_heading_ids(headings_);
    content.headings = std::move(headings_);
    footnotes.resolve(html, ranges_);
    finish_markdown_html(content, std::move(html), ranges_, has_title_);
    return {};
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
