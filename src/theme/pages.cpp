module formlight.folio.post;
import std;

namespace formlight::folio
{
void render_post(HtmlWriter& out, const Post& post)
{
    const auto title = post.head.site_title.empty() ? post.title : std::format("{} — {}", post.title, post.head.site_title);
    render_layout(out, {post.head, title, post.title, post.description, "article-page"}, [&] { render_article_body(out, post); });
}

void render_home(HtmlWriter& out, const HomePage& home, const PageLayout& layout)
{
    render_layout(out, layout, [&] { render_partial_home(out, home); });
}
}
