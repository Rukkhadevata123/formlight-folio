import std;
import formlight.folio.article_routes;
import formlight.folio.frontmatter;
import formlight.folio.markdown_content;

namespace
{
using namespace formlight::folio;

ArticleFrontmatterByPath read_pages(std::initializer_list<std::pair<std::string_view, std::string_view>> inputs)
{
    ArticleFrontmatterByPath pages;
    for (const auto& [source, text] : inputs)
    {
        auto metadata = read_frontmatter(source, text);
        if (!metadata)
            throw std::runtime_error(std::format("{}: {}", source, metadata.error().message));
        pages.emplace(source, std::move(*metadata));
    }
    return pages;
}

bool conflict(const std::expected<ArticleRoutes, std::string>& routes,
              std::initializer_list<std::string_view> details)
{
    if (routes)
    {
        std::cerr << "Expected conflicting output paths\n";
        return false;
    }
    for (const auto detail : details)
        if (!routes.error().contains(detail))
        {
            std::cerr << "Missing '" << detail << "' in diagnostic: " << routes.error() << '\n';
            return false;
        }
    return true;
}

bool rendered_routes()
{
    constexpr std::string_view source = "+++\narticle = false\n+++\n[Guide](../docs/guide.md#install)";
    const auto pages = read_pages({{"pages/start.md", source}, {"docs/guide.md", "+++\nurl = '/manual/setup.html'\n+++"},
                                   {"draft.md", "+++\ndraft = true\nurl = 'preview/upcoming.html'\n+++"}});
    const auto routes = make_article_routes(pages);
    const ArticleRoutes expected{{"pages/start.md", "pages/start.html"}, {"docs/guide.md", "manual/setup.html"},
                                 {"draft.md", "preview/upcoming.html"}};
    if (!routes || *routes != expected)
    {
        std::cerr << "Expected default, custom and draft routes\n";
        return false;
    }

    const auto page = read_markdown_content("pages/start.md", source, pages.at("pages/start.md").body_offset, &*routes);
    if (!page)
        return false;
    HtmlWriter html;
    html.append_raw(page->body_html);
    if (html.view() == "<p><a href=\"../manual/setup.html#install\">Guide</a></p>\n")
        return true;
    std::cerr << "Unexpected article link: " << html.view();
    return false;
}
} // namespace

int main()
{
    if (!rendered_routes())
        return 1;

    const auto duplicate = read_pages({{"docs/item.md", ""}, {"page.md", "+++\nurl = '/docs/item.html'\n+++"}});
    if (!conflict(make_article_routes(duplicate), {"docs/item.md", "page.md", "docs/item.html"}))
        return 1;

    const auto draft = read_pages({{"docs/item.md", ""}, {"draft.md", "+++\ndraft = true\nurl = 'docs/item.html'\n+++"}});
    const auto published = make_article_routes(draft);
    if (!published || published->at("draft.md") != "docs/item.html" ||
        !conflict(make_article_routes(draft, true), {"docs/item.md", "draft.md", "docs/item.html"}))
        return 1;

    const auto nested = read_pages({{"a.md", "+++\nurl = 'manual/book.html/part/one.html'\n+++"},
                                    {"z.md", "+++\nurl = 'manual/book.html'\n+++"}});
    if (!conflict(make_article_routes(nested), {"a.md", "z.md", "manual/book.html", "directory"}))
        return 1;

    const auto cases = read_pages({{"one.md", "+++\nurl = 'manual/\u00c4.html'\n+++"},
                                   {"two.md", "+++\nurl = 'manual/\u00e4.HTML'\n+++"}});
    const auto routes = make_article_routes(cases);
#ifdef _WIN32
    return conflict(routes, {"one.md", "two.md", "\u00c4.html", "\u00e4.HTML"}) ? 0 : 1;
#else
    return routes && routes->size() == 2 ? 0 : 1;
#endif
}
