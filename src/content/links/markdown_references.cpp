module;
#include <md4c.h>

module formlight.folio.markdown_references;
import formlight.folio.markdown_parser;
import formlight.folio.source_text;
import std;

namespace formlight::folio
{
namespace
{
struct Collector
{
    std::vector<MarkdownReference> references;
    unsigned image_depth = 0;
    std::exception_ptr error;

    void add(ReferenceKind kind, const MD_ATTRIBUTE& target, MD_OFFSET offset)
    {
        references.push_back({kind, decode_attribute(target), offset, 0, 0});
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
            if (collector.image_depth++ == 0)
                collector.add(ReferenceKind::image, image.src, image.opener_offset);
        }
        else if (collector.image_depth == 0)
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

int leave_span(MD_SPANTYPE type, void*, void* userdata) noexcept
{
    if (type == MD_SPAN_IMG)
        --static_cast<Collector*>(userdata)->image_depth;
    return 0;
}

void locate_references(std::string_view source, std::size_t body_offset, std::vector<MarkdownReference>& references)
{
    // Footnotes can emit callbacks after the surrounding document has been processed.
    if (!std::ranges::is_sorted(references, {}, &MarkdownReference::byte_offset))
        std::ranges::sort(references, {}, &MarkdownReference::byte_offset);

    SourceCursor cursor(source);
    for (auto& reference : references)
    {
        reference.byte_offset += body_offset;
        const auto position = cursor.advance_to(reference.byte_offset);
        reference.line = position.line;
        reference.column = position.column;
    }
}
}

std::vector<MarkdownReference> read_markdown_references(std::string_view source, std::size_t body_offset)
{
    const auto body = markdown_body(source, body_offset);
    MD_PARSER parser{};
    parser.enter_span = enter_span;
    parser.leave_span = leave_span;
    Collector collector{};
    parse_markdown(body, parser, &collector, collector.error);

    locate_references(source, source.size() - body.size(), collector.references);
    return std::move(collector.references);
}
}
