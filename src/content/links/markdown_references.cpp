module;
#include <md4c.h>

module formlight.folio.markdown_references;
import std;

namespace formlight::folio
{
namespace
{
struct Collector
{
    std::vector<MarkdownReference> references;
    std::exception_ptr error;

    void add(ReferenceKind kind, const MD_ATTRIBUTE& target, MD_OFFSET offset)
    {
        // MD4C uses a null text pointer for an empty destination.
        references.push_back({kind, std::string(target.text ? target.text : "", target.size), offset, 0, 0});
    }
};

int enter_span(MD_SPANTYPE type, void* detail, void* userdata) noexcept
{
    if (type != MD_SPAN_A && type != MD_SPAN_IMG)
        return 0;

    auto& collector = *static_cast<Collector*>(userdata);
    try
    {
        if (type == MD_SPAN_IMG)
        {
            const auto& image = *static_cast<const MD_SPAN_IMG_DETAIL*>(detail);
            collector.add(ReferenceKind::image, image.src, image.opener_offset);
        }
        else
        {
            const auto& link = *static_cast<const MD_SPAN_A_DETAIL*>(detail);
            collector.add(ReferenceKind::link, link.href, link.opener_offset);
        }
        return 0;
    }
    catch (...)
    {
        // Let MD4C release its parse state before propagating an allocation failure.
        collector.error = std::current_exception();
        return 1;
    }
}

void locate_references(std::string_view source, std::size_t body_offset, std::vector<MarkdownReference>& references)
{
    // Footnotes can emit callbacks after the surrounding document has been processed.
    if (!std::ranges::is_sorted(references, {}, &MarkdownReference::byte_offset))
        std::ranges::sort(references, {}, &MarkdownReference::byte_offset);

    // A leading UTF-8 signature occupies bytes in the file, but no editor column.
    std::size_t cursor = source.starts_with("\xef\xbb\xbf") ? 3 : 0;
    std::size_t line = 1;
    std::size_t column = 1;
    for (auto& reference : references)
    {
        reference.byte_offset += body_offset;
        while (cursor < reference.byte_offset)
        {
            const auto byte = static_cast<unsigned char>(source[cursor++]);
            if (byte == '\r' || byte == '\n')
            {
                if (byte == '\r' && cursor < source.size() && source[cursor] == '\n')
                    ++cursor;
                ++line;
                column = 1;
            }
            else if ((byte & 0xc0) != 0x80)
            {
                // In UTF-8, only a four-byte scalar needs two UTF-16 code units.
                column += byte >= 0xf0 ? 2 : 1;
            }
        }
        reference.line = line;
        reference.column = column;
    }
}
}

std::vector<MarkdownReference> read_markdown_references(std::string_view source, std::size_t body_offset)
{
    const auto body = source.substr(body_offset);
    if (body.empty())
        return {};
    if (body.size() >= std::numeric_limits<MD_SIZE>::max())
        throw std::length_error("Markdown body exceeds the MD4C offset range");

    MD_PARSER parser{};
    parser.flags = MD_DIALECT_GITHUB;
    parser.enter_block = [](MD_BLOCKTYPE, void*, void*) { return 0; };
    parser.leave_block = parser.enter_block;
    parser.enter_span = enter_span;
    parser.leave_span = [](MD_SPANTYPE, void*, void*) { return 0; };
    parser.text = [](MD_TEXTTYPE, const MD_CHAR*, MD_SIZE, void*) { return 0; };

    Collector collector{};
    const int result = md_parse(body.data(), static_cast<MD_SIZE>(body.size()), &parser, &collector);
    if (collector.error)
        std::rethrow_exception(collector.error);
    if (result != 0)
        throw std::runtime_error("MD4C could not parse the Markdown body");

    locate_references(source, body_offset, collector.references);
    return std::move(collector.references);
}
}
