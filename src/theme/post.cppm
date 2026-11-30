export module formlight.folio.post;

export import formlight.folio.html_writer;
import std;

namespace formlight::folio
{
export struct Post
{
    std::string title;
    HtmlFragment html_content{};
};

export void render_post(HtmlWriter& out, const Post& post);
}
