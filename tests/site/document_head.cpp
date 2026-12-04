#include "site_fixture.hpp"
import formlight.folio.publication;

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

void check_head(const fs::path& path, const ExpectedHead& expected)
{
    const auto html = read_bytes(path);
    const auto start = html.find("<head>");
    const auto end = html.find("</head>");
    require(start < end && end != html.npos, "missing document head");
    require(string_view(html).substr(0, start).contains(std::format("<html lang=\"{}\"", expected.language)),
            "incorrect page language");
    const auto head = string_view(html).substr(start, end - start);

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

void check_not_found(const fs::path& output, string_view language, string_view title, string_view mount)
{
    const auto file = output / "404.html";
    check_head(file, {.language = language, .title = title, .noindex = true});
    const auto html = read_bytes(file);
    for (const auto name : {"index.html", "archives.html"})
        require(html.contains(std::format("href=\"{}{}\"", mount, name)), std::format("invalid 404 link to {}", name));
}

void check_published_heads(const fs::path& root)
{
    const auto content = root / "content";
    const auto output = root / "public";
    fs::create_directory(content);
    write_file(content / "entry.md", "# Home");
    write_file(content / "note.md", "+++\ntitle = 'A & B'\ndescription = '\"Read\" <this>'\n"
               "url = '书/a b.html'\nshare_image = 'https://cdn.example/cover.png?a=1&b=2'\n+++\n# Body heading");
    write_file(content / "about.md", "+++\narticle = false\nurl = 'info/index.html'\n+++");
    write_file(content / "draft.md", "+++\ndraft = true\ndescription = 'Preview'\n+++");

    require(publish_site(root, output).has_value(), "default publication failed");
    check_not_found(output, "zh-CN", "404 · 页面未找到 — Formlight Folio", "/");
    check_head(output / "entry.html", {"zh-CN", "entry — Formlight Folio"});
    check_head(output / u8"书/a b.html", {"zh-CN", "A &amp; B — Formlight Folio", "&quot;Read&quot; &lt;this&gt;"});

    require(publish_site(root, output, {.deployment_path = "/笔 记/"}).has_value(), "mounted publication failed");
    check_not_found(output, "zh-CN", "404 · 页面未找到 — Formlight Folio", "/%E7%AC%94%20%E8%AE%B0/");

    write_file(root / "folio.toml", "[site]\ntitle = 'News & Notes'\nlanguage = 'en-GB'\nurl = 'https://example.org/blog'\n"
               "description = 'Site summary'\nshare_image = '/img/封 面.png?v=2'\n");
    require(publish_site(root, output).has_value(), "subpath publication failed");
    check_not_found(output, "en-GB", "404 · 页面未找到 — News &amp; Notes", "/blog/");
    require(publish_site(root, output, {.include_drafts = true}).has_value(), "configured preview failed");
    check_not_found(output, "en-GB", "404 · 页面未找到 — News &amp; Notes", "/");
    constexpr string_view site = "News &amp; Notes";
    constexpr string_view image = "https://example.org/blog/img/%E5%B0%81%20%E9%9D%A2.png?v=2";
    check_head(output / "entry.html", {"en-GB", "entry — News &amp; Notes", {}, "https://example.org/blog/entry.html",
               "entry", "article", site, "Site summary", image});
    check_head(output / "info/index.html", {"en-GB", "about — News &amp; Notes", {}, "https://example.org/blog/info/index.html",
               "about", "website", site, "Site summary", image});
    check_head(output / u8"书/a b.html", {"en-GB", "A &amp; B — News &amp; Notes", "&quot;Read&quot; &lt;this&gt;",
               "https://example.org/blog/%E4%B9%A6/a%20b.html", "A &amp; B", "article", site,
               "&quot;Read&quot; &lt;this&gt;", "https://cdn.example/cover.png?a=1&amp;b=2"});
    check_head(output / "index.html", {"en-GB", site, "Site summary", "https://example.org/blog/",
               site, "website", site, "Site summary", image});
    check_head(output / "draft.html", {"en-GB", "draft — News &amp; Notes", "Preview"});

    write_file(root / "folio.toml", "[site]\nurl = 'https://example.org'\n");
    require(publish_site(root, output).has_value(), "publication without sharing defaults failed");
    check_head(output / "entry.html", {"zh-CN", "entry — Formlight Folio", {}, "https://example.org/entry.html",
               "entry", "article", "Formlight Folio"});
}
}

int main()
{
    try
    {
        const TemporarySite site;
        check_published_heads(site.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
