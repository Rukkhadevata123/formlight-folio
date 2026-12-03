export module formlight.folio.markdown_headings;
import std;

namespace formlight::folio
{
export struct MarkdownHeading
{
    unsigned level;
    std::string text;
};

// Collect headings from the Markdown body in document order.
export std::vector<MarkdownHeading> read_markdown_headings(std::string_view source, std::size_t body_offset = 0);
} // namespace formlight::folio
