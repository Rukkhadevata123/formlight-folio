export module formlight.folio.markdown_content;
export import formlight.folio.html_writer;
import formlight.folio.article_links;
import std;

namespace formlight::folio
{
export struct MarkdownHeading
{
    unsigned level;
    std::string text;
    std::string id; // Unique within the document, stored as unescaped UTF-8.
};

export struct TocEntry
{
    unsigned level;
    std::string text;
    std::string href;
};

export struct MarkdownContent
{
    std::vector<MarkdownHeading> headings;
    std::string search_text;
    std::uint64_t reading_minutes = 1;
    HtmlFragment title_html{};
    HtmlFragment body_html{};

    std::set<std::string, std::less<>> heading_ids() const;
};

// With routes, source_path is the content-relative route key for the referring article.
export MarkdownContent read_markdown_content(std::string_view source_path, std::string_view source,
                                             std::size_t body_offset = 0, const ArticleRoutes* routes = nullptr);
export std::vector<TocEntry> make_table_of_contents(std::span<const MarkdownHeading> headings);

void append_code_block_open(std::string& html, std::string_view language);
void append_container_open(std::string& html, std::string_view kind, std::string_view title);

class HeadingCapture
{
  public:
    void begin(unsigned level, std::string_view prefix, bool first, std::size_t html_size);
    void end(MarkdownContent& content, std::string& html);
    std::string& text() { return current_.text; }

  private:
    MarkdownHeading current_{};
    std::unordered_map<std::string, std::size_t> next_suffix_;
    std::size_t inline_begin_ = 0;
    bool is_title_ = false;
};
} // namespace formlight::folio
