module;
#include <md4c-html.h>

module formlight.folio.markdown_content;
import formlight.folio.markdown_parser;
import std;

namespace formlight::folio
{
namespace
{
struct HtmlOutput
{
    std::string html;
    std::exception_ptr error;
};

void append_output(const MD_CHAR* data, MD_SIZE size, void* userdata) noexcept
{
    auto& output = *static_cast<HtmlOutput*>(userdata);
    // MD4C's output callback cannot cancel rendering. Preserve the first error for the caller.
    if (output.error)
        return;
    try
    {
        output.html.append(data, size);
    }
    catch (...)
    {
        output.error = std::current_exception();
    }
}
} // namespace

HtmlFragment render_markdown_body(std::string_view source, std::size_t body_offset)
{
    const auto body = markdown_body(source, body_offset);
    if (body.empty())
        return HtmlFragment{};

    HtmlOutput output;
    const int result = md_html(body.data(), checked_markdown_size(body), append_output, &output,
                               article_markdown_flags, MD_HTML_FLAG_XHTML);
    if (output.error)
        std::rethrow_exception(output.error);
    if (result != 0)
        throw std::runtime_error("MD4C could not render the Markdown body");
    return HtmlFragment{std::move(output.html)};
}
} // namespace formlight::folio
