export module formlight.folio.markdown_headings;
import std;

namespace formlight::folio
{
export struct MarkdownHeading
{
    unsigned level;
    std::string text;
    std::string id; // Unique within the document, stored as unescaped UTF-8.
};

export struct HeadingIdError
{
    std::string source_path;
    std::size_t line;
    std::size_t column; // One-based UTF-16 column of the opening brace.
    std::string message;
};

export struct TocEntry
{
    unsigned level;
    std::string text;
    std::string href;
};

// Collect headings in document order. All error locations refer to the full source.
export std::expected<std::vector<MarkdownHeading>, HeadingIdError>
read_markdown_headings(std::string_view source_path, std::string_view source, std::size_t body_offset = 0);

export std::vector<TocEntry> make_table_of_contents(std::span<const MarkdownHeading> headings);
} // namespace formlight::folio
