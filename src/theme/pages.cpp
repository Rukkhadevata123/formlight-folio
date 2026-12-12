module formlight.folio.theme_pages;
import std;

namespace formlight::folio
{
PaletteMenu make_palette_menu(std::span<const Palette> custom, std::string_view seed,
                              std::string_view mode, bool enabled)
{
    PaletteMenu menu{seed, mode};
    if (!enabled)
        return menu;

    // Replace a built-in in place, then append new IDs in declaration order.
    const auto builtins = builtin_palettes();
    menu.choices.reserve(builtins.size() + custom.size());
    const auto append = [&](const Palette& palette) {
        if (!menu.ids.empty())
            menu.ids += ' ';
        menu.ids += palette.id;
        menu.choices.push_back({palette.id, palette.name, palette.id == seed ? "true" : "false"});
    };
    for (const auto& item : builtins)
    {
        const auto replacement = std::ranges::find(custom, item.id, &Palette::id);
        append(replacement == custom.end() ? item : *replacement);
    }
    for (const auto& item : custom)
        if (!std::ranges::contains(builtins, item.id, &Palette::id))
            append(item);
    return menu;
}

PaletteMenu::View default_palette_menu()
{
    static const auto menu = make_palette_menu({}, builtin_palettes().front().id, {}, true);
    return menu.view();
}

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
    render_layout(out, layout, [&] {
        switch (layout.head.preset)
        {
        case LayoutPreset::value_blog:    return render_partial_home(out, home);
        case LayoutPreset::value_docs:    return render_partial_home_docs(out, home);
        case LayoutPreset::value_minimal: return render_partial_home_minimal(out, home);
        }
    });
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
