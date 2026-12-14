#include "../site_fixture.hpp"
import formlight.folio.publication;

namespace
{
using namespace site_test;
using namespace formlight::folio;

void check_page(std::string_view html, std::initializer_list<std::string_view> cards,
                std::string_view previous, std::string_view next)
{
    require(html.contains(R"(<body data-folio-page="home">)") && html.contains(R"(data-folio="feed")") &&
            html.contains("data-home-feed") && html.contains("data-page-content data-page="),
            "home and feed hooks must coexist with pagination");
    require(html.contains("data-pagination-status") == (!previous.empty() || !next.empty()),
            "only paginated listings need a live status");
    std::string_view rest = html;
    constexpr std::string_view link = "<h3><a href=\"";
    for (auto href : cards)
    {
        const auto card = rest.find(R"(data-folio="card")");
        const auto at = rest.find(link);
        require(at != rest.npos && card < at, "missing article card or styling hook");
        rest.remove_prefix(at + link.size());
        require(rest.substr(0, rest.find('"')) == href, std::format("expected article card linking to {}", href));
    }
    require(!rest.contains(link) && !rest.contains(R"(data-folio="card")"), "unexpected article on this page");
    for (const auto& [rel, href] : {std::pair{"prev", previous}, {"next", next}})
    {
        const auto attr = std::format("rel=\"{}\"", rel);
        require(href.empty() ? !html.contains(attr) : html.contains(std::format("href=\"{}#rf-articles\" {}", href, attr)),
                std::format("incorrect {} link, expected '{}'", rel, href));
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
    const auto initial = build_site_output(root);
    require(initial.has_value(), "empty listing failed");
    const auto& empty = initial->pages.html_by_path.at("index.html");
    check_page(empty, {}, {}, {});
    require(!empty.contains(R"(data-folio="hero")") && !empty.contains(R"(data-folio="sidebar")"),
            "absent home components must not emit styling hooks");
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
    const auto site = build_site_output(root);
    require(site && site->pages.diagnostics.empty(), "article link to the generated listing did not resolve");
    const auto& pages = site->pages.html_by_path;
    const auto& first = pages.at("index.html");
    const auto& middle = pages.at("page/2.html");
    check_page(first, {"./%E4%B9%A6/a%20b.html", "./abc.html"}, {}, "./page/2.html");
    check_page(middle, {"../old.html", "../a.html"}, "../index.html", "./3.html");
    check_page(pages.at("page/3.html"), {"../z.html"}, "./2.html", {});
    for (const auto* name : {"header", "hero", "sidebar", "profile", "footer"})
    {
        const auto hook = std::format(R"(data-folio="{}")", name);
        require(first.contains(hook) && middle.contains(hook), "missing home component " + hook);
    }
    for (auto text : {"★ 精选", "开发", "#C++", "&lt;A &amp; B&gt;", "A &amp; B</p>", "1 min", "is-compact",
                      "is-featured", "datetime=\"2025-02-01\"", "<svg width=\"13\""})
        require(first.contains(text), std::format("missing card detail: {}", text));
    for (auto text : {"hero hero-compact hero-tonal", "<h1 id=\"rf-hero-title\">Formlight Folio</h1>", "src=\"../media/site%20mark.svg\"",
                      "<h2>Ink &amp; Paper</h2>", "../%E4%B9%A6/a%20b.html?q=1#part", "aria-label=\"精选文章\"",
                      "未分类 <span class=\"count\">4</span>"})
        require(middle.contains(text), std::format("missing paginated home detail: {}", text));
    require(!middle.contains("hero-background") && !middle.contains("profile-bio"), "unexpected optional home fields");
    require(middle.contains("<title>Formlight Folio — 第 2 页</title>") &&
            middle.contains("href=\"https://example.org/blog/page/2.html\""), "incorrect paginated document head");
    require(middle.contains(R"(class="hero-cta" href="#rf-articles">向下阅读 ↓</a>)") &&
            middle.contains(R"(id="rf-articles-title">最新文章</h2>)"), "default home labels changed");

    require(publish_site(root, output, {.include_drafts = true}).has_value(), "draft preview failed");
    const auto preview = read_bytes(output / "index.html");
    check_page(preview, {"./draft.html", "./%E4%B9%A6/a%20b.html"}, {}, "./page/2.html");
    require(preview.contains("draft-badge"), "missing draft badge");
    write_file(root / "folio.toml", "[site]\npage_size = 5\n");
    require(publish_site(root, output).has_value(), "single-page republication failed");
    check_page(read_bytes(output / "index.html"), {"./%E4%B9%A6/a%20b.html", "./abc.html", "./old.html", "./a.html", "./z.html"}, {}, {});
    require(!fs::exists(output / "page/2.html") && !fs::exists(output / "page/3.html"), "stale pagination files survived");
}

std::string_view sidebar_categories(std::string_view html)
{
    const auto start = html.find(R"(<ul class="side-cat-chips">)");
    const auto end = html.find("</ul>", start);
    require(start != html.npos && end != html.npos, "missing home category list");
    return html.substr(start, end - start);
}

void check_sidebar_categories(const fs::path&)
{
    const ArticleSource sources[]{
        {"a.md", "# No category"},
        {"b.md", "+++\ncategory = ['开发', 'A & B', '未分类']\n+++"},
        {"c.md", "+++\ncategory = ['开发', '开发']\n+++"},
        {"d.md", "+++\ndraft = true\ncategory = ['开发', '隐']\n+++"}
    };
    SiteConfig site;
    site.page_size = 1;
    constexpr auto uncategorized = R"(<span class="side-cat-static">未分类 <span class="count">1</span></span>)";
    const auto plain = build_site_pages(std::span{sources}.first(1), {}, site);
    require(plain && !plain->html_by_path.contains("categories.html"), "empty category index generated");
    const auto& home = plain->html_by_path.at("index.html");
    require(sidebar_categories(home).contains(uncategorized) && !home.contains("categories.html"),
            "uncategorized articles must not link to a missing archive");

    for (bool preview : {false, true})
    {
        const auto pages = build_site_pages(sources, {.include_drafts = preview}, site);
        require(pages && pages->diagnostics.empty(), "could not build category links");
        const auto& archive = pages->html_by_path.at("categories.html");
        for (const auto& [path, prefix] : {std::pair{"index.html", "./"}, {"page/2.html", "../"}})
        {
            const auto list = sidebar_categories(pages->html_by_path.at(path));
            const auto check = [&](std::string_view id, std::string_view label, int count) {
                const auto link = std::format(R"(<a href="{}categories.html#{}">{} <span class="count">{}</span></a>)",
                                              prefix, id, label, count);
                require(list.contains(link), std::format("missing sidebar link on {}: {}", path, link));
                require(archive.contains(std::format(R"(id="{}">{} <span class="count">{} 篇</span>)", id, label, count)),
                        "sidebar count or anchor differs from category heading");
            };
            check("category-4120262042", "A &amp; B", 1);
            check("category-e5bc80e58f91", "开发", preview ? 3 : 2);
            check("category-e69caae58886e7b1bb", "未分类", 1);
            require(list.contains(uncategorized), "an explicit category captured the uncategorized count");
            if (preview)
                check("category-e99a90", "隐", 1);
            else
                require(!list.contains("隐"), "draft-only category leaked into the public sidebar");
        }
    }
}

void check_presets(const fs::path& root)
{
    fs::create_directory(root / "content");
    write_file(root / "folio.toml", "[site]\npage_size = 1\nurl = 'https://example.org/book/'");
    write_file(root / "content/getting-started.md", "+++\nurl = 'guide/start here.html'\nstar = true\n+++\n# Start\n\n## One\n\n## Two");
    write_file(root / "content/second.md", "# Two");
    write_file(root / "theme.toml", "[feed]\ntitle = 'A & B'");
    const auto plain = build_site_output(root);
    require(plain && plain->pages.html_by_path.at("index.html").contains("A &amp; B</h2>") &&
            !plain->pages.html_by_path.at("index.html").contains("hero-cta"), "feed title should be independent of hero");

    for (std::string_view preset : {"blog", "docs", "minimal"})
    {
        const auto theme = std::format("layout.preset = '{}'\n", preset) + R"(
[hero]
button = {text = '快速入门 <&>', link = 'getting-started.md?a=1&b=2#one'}
[feed]
title = '使用指南 <&>'
[profile]
name = 'Project'
avatar = 'site mark.svg'
links = [{text='Start', link='getting-started.md?a=1&b=2#two'}]
)";
        write_file(root / "theme.toml", theme);
        const auto site = build_site_output(root);
        require(site.has_value(), "could not render home preset");
        const auto& pages = site->pages.html_by_path;
        write_file(root / "theme.toml", "layout.profile_position = 'intro'\n" + theme);
        const auto intro = build_site_output(root);
        require(intro.has_value(), "could not move the profile to the intro");
        const auto& moved = intro->pages.html_by_path;
        constexpr std::string_view profile = R"(data-folio="profile")";
        for (std::string_view path : {"index.html", "page/2.html"})
        {
            const auto& html = pages.at(std::string(path));
            const auto prefix = path == "index.html" ? "./" : "../";
            const auto canonical = path == "index.html" ? "" : path;
            require(html.contains(std::format(R"(class="hero-cta" href="{}guide/start%20here.html?a=1&amp;b=2#one">快速入门 &lt;&amp;&gt;</a>)", prefix)),
                    "hero button did not follow the output route");
            require(html.contains(R"(id="rf-articles-title">使用指南 &lt;&amp;&gt;</h2>)") &&
                    html.contains(R"(aria-labelledby="rf-articles-title")") && html.contains(R"(id="rf-articles")") &&
                    html.contains("#rf-articles\" rel=") && html.contains("data-page-content"), "incorrect feed labels or pagination");
            require(html.contains(std::format(R"(rel="canonical" href="https://example.org/book/{}")", canonical)) &&
                    html.contains(R"(property="og:title")"), "incorrect home metadata");
            require(html.contains("guide-index") == (preset == "docs") && html.contains("feed-cards") == (preset == "docs") &&
                    html.contains("reading-list") == (preset == "minimal") &&
                    html.contains("home-sidebar") == (preset != "minimal"), "wrong preset or default sidebar");
            require((html.find("browse-links") > html.find("data-home-feed")) == (preset == "minimal"),
                    "archive navigation in the wrong place");
            require(html.contains(profile) == (preset != "minimal") && !html.contains("home-intro") &&
                    (preset == "minimal" || html.find("home-sidebar") < html.find(profile)),
                    "the default profile must follow sidebar visibility and position");

            const auto& page = moved.at(std::string(path));
            const auto at = page.find(profile);
            require(page.find("hero-cta") < at && at < page.find(R"(id="rf-articles")") && at == page.rfind(profile),
                    "expected one profile between the hero and feed");
            require(page.contains(std::format(R"(src="{}site%20mark.svg")", prefix)) &&
                    page.contains(std::format(R"(href="{}guide/start%20here.html?a=1&amp;b=2#two">Start</a>)", prefix)),
                    "intro profile links must be relative to the current page");
            require(page.contains(R"(data-folio="sidebar")") == (preset != "minimal") &&
                    page.contains(R"(aria-label="精选文章")") == (preset != "minimal") &&
                    page.contains(R"(aria-label="文章分类")") == (preset != "minimal") &&
                    page.find("data-home-feed") < page.find("home-sidebar"), "moving the profile changed other panels");
        }
        const auto& guide = pages.at("guide/start here.html");
        require(guide == moved.at("guide/start here.html"), "home profile placement changed the article");
        require(guide.contains("mobile-sidebar") == (preset != "minimal") &&
                guide.contains("mobile-toc") == (preset != "minimal"), "wrong article rails for preset");
    }
}
}

int main()
{
    return site_test::run_site_tests({check_listing, check_presets, check_sidebar_categories});
}
