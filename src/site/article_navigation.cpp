module formlight.folio.article_listing;
import formlight.folio.article_links;
import formlight.folio.theme_pages;
import formlight.folio.page_head;
import formlight.folio.theme_options;
import std;

namespace formlight::folio
{
namespace
{
struct Match
{
    std::size_t shared_tags{};
    bool shares_category{};
};

using RankedMatch = std::pair<std::size_t, Match>;

bool more_relevant(const RankedMatch& a, const RankedMatch& b)
{
    if (a.second.shared_tags != b.second.shared_tags)
        return a.second.shared_tags > b.second.shared_tags;
    if (a.second.shares_category != b.second.shares_category)
        return a.second.shares_category;
    return a.first < b.first;
}
}

ArticleSidebar Archives::article_sidebar(const ListedArticle& current, const PageContext& context) const
{
    const auto& path = current.page->output_path;
    const auto group_for = [&](std::string_view name, ArticleList list) {
        SidebarGroup group{.name = name, .count = std::to_string(list.size())};
        for (const auto* entry : list)
        {
            const bool active = entry == &current;
            if (active)
                group.current_class = "is-current";
            const auto& page = *entry->page;
            group.entries.push_back({relative_href(path, page.output_path), page.title, active ? "page" : "", page.draft});
        }
        return group;
    };

    ArticleSidebar sidebar;
    sidebar.starred = group_for("精选文章", starred);
    for (const auto& [name, group] : categories)
        sidebar.categories.push_back(group_for(name, group.articles));
    if (!uncategorized.empty())
        sidebar.categories.push_back(group_for("未分类", uncategorized));
    sidebar.shortcuts = context.navigation(path, context.site.theme.sidebar);
    return sidebar;
}

PostNavigation Archives::post_navigation(const ListedArticle& current, const ThemeOptions::FeaturesOptions& features) const
{
    PostNavigation links;
    const auto& page = *current.page;
    if (!page.article)
        return links;

    const auto link_to = [&](std::size_t index) {
        const auto& target = *articles[index]->page;
        return PostLink{relative_href(page.output_path, target.output_path), target.title, target.draft};
    };
    const auto index = current.list_index;
    if (features.previous_next.value)
    {
        if (index > 0)
            links.previous = link_to(index - 1);
        if (index + 1 < articles.size())
            links.next = link_to(index + 1);
    }
    if (!features.related_articles.value)
        return links;

    std::unordered_map<std::size_t, Match> matches;
    for (const auto& tag : page.tags)
        for (const auto* article : tags.at(tag).articles)
            ++matches[article->list_index].shared_tags;
    for (const auto& category : page.categories)
        for (const auto* article : categories.at(category).articles)
            matches[article->list_index].shares_category = true;
    matches.erase(index);

    std::array<RankedMatch, 3> best;
    const auto end = std::ranges::partial_sort_copy(matches, best, more_relevant).out;
    for (auto it = best.begin(); it != end; ++it)
        links.related.push_back(link_to(it->first));
    return links;
}
}
