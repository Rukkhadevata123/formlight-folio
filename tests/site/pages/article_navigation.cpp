#include "../site_fixture.hpp"
import formlight.folio.site_pages;

namespace
{
using namespace formlight::folio;
using site_test::require;
using std::string_view;

void check(const SitePages& pages, const std::string& path, string_view previous, string_view next,
           std::initializer_list<string_view> related)
{
    const string_view html = pages.html_by_path.at(path);
    const auto end = html.find("</article>");
    require(end != html.npos, path + ": missing article");
    const auto footer = html.substr(end);
    const auto nav = footer.find("<nav class=\"article-navigation\"");
    require((nav != footer.npos) == (!previous.empty() || !next.empty()), path + ": unexpected navigation");
    for (const auto& [rel, href] : {std::pair{"prev", previous}, {"next", next}})
    {
        const auto attr = std::format("rel=\"{}\"", rel);
        require(href.empty() ? !footer.contains(attr) : footer.contains(std::format("href=\"{}\" {}", href, attr)),
                std::format("{}: incorrect {} link", path, rel));
    }

    const auto start = footer.find("<section class=\"related-articles\">");
    require((start != footer.npos) == (related.size() != 0), path + ": unexpected recommendations");
    if (related.size() == 0)
        return;
    const auto close = footer.find("</section>", start);
    require(close != footer.npos && close < nav, path + ": recommendations should precede navigation");
    auto list = footer.substr(start, close - start);
    for (const auto href : related)
    {
        const auto at = list.find("href=\"");
        require(at != list.npos, path + ": missing recommendation");
        list.remove_prefix(at + 6);
        require(list.substr(0, list.find('"')) == href, std::format("{}: expected recommendation {}", path, href));
    }
    require(!list.contains("href=\""), path + ": extra recommendation");
}

void check_site()
{
    const ArticleSource sources[]{
        {"first.md", "+++\ndate = 2026-01-01\ntags = ['x']\n+++"},
        {"center.md", "+++\nurl = 'posts/中.html'\ndate = 2025-01-01\ntags = ['x', 'y']\ncategory = ['C']\n+++"},
        {"b.md", "+++\ntags = ['x']\ncategory = ['C']\n+++"},
        {"c.md", "+++\ntags = ['y']\ncategory = ['C']\n+++"},
        {"d.md", "+++\ntags = ['x', 'y']\n+++"},
        {"e.md", "+++\ncategory = ['C']\n+++"},
        {"last.md", "+++\ntags = ['X']\n+++"},
        {"about.md", "+++\narticle = false\ntags = ['x', 'y']\ncategory = ['C']\n+++"},
        {"draft.md", "+++\ndraft = true\ndate = 2025-06-01\ntags = ['x', 'y']\ncategory = ['C']\n+++"}
    };
    const auto formal = build_site_pages(sources);
    const auto preview = build_site_pages(sources, {.include_drafts = true});
    const auto single = build_site_pages(std::span(sources).first(1));
    require(formal && preview && single, "could not build navigation examples");

    constexpr string_view center = "./posts/%E4%B8%AD.html";
    check(*formal, "first.html", {}, center, {center, "./b.html", "./d.html"});
    check(*formal, "posts/中.html", "../first.html", "../b.html", {"../d.html", "../b.html", "../c.html"});
    check(*formal, "e.html", "./d.html", "./last.html", {center, "./b.html", "./c.html"});
    check(*formal, "last.html", "./e.html", {}, {});
    check(*preview, "posts/中.html", "../draft.html", "../b.html", {"../draft.html", "../d.html", "../b.html"});
    require(preview->html_by_path.at("posts/中.html").contains("<small>草稿</small>"), "missing recommendation draft label");
    check(*preview, "about.html", {}, {}, {});
    check(*single, "first.html", {}, {}, {});
}
}

int main()
{
    try
    {
        check_site();
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
