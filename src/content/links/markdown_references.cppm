export module formlight.folio.markdown_references;

import std;

namespace formlight::folio
{
export enum class ReferenceKind { link, image };

export struct MarkdownReference
{
    ReferenceKind kind;
    std::string target;        // Markdown entities decoded, URL percent escapes preserved.
    std::size_t byte_offset;  // Zero-based in the original UTF-8 source.
    std::size_t line;         // One-based.
    std::size_t column;       // One-based UTF-16 code units.
};

// Return emitted link and image destinations in source order, located in the unmodified source.
export std::vector<MarkdownReference> read_markdown_references(std::string_view source, std::size_t body_offset = 0);
}
