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

export std::vector<TocEntry> make_table_of_contents(std::span<const MarkdownHeading> headings);
} // namespace formlight::folio
