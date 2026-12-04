module;
#include <sha256.h>

module formlight.folio.article_listing;
import formlight.folio.article_links;
import formlight.folio.page_head;
import formlight.folio.post;
import std;

namespace formlight::folio
{
namespace
{
constexpr std::string_view category_path = "categories.html";
constexpr std::string_view tag_path = "tags.html";

std::string group_id(std::string_view prefix, std::string_view name)
{
    std::string id(prefix);
    for (unsigned char byte : name)
        std::format_to(std::back_inserter(id), "{:02x}", byte);
    return id;
}
}

Archives::Archives(ArticleList ordered)
{
    for (const auto* article : ordered)
    {
        for (const auto& name : article->page->categories)
        {
            auto [it, inserted] = categories.try_emplace(name);
            if (inserted)
                it->second.id = group_id("category-", name);
            it->second.articles.push_back(article);
        }
        for (const auto& name : article->page->tags)
        {
            auto [it, inserted] = tags.try_emplace(name);
            if (inserted)
            {
                it->second.id = group_id("tag-", name);
                it->second.detail_path = std::format("tags/{}.html", SHA256{}(name.data(), name.size()));
            }
            it->second.articles.push_back(article);
        }
    }
}

ArticleTerms Archives::links(const ArticleFrontmatter& page, std::string_view from) const
{
    ArticleTerms terms;
    if (!page.article)
        return terms;
    for (const auto& name : page.categories)
        terms.categories.push_back({name, relative_href(from, category_path) + "#" + categories.at(name).id});
    for (const auto& name : page.tags)
        terms.tags.push_back({name, relative_href(from, tags.at(name).detail_path)});
    return terms;
}

BrowseNav Archives::navigation(std::string_view from) const
{
    BrowseNav nav;
    if (!categories.empty())
        nav.links.push_back({"分类", relative_href(from, category_path), from == category_path ? "page" : ""});
    if (!tags.empty())
        nav.links.push_back({"标签", relative_href(from, tag_path), from == tag_path ? "page" : ""});
    return nav;
}

std::vector<std::string> Archives::paths() const
{
    std::vector<std::string> paths;
    if (!categories.empty())
        paths.emplace_back(category_path);
    if (!tags.empty())
        paths.emplace_back(tag_path);
    for (const auto& [name, group] : tags)
        paths.push_back(group.detail_path);
    return paths;
}

namespace
{
void render_index(HtmlWriter& out, const ArchiveGroups& groups, std::string_view path,
                  const Archives& archives, const SiteConfig& site)
{
    const bool tags = path == tag_path;
    ArchivePage page{
        .heading = tags ? "标签归档" : "分类归档",
        .index_label = tags ? "标签索引" : "分类索引",
        .home_href = relative_href(path, "index.html"),
        .browse = archives.navigation(path)
    };
    for (const auto& [name, group] : groups)
    {
        const auto detail = tags ? relative_href(path, group.detail_path) : std::string{};
        ArchiveSection section{.name = name, .id = group.id, .href = tags ? detail : "#" + group.id,
                               .detail_href = detail, .count = std::to_string(group.articles.size())};
        for (const auto* entry : group.articles)
        {
            const auto& article = *entry->page;
            section.entries.push_back({relative_href(path, article.output_path),
                                       article.date ? std::format("{:%F}", *article.date) : "",
                                       article.title, article.draft});
        }
        page.sections.push_back(std::move(section));
    }
    const auto title = std::format("{} — {}", page.heading, site.title);
    const auto head = make_page_head(site, path, "website");
    render_archive(out, page, {head, title, title, {}, tags ? "archive-shell tag-archive" : "archive-shell category-archive"});
}

void render_detail(HtmlWriter& out, std::string_view name, const ArchiveGroup& group,
                   const Archives& archives, const SiteConfig& site)
{
    const auto& path = group.detail_path;
    TagPage page{.name = name, .home_href = relative_href(path, "index.html"), .tags_href = relative_href(path, tag_path),
                 .count = std::to_string(group.articles.size()), .browse = archives.navigation(path)};
    for (const auto* entry : group.articles)
        page.cards.push_back(make_card(*entry, path, archives));

    const auto title = std::format("标签：{} — {}", name, site.title);
    const auto head = make_page_head(site, path, "website");
    render_tag(out, page, {head, title, title, {}, "archive-shell tag-detail"});
}
}

void render_archive_pages(ListingOutput output, const Archives& archives, const SiteConfig& site)
{
    for (const auto& [path, groups] : {std::pair{category_path, &archives.categories}, {tag_path, &archives.tags}})
    {
        if (!groups->empty())
        {
            HtmlWriter out;
            render_index(out, *groups, path, archives, site);
            output.add(path, std::move(out));
        }
    }
    for (const auto& [name, group] : archives.tags)
    {
        HtmlWriter out;
        render_detail(out, name, group, archives, site);
        output.add(group.detail_path, std::move(out));
    }
}
}
