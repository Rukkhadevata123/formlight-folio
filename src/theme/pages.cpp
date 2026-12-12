module formlight.folio.theme_pages;
import std;

namespace formlight::folio
{
void render_post(HtmlWriter& out, const Post& post)
{
    const auto title = post.head.site_title.empty() ? post.title : std::format("{} — {}", post.title, post.head.site_title);
    ArticleLayout layout{post, "article-grid"};
    if (post.toc.empty())
        layout.classes += " without-toc";
    if (post.sidebar.empty())
        layout.classes += " without-sidebar";
    render_layout(out, {post.head, title, post.title, post.description, "article-page", "article"},
                  [&] { render_partial_article_layout(out, layout); });
}

void render_not_found(HtmlWriter& out, const NotFoundPage& page, const PageLayout& layout)
{
    render_layout(out, layout, [&] { render_partial_not_found(out, page); });
}

void render_home(HtmlWriter& out, const HomePage& home, const PageLayout& layout)
{
    render_layout(out, layout, [&] { render_partial_home(out, home); });
}

void render_archive(HtmlWriter& out, const ArchivePage& page, const PageLayout& layout)
{
    render_layout(out, layout, [&] { render_partial_archive(out, page); });
}

void render_tag(HtmlWriter& out, const TagPage& page, const PageLayout& layout)
{
    render_layout(out, layout, [&] { render_partial_tag_detail(out, page); });
}
}
