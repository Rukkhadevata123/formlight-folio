export module formlight.folio.html_writer;

import std;

namespace formlight::folio
{
export class HtmlFragment;

export class HtmlWriter
{
  public:
    void append_literal(std::string_view text) { buffer_.append(text); }
    void append_html(std::string_view text);
    void append_raw(const HtmlFragment& fragment);
    [[nodiscard]] std::string_view view() const & noexcept { return buffer_; }
    std::string_view view() const && = delete;
    [[nodiscard]] std::string take_string() && { return std::move(buffer_); }

  private:
    std::string buffer_;
};

export class HtmlFragment
{
  public:
    explicit HtmlFragment(std::string trusted_html = {}) : html_(std::move(trusted_html)) {}
    [[nodiscard]] bool empty() const noexcept { return html_.empty(); }

  private:
    friend class HtmlWriter;
    std::string html_;
};
}
