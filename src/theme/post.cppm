export module formlight.folio.post;

export import formlight.folio.html_writer;
import std;

namespace formlight::folio
{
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
};

export void render_post(HtmlWriter& out, const Post& post);
using PostBody = void(HtmlWriter&, const Post&);
void render_layout(HtmlWriter& out, const Post& post, PostBody& body);
void render_partial_sidebar(HtmlWriter& out, const Post& post);
}
