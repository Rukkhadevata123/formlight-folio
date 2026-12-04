module formlight.folio.site_pages;
import formlight.folio.page_head;
import formlight.folio.article_links;
import formlight.folio.post;
import std;

namespace formlight::folio
{
std::vector<std::string> home_page_paths(std::size_t article_count, std::size_t page_size)
{
    const auto count = article_count == 0 ? 1 : 1 + (article_count - 1) / page_size;
    std::vector<std::string> paths{"index.html"};
    for (std::size_t number = 2; number <= count; ++number)
        paths.push_back(std::format("page/{}.html", number));
    return paths;
}

namespace
{
ArticleCard make_card(const ListedArticle& entry, std::string_view from)
{
    const auto& page = *entry.page;
    const std::string_view description = page.description ? std::string_view(*page.description) : "";
    return {
        .href = relative_href(from, page.output_path),
        .classes = std::format("{} {}", description.empty() ? "is-compact" : "", page.star ? "is-featured" : ""),
        .date = page.date ? std::format("{:%F}", *page.date) : "",
        .minutes = std::to_string(entry.reading_minutes),
        .title = page.title,
        .description = description,
        .categories = page.categories,
        .tags = page.tags,
        .star = page.star,
        .draft = page.draft
    };
}
}

void render_home_pages(SitePages& result, PublishedTargets& targets, std::span<ListedArticle> articles,
                       std::span<const std::string> paths, const SiteConfig& site)
{
    std::ranges::sort(articles, [](const ListedArticle& a, const ListedArticle& b) {
        if (a.page->date != b.page->date)
            return a.page->date > b.page->date;
        return a.sort_href < b.sort_href;
    });

    const auto size = static_cast<std::size_t>(site.page_size);
    for (std::size_t i = 0; i < paths.size(); ++i)
    {
        const auto& path = paths[i];
        HomePage home{.site_title = site.title, .description = site.description ? std::string_view(*site.description) : "",
                      .current = std::to_string(i + 1), .total = std::to_string(paths.size()), .paginated = paths.size() > 1};
        if (i > 0)
        {
            home.previous = std::to_string(i);
            home.previous_href = relative_href(path, paths[i - 1]);
        }
        if (i + 1 < paths.size())
        {
            home.next = std::to_string(i + 2);
            home.next_href = relative_href(path, paths[i + 1]);
        }
        const auto group = articles.first(std::min(articles.size(), size));
        for (const auto& article : group)
            home.cards.push_back(make_card(article, path));
        articles = articles.subspan(group.size());

        const auto title = i == 0 ? site.title : std::format("{} — 第 {} 页", site.title, i + 1);
        const auto head = make_page_head(site, path, "website");
        HtmlWriter out;
        render_home(out, home, {head, title, title, home.description, "home-page"});
        targets.add_page(path, out.view());
        result.html_by_path.emplace(path, std::move(out).take_string());
    }
}
}
