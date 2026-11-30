export module formlight.folio.html_writer;

import std;

namespace formlight::folio
{
export class HtmlWriter
{
  public:
    void append_literal(std::string_view text) { buffer_.append(text); }
    void append_html(std::string_view text);
    [[nodiscard]] std::string_view view() const & noexcept { return buffer_; }
    std::string_view view() const && = delete;

  private:
    std::string buffer_;
};
}
