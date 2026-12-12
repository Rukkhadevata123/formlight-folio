#include "../site_fixture.hpp"
import formlight.folio.site_pages;

namespace
{
using namespace site_test;
using namespace formlight::folio;
using std::string_view;

struct ExpectedHead
{
    string_view language, title, description;
    string_view canonical, share_title, type, site, share_description, image;
    bool noindex = false;
};

void check_head(string_view html, const ExpectedHead& expected)
{
    const auto start = html.find("<head>");
    const auto end = html.find("</head>");
    require(start < end && end != html.npos, "missing document head");
    require(html.substr(0, start).contains(std::format("<html lang=\"{}\"", expected.language)),
            "incorrect page language");
    const auto head = html.substr(start, end - start);

    auto check = [&](string_view prefix, string_view value, string_view suffix) {
        const auto first = head.find(prefix);
        if (value.empty())
            require(first == head.npos, std::format("{}: unexpected {}", expected.title, prefix));
        else
        {
            const auto tag = std::format("{}{}{}", prefix, value, suffix);
            require(head.contains(tag) && first == head.rfind(prefix),
                    std::format("{}: expected one {} in\n{}", expected.title, tag, head));
        }
    };
    check("<meta name=\"robots\" content=\"", expected.noindex ? "noindex" : "", "\">");
    check("<title>", expected.title, "</title>");
    check("<meta name=\"description\" content=\"", expected.description, "\">");
    check("<link rel=\"canonical\" href=\"", expected.canonical, "\">");
    for (const auto& [key, value] : {std::pair{"title", expected.share_title}, {"type", expected.type},
             {"url", expected.canonical}, {"site_name", expected.site}, {"description", expected.share_description},
             {"image", expected.image}})
        check(std::format("<meta property=\"og:{}\" content=\"", key), value, "\">");
}

void check_not_found(string_view html, string_view language, string_view title, string_view mount)
{
    check_head(html, {.language = language, .title = title, .noindex = true});
    for (const auto name : {"index.html", "archives.html"})
        require(html.contains(std::format("href=\"{}{}\"", mount, name)), std::format("invalid 404 link to {}", name));
}

void check_asset_order(const fs::path& root)
{
    const auto assets = root / "static";
    fs::create_directory(root / "content");
    fs::create_directories(assets / u8"星 空");
    write_file(root / "content/post.md", "+++\nurl='docs/deep/post.html'\n+++");
    write_file(root / "theme.toml", "[assets]\nstylesheets = ['星 空/z.css', 'a.css']\n"
                                    "scripts = ['z.js', '星 空/a file.js']");
    for (const auto* path : {u8"星 空/z.css", u8"a.css", u8"custom.css", u8"z.js", u8"星 空/a file.js"})
        write_file(assets / path, "abc");

    for (const auto mount : {"/", "/blog/"})
    {
        write_file(root / "folio.toml", std::format("[site]\nurl = 'https://example.org{}'", mount));
        const auto site = build_site_output(root);
        require(site.has_value(), "could not render configured assets");
        for (const auto& [page, prefix] : {std::pair{"index.html", "./"}, {"docs/deep/post.html", "../../"}, {"404.html", mount}})
        {
            const auto& html = site->pages.html_by_path.at(page);
            auto last = html.find("assets/print.");
            const auto check_next = [&](const std::string& tag) {
                const auto pos = html.find(tag);
                require(pos != html.npos && pos > last && pos == html.rfind(tag) && pos < html.find("</head>"),
                        std::format("expected a single ordered {} in {}", tag, page));
                last = pos;
            };
            for (const auto name : {"%E6%98%9F%20%E7%A9%BA/z", "a", "custom"})
                check_next(std::format(R"(<link rel="stylesheet" href="{}{}.ba7816bf8f01cfea.css">)", prefix, name));
            check_next("assets/pagination.");
            for (const auto name : {"z", "%E6%98%9F%20%E7%A9%BA/a%20file"})
                check_next(std::format(R"(<script src="{}{}.ba7816bf8f01cfea.js" defer></script>)", prefix, name));
            if (string_view(page) == "docs/deep/post.html")
                require(html.find("assets/code-blocks.") > last && html.contains("assets/code-blocks."),
                        "article scripts must follow the global and site scripts");
        }
    }
}

void check_document_heads(const fs::path& root)
{
    const auto content = root / "content";
    fs::create_directory(content);
    write_file(content / "entry.md", "# Home");
    write_file(content / "note.md", "+++\ntitle = 'A & B'\ndescription = '\"Read\" <this>'\n"
               "url = '书/a b.html'\nshare_image = 'https://cdn.example/cover.png?a=1&b=2'\n+++\n# Body heading");
    write_file(content / "about.md", "+++\narticle = false\nurl = 'info/index.html'\n+++");
    write_file(content / "draft.md", "+++\ndraft = true\ndescription = 'Preview'\n+++");

    const auto render = [&](SiteBuildOptions options = {}) {
        auto site = build_site_output(root, options);
        require(site.has_value(), "could not render document heads");
        return std::move(site->pages.html_by_path);
    };

    auto pages = render();
    check_not_found(pages.at("404.html"), "zh-CN", "404 · 页面未找到 — Formlight Folio", "/");
    check_head(pages.at("entry.html"), {"zh-CN", "entry — Formlight Folio"});
    check_head(pages.at("书/a b.html"), {"zh-CN", "A &amp; B — Formlight Folio", "&quot;Read&quot; &lt;this&gt;"});

    pages = render({.deployment_path = "/笔 记/"});
    check_not_found(pages.at("404.html"), "zh-CN", "404 · 页面未找到 — Formlight Folio", "/%E7%AC%94%20%E8%AE%B0/");

    write_file(root / "folio.toml", "[site]\ntitle = 'News & Notes'\nlanguage = 'en-GB'\nurl = 'https://example.org/blog'\n"
               "description = 'Site summary'\nshare_image = '/img/封 面.png?v=2'\n");
    pages = render();
    check_not_found(pages.at("404.html"), "en-GB", "404 · 页面未找到 — News &amp; Notes", "/blog/");
    pages = render({.include_drafts = true});
    check_not_found(pages.at("404.html"), "en-GB", "404 · 页面未找到 — News &amp; Notes", "/");
    constexpr string_view site = "News &amp; Notes";
    constexpr string_view image = "https://example.org/blog/img/%E5%B0%81%20%E9%9D%A2.png?v=2";
    check_head(pages.at("entry.html"), {"en-GB", "entry — News &amp; Notes", {}, "https://example.org/blog/entry.html",
               "entry", "article", site, "Site summary", image});
    check_head(pages.at("info/index.html"), {"en-GB", "about — News &amp; Notes", {}, "https://example.org/blog/info/index.html",
               "about", "website", site, "Site summary", image});
    check_head(pages.at("书/a b.html"), {"en-GB", "A &amp; B — News &amp; Notes", "&quot;Read&quot; &lt;this&gt;",
               "https://example.org/blog/%E4%B9%A6/a%20b.html", "A &amp; B", "article", site,
               "&quot;Read&quot; &lt;this&gt;", "https://cdn.example/cover.png?a=1&amp;b=2"});
    check_head(pages.at("index.html"), {"en-GB", site, "Site summary", "https://example.org/blog/",
               site, "website", site, "Site summary", image});
    check_head(pages.at("draft.html"), {"en-GB", "draft — News &amp; Notes", "Preview"});

    write_file(root / "folio.toml", "[site]\nurl = 'https://example.org'\n");
    pages = render();
    check_head(pages.at("entry.html"), {"zh-CN", "entry — Formlight Folio", {}, "https://example.org/entry.html",
               "entry", "article", "Formlight Folio"});
}
}

int main()
{
    try
    {
        const TemporarySite site;
        check_document_heads(site.path);
        check_asset_order(TemporarySite{}.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
