export module formlight.folio.markdown_content;
export import formlight.folio.markdown_headings;
import std;

namespace formlight::folio
{
export struct MarkdownContent
{
    std::vector<MarkdownHeading> headings;
    std::string search_text;
};

// Parse the body once. Diagnostics refer to the full source, including frontmatter.
export std::expected<MarkdownContent, HeadingIdError>
read_markdown_content(std::string_view source_path, std::string_view source, std::size_t body_offset = 0);
} // namespace formlight::folio
