#include "site_fixture.hpp"
import formlight.folio.publication;

namespace
{
using namespace site_test;
using namespace formlight::folio;

void check_page(const fs::path& path, std::initializer_list<std::string_view> cards,
                std::string_view previous, std::string_view next)
{
    const auto html = read_bytes(path);
    std::string_view rest = html;
    constexpr std::string_view link = "<h3><a href=\"";
    for (auto href : cards)
    {
        const auto at = rest.find(link);
        require(at != rest.npos, "missing article card");
        rest.remove_prefix(at + link.size());
        require(rest.substr(0, rest.find('"')) == href, std::format("expected {} in {}", href, path.string()));
    }
    require(!rest.contains(link), "unexpected article on this page");
    for (const auto& [rel, href] : {std::pair{"prev", previous}, {"next", next}})
    {
        const auto attr = std::format("rel=\"{}\"", rel);
        require(href.empty() ? !html.contains(attr) : html.contains(std::format("href=\"{}#rf-articles\" {}", href, attr)),
                std::format("incorrect {} link on {}", rel, path.string()));
    }
}

void check_listing(const fs::path& root)
{
    const auto content = root / "content";
    const auto output = root / "public";
    fs::create_directory(content);
    write_file(root / "folio.toml", "[site]\npage_size = 2\nurl = 'https://example.org/blog/'\n");
    write_file(content / "about.md", "+++\narticle = false\n+++");
    write_file(content / "draft.md", "+++\ndraft = true\ndate = 2026-01-01\n+++");
    require(publish_site(root, output).has_value(), "empty listing failed");
    check_page(output / "index.html", {}, {}, {});
    const auto empty = read_bytes(output / "index.html");
    require(empty.contains("还没有文章。") && empty.contains("home-grid without-profile") &&
            empty.contains("page-heading") && !empty.contains("home-sidebar"), "incorrect unconfigured home layout");

    write_file(content / "latest.md", "+++\nurl = '书/a b.html'\ndate = 2025-02-01\nstar = true\ntitle = '<A & B>'\n"
               "description = 'A & B'\ncategory = ['开发']\ntags = ['C++']\n+++");
    write_file(content / "same-date.md", "+++\nurl = 'abc.html'\ndate = 2025-02-01\n+++");
    write_file(content / "old.md", "+++\ndate = 2025-01-01\n+++");
    write_file(content / "a.md", "[List](page/2.html#rf-articles)");
    write_file(content / "z.md", "# Undated");
    write_file(root / "theme.toml", R"(
[hero]
image = 'media/site mark.svg'
[profile]
name = 'Ink & Paper'
links = [{ text = 'Read', link = 'latest.md?q=1#part' }]
)");
    const auto published = publish_site(root, output);
    require(published && published->empty(), "article link to the generated listing did not resolve");
    check_page(output / "index.html", {"./%E4%B9%A6/a%20b.html", "./abc.html"}, {}, "./page/2.html");
    check_page(output / "page/2.html", {"../old.html", "../a.html"}, "../index.html", "./3.html");
    check_page(output / "page/3.html", {"../z.html"}, "./2.html", {});
    const auto first = read_bytes(output / "index.html");
    for (auto text : {"★ 精选", "开发", "#C++", "&lt;A &amp; B&gt;", "A &amp; B</p>", "1 min", "is-compact",
                      "is-featured", "datetime=\"2025-02-01\"", "<svg width=\"13\""})
        require(first.contains(text), std::format("missing card detail: {}", text));
    const auto middle = read_bytes(output / "page/2.html");
    for (auto text : {"hero hero-compact hero-tonal", "<h1>Formlight Folio</h1>", "src=\"../media/site%20mark.svg\"",
                      "<h2>Ink &amp; Paper</h2>", "../%E4%B9%A6/a%20b.html?q=1#part", "aria-label=\"精选文章\"",
                      "未分类 <span class=\"count\">4</span>"})
        require(middle.contains(text), std::format("missing paginated home detail: {}", text));
    require(!middle.contains("hero-background") && !middle.contains("profile-bio"), "unexpected optional home fields");
    require(middle.contains("<title>Formlight Folio — 第 2 页</title>") &&
            middle.contains("href=\"https://example.org/blog/page/2.html\""), "incorrect paginated document head");

    require(publish_site(root, output, {.include_drafts = true}).has_value(), "draft preview failed");
    check_page(output / "index.html", {"./draft.html", "./%E4%B9%A6/a%20b.html"}, {}, "./page/2.html");
    require(read_bytes(output / "index.html").contains("draft-badge"), "missing draft badge");
    write_file(root / "folio.toml", "[site]\npage_size = 5\n");
    require(publish_site(root, output).has_value(), "single-page republication failed");
    check_page(output / "index.html", {"./%E4%B9%A6/a%20b.html", "./abc.html", "./old.html", "./a.html", "./z.html"}, {}, {});
    require(!fs::exists(output / "page/2.html") && !fs::exists(output / "page/3.html"), "stale pagination files survived");
}
}

int main()
{
    try
    {
        const TemporarySite site;
        check_listing(site.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
