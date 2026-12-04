export module formlight.folio.post;

export import formlight.folio.html_writer;
import std;

namespace formlight::folio
{
export struct PageHead
{
    std::string language = "zh-CN";
    std::string site_title;
    std::string canonical_url;
    std::string share_type;
    std::string share_description;
    std::string share_image_url;
};

export struct Post
{
    std::string title;
    HtmlFragment html_content{};
    bool show_sidebar = false;
    std::vector<std::string> tags{};
    HtmlFragment title_html{};
    std::string description{};
    std::string publication_date{};
    std::string updated_date{};
    std::string reading_minutes{};
    std::string license_name{};
    std::string license_url{};
    bool draft = false;
    PageHead head{};
};

export void render_post(HtmlWriter& out, const Post& post);
export struct PageLayout
{
    const PageHead& head;
    std::string_view title;
    std::string_view share_title;
    std::string_view description;
    std::string_view css_class;
};

export struct ArticleCard
{
    std::string href, classes, date, minutes;
    std::string_view title, description;
    std::span<const std::string> categories, tags;
    bool star, draft;
};

export struct HomePage
{
    std::string_view site_title, description;
    std::vector<ArticleCard> cards;
    std::string current, total, previous, next, previous_href, next_href;
    bool paginated;
};

export void render_home(HtmlWriter& out, const HomePage& home, const PageLayout& layout);
void render_layout(HtmlWriter& out, const PageLayout& post, const std::function<void()>& body);
void render_article_body(HtmlWriter& out, const Post& post);
void render_partial_home(HtmlWriter& out, const HomePage& post);
void render_partial_article_card(HtmlWriter& out, const ArticleCard& post);
void render_partial_sidebar(HtmlWriter& out, const Post& post);
}
