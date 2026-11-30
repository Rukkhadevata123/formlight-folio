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
};

export void render_post(HtmlWriter& out, const Post& post);
void render_partial_sidebar(HtmlWriter& out, const Post& post);
}
