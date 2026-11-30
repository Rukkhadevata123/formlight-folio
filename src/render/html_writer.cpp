module formlight.folio.html_writer;

import std;

namespace formlight::folio
{
void HtmlWriter::append_raw(const HtmlFragment& fragment)
{
    buffer_.append(fragment.html_);
}

void HtmlWriter::append_html(std::string_view text)
{
    for (char c : text)
    {
        switch (c)
        {
        case '&':  buffer_ += "&amp;"; break;
        case '<':  buffer_ += "&lt;"; break;
        case '>':  buffer_ += "&gt;"; break;
        case '"':  buffer_ += "&quot;"; break;
        case '\'': buffer_ += "&#39;"; break;
        default:   buffer_ += c;
        }
    }
}
}
