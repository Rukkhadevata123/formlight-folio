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
    const auto body = source.substr(body_offset);
    MD_PARSER parser{};
    parser.enter_span = enter_span;
    Collector collector{};
    parse_markdown(body, parser, &collector, collector.error);

    locate_references(source, body_offset, collector.references);
    return std::move(collector.references);
}
}
