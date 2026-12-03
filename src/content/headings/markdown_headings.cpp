module formlight.folio.markdown_content;
import formlight.folio.content_urls;
import formlight.folio.source_text;
import std;

namespace formlight::folio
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

std::expected<void, HeadingIdError> assign_heading_ids(std::string_view source_path, std::string_view source,
                                                       std::span<MarkdownHeading> headings,
                                                       std::span<ExplicitHeadingMarker> markers)
{
    // Footnote bodies can be emitted late. Diagnose the second definition in source order.
    std::ranges::sort(markers, {}, [](const auto& marker) { return marker.raw.data(); });
    SourceCursor cursor(source);
    std::unordered_map<std::string_view, SourcePosition> definitions;
    for (const auto& [index, raw] : markers)
    {
        const auto id = raw.substr(2, raw.size() - 3);
        const auto position = cursor.advance_to(static_cast<std::size_t>(raw.data() - source.data()));
        const auto error = [&](std::string message) {
            return std::unexpected(HeadingIdError{std::string(source_path), position.line, position.column, std::move(message)});
        };
        if (!valid_heading_id(id))
            return error(std::format("Invalid heading ID '{}'", id));
        const auto [first, inserted] = definitions.emplace(id, position);
        if (!inserted)
            return error(std::format("Duplicate heading ID '{}' (first defined at line {}, column {})",
                                     id, first->second.line, first->second.column));
        headings[index].id = id;
    }
    assign_automatic_heading_ids(headings);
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
