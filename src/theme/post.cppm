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
using PostBody = void(HtmlWriter&, const Post&);
void render_layout(HtmlWriter& out, const Post& post, PostBody& body);
void render_partial_sidebar(HtmlWriter& out, const Post& post);
}
