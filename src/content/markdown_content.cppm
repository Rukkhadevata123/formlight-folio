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

export struct HeadingIdError
{
    std::string source_path;
    std::size_t line;
    std::size_t column; // One-based UTF-16 column of the opening brace.
    std::string message;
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
};

// Parse the body once. Diagnostics refer to the full source, including frontmatter.
// With routes, source_path is the content-relative route key for the referring article.
export std::expected<MarkdownContent, HeadingIdError>
read_markdown_content(std::string_view source_path, std::string_view source, std::size_t body_offset = 0,
                      const ArticleRoutes* routes = nullptr);
export std::vector<TocEntry> make_table_of_contents(std::span<const MarkdownHeading> headings);

// Offsets bound the already-rendered inline content of each heading, in event order.
struct HeadingHtmlRange
{
    std::size_t begin;
    std::size_t end;
};

class FootnoteHtml
{
  public:
    void reference(std::string& html, unsigned note);
    void backlinks(std::string& html, unsigned note);
    void resolve(std::string& html, std::span<HeadingHtmlRange> headings) const;

  private:
    struct Insertion
    {
        std::size_t offset;
        unsigned note;
        unsigned occurrence; // One-based reference, or zero for the definition's backlinks.
    };
    std::vector<Insertion> insertions_;
    std::vector<unsigned> counts_;
};

void finish_markdown_html(MarkdownContent& content, std::string html,
                          std::span<const HeadingHtmlRange> ranges, bool has_title);
void append_code_block_open(std::string& html, std::string_view language);
void append_container_open(std::string& html, std::string_view kind, std::string_view title);

// Per-parse heading state. Marker views borrow the source until finish().
class HeadingCapture
{
  public:
    void begin(unsigned level, std::string_view prefix, std::string_view last_line, bool first, std::size_t html_size);
    std::optional<std::string_view> take_marker(std::string_view chunk, std::string& html);
    void end(std::string& search_text, std::string& html);
    std::expected<void, HeadingIdError> finish(std::string_view path, std::string_view source,
                                               MarkdownContent& content, std::string html, const FootnoteHtml& footnotes);

    std::string& text() { return headings_.back().text; }
    void enter_span() { ++span_depth_; }
    void leave_span() { --span_depth_; }
    void rendered_text(bool is_break, HeadingHtmlRange range);

  private:
    struct ExplicitMarker
    {
        std::size_t heading_index;
        std::string_view raw;
    };
    std::vector<MarkdownHeading> headings_;
    std::vector<ExplicitMarker> markers_;
    std::vector<HeadingHtmlRange> ranges_;
    std::string_view candidate_;
    unsigned span_depth_ = 0;
    std::optional<HeadingHtmlRange> last_break_;
    bool has_title_ = false;
};
} // namespace formlight::folio
