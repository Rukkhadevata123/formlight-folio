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
constexpr std::string_view year_path = "archives.html";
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

Archives::Archives(ArticleList ordered) : articles(ordered)
{
    for (const auto* article : ordered)
    {
        if (article->page->star)
            starred.push_back(article);
        if (article->page->categories.empty())
            uncategorized.push_back(article);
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

HomeSidebar Archives::home_sidebar(std::string_view from) const
{
    HomeSidebar sidebar;
    for (const auto* entry : starred)
        sidebar.starred.push_back({entry->page->title, relative_href(from, entry->page->output_path)});

    for (const auto& [name, group] : categories)
        sidebar.categories.push_back({name, std::to_string(group.articles.size())});
    if (!uncategorized.empty())
        sidebar.categories.push_back({"未分类", std::to_string(uncategorized.size())});
    return sidebar;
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

BrowseNav Archives::navigation(std::string_view from, std::string_view site_root) const
{
    BrowseNav nav;
    const auto add = [&](std::string name, std::string_view path) {
        auto href = site_root.empty() ? relative_href(from, path) : std::string(site_root).append(path);
        nav.links.push_back({std::move(name), std::move(href), from == path ? "page" : ""});
    };
    if (!articles.empty())
        add("年份归档", year_path);
    if (!categories.empty())
        add("分类", category_path);
    if (!tags.empty())
        add("标签", tag_path);
    return nav;
}

std::vector<std::string> Archives::paths() const
{
    std::vector<std::string> paths;
    if (!articles.empty())
        paths.emplace_back(year_path);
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
ArchiveSection make_section(std::string_view name, std::string id, ArticleList articles,
                            std::string_view from, std::string detail_href = {})
{
    ArchiveSection section{
        .name = std::string(name), .id = std::move(id), .detail_href = std::move(detail_href),
        .count = std::to_string(articles.size())
    };
    section.href = section.detail_href.empty() ? "#" + section.id : section.detail_href;
    for (const auto* entry : articles)
    {
        const auto& article = *entry->page;
        section.entries.push_back({relative_href(from, article.output_path),
                                   article.date ? std::format("{:%F}", *article.date) : "",
                                   article.title, article.draft});
    }
    return section;
}

std::vector<ArchiveSection> named_sections(const ArchiveGroups& groups, std::string_view from)
{
    std::vector<ArchiveSection> sections;
    for (const auto& [name, group] : groups)
    {
        auto detail = group.detail_path.empty() ? std::string{} : relative_href(from, group.detail_path);
        sections.push_back(make_section(name, group.id, group.articles, from, std::move(detail)));
    }
    return sections;
}

std::vector<ArchiveSection> year_sections(ArticleList ordered)
{
    const auto year_of = [](const ListedArticle* article) {
        return article->page->date.transform([](auto date) { return date.year(); });
    };
    const auto same_year = [&](const auto* a, const auto* b) { return year_of(a) == year_of(b); };

    std::vector<ArchiveSection> sections;
    for (auto group : std::views::chunk_by(ordered, same_year))
    {
        const auto year = year_of(group.front());
        const auto label = year ? std::format("{:04}", static_cast<int>(*year)) : "未注明日期";
        auto section = make_section(label, year ? "year-" + label : "undated", group, year_path);
        if (year)
            section.heading_suffix = " 年";
        sections.push_back(std::move(section));
    }
    return sections;
}

void render_detail(HtmlWriter& out, std::string_view name, const ArchiveGroup& group,
                   const Archives& archives, const PageContext& context)
{
    const auto& path = group.detail_path;
    TagPage page{.name = name, .home_href = relative_href(path, "index.html"), .tags_href = relative_href(path, tag_path),
                 .count = std::to_string(group.articles.size()), .browse = archives.navigation(path)};
    for (const auto* entry : group.articles)
        page.cards.push_back(make_card(*entry, path, archives));

    const auto title = std::format("标签：{} — {}", name, context.site.title);
    const auto head = context.page_head(path, "website");
    render_tag(out, page, {head, title, title, {}, "archive-shell tag-detail"});
}
}

void render_archive_pages(ListingOutput output, const Archives& archives, const PageContext& context)
{
    const auto publish_index = [&](std::string_view path, std::string_view heading, std::string_view label,
                                   std::string_view css, std::vector<ArchiveSection> sections) {
        ArchivePage page{.heading = heading, .index_label = label, .home_href = relative_href(path, "index.html"),
                         .browse = archives.navigation(path), .sections = std::move(sections)};
        const auto title = std::format("{} — {}", heading, context.site.title);
        const auto head = context.page_head(path, "website");
        HtmlWriter out;
        render_archive(out, page, {head, title, title, {}, css});
        output.add(path, std::move(out));
    };
    if (!archives.articles.empty())
        publish_index(year_path, "文章归档", "年份索引", "archive-shell year-archive", year_sections(archives.articles));
    if (!archives.categories.empty())
        publish_index(category_path, "分类归档", "分类索引", "archive-shell category-archive",
                      named_sections(archives.categories, category_path));
    if (!archives.tags.empty())
        publish_index(tag_path, "标签归档", "标签索引", "archive-shell tag-archive", named_sections(archives.tags, tag_path));

    for (const auto& [name, group] : archives.tags)
    {
        HtmlWriter out;
        render_detail(out, name, group, archives, context);
        output.add(group.detail_path, std::move(out));
    }
}
}
