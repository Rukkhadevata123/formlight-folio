module formlight.folio.article_listing;
import formlight.folio.article_links;
import formlight.folio.post;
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

PostNavigation Archives::post_navigation(const ListedArticle& current) const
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
    if (index > 0)
        links.previous = link_to(index - 1);
    if (index + 1 < articles.size())
        links.next = link_to(index + 1);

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
