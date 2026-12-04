#include "site_fixture.hpp"
import formlight.folio.publication;

namespace
{
using namespace formlight::folio;
using namespace site_test;

void check_publication(const fs::path& root)
{
    const auto output = root / "public";
    fs::create_directory(root / "content");
    write_file(root / "folio.toml", "[site]\nurl='https://example.org/blog/'\ntitle='A & B'\npage_size=1");
    write_file(root / "theme.toml", "footer='Notes & news'");
    write_file(root / "content/note.md", "+++\nurl='posts/a b.html'\ndate=2024-02-29\nupdated=2025-01-01\n"
               "description='Use <b> & read'\n+++\n[RSS](feed.xml) [Sitemap](sitemap.xml)");
    write_file(root / "content/about.md", "+++\narticle=false\nupdated=2023-07-01\n+++");
    write_file(root / "content/undated.md", "# Other");
    write_file(root / "content/draft.md", "+++\ndraft=true\n+++");

    const auto result = publish_site(root, output);
    require(result && result->empty(), "XML publication or link check failed");
    const auto feed = read_bytes(output / "feed.xml");
    require(feed.contains("<pubDate>Thu, 29 Feb 2024 00:00:00 GMT</pubDate>") &&
            feed.contains("<guid isPermaLink=\"true\">https://example.org/blog/posts/a%20b.html</guid>") &&
            feed.contains("Use &amp;lt;b&amp;gt; &amp;amp; read"), "incorrect RSS item");
    require(!feed.contains("about.html") && !feed.contains("draft.html") &&
            feed.find("posts/a%20b.html") < feed.find("undated.html"), "incorrect feed selection or order");
    const auto sitemap = read_bytes(output / "sitemap.xml");
    for (auto text : {"about.html", "posts/a%20b.html", "/blog/page/2.html", "/blog/archives.html",
                      "<lastmod>2025-01-01</lastmod>", "<lastmod>2023-07-01</lastmod>"})
        require(sitemap.contains(text), std::format("sitemap missing {}", text));
    require(!sitemap.contains("draft.html") && !sitemap.contains("404.html"), "unexpected sitemap entry");
    const auto article = read_bytes(output / "posts/a b.html");
    require(article.contains("href=\"../feed.xml\">RSS 订阅") && article.contains("Notes &amp; news") &&
            article.contains("title=\"RSS\" href=\"https://example.org/blog/feed.xml\""), "missing subscription links");
    require(read_bytes(output / "404.html").contains("href=\"/blog/feed.xml\">RSS 订阅"), "incorrect 404 subscription link");

    fs::create_directory(root / "static");
    for (const auto name : {"feed.xml", "sitemap.xml"})
    {
        write_file(root / "static" / name, "mine");
        auto conflict = publish_site(root, output);
        require(!conflict && std::get<std::string>(conflict.error()).contains(std::string("static/") + name),
                "expected static XML conflict");
        fs::remove(root / "static" / name);
    }
    require(read_bytes(output / "feed.xml") == feed, "failed publication overwrote the feed");
    require(publish_site(root, output, {.include_drafts = true}).has_value(), "preview failed");
    require(!fs::exists(output / "feed.xml") && !fs::exists(output / "sitemap.xml") &&
            !read_bytes(output / "draft.html").contains("application/rss+xml"), "preview retained subscription outputs");
    write_file(root / "folio.toml", "");
    require(publish_site(root, output).has_value() && !fs::exists(output / "feed.xml") &&
            !read_bytes(output / "index.html").contains("RSS 订阅"), "missing site URL should omit syndication");
}

void check_limits()
{
    SiteConfig site;
    site.url = "https://example.org/";
    const auto empty = build_site_pages({}, {}, site);
    require(empty && empty->xml_by_path.at("sitemap.xml").contains("<loc>https://example.org/</loc>") &&
            !empty->xml_by_path.at("feed.xml").contains("<item>"), "expected an empty feed and the homepage sitemap");
    std::vector<ArticleSource> articles;
    for (int i = 1; i <= 21; ++i)
        articles.push_back({std::format("n{:02}.md", i), std::format("+++\ndate=2025-01-{:02}\n+++", i)});
    const auto pages = build_site_pages(articles, {}, site);
    require(pages.has_value(), "could not build capped feed");
    const auto& feed = pages->xml_by_path.at("feed.xml");
    require(!feed.contains("n01.html") && feed.contains("n02.html") && feed.find("n21.html") < feed.find("n02.html"),
            "expected newest 20 articles");
    site.title = "invalid\x01";
    const auto bad_text = build_site_pages({}, {}, site);
    require(!bad_text && std::get<std::string>(bad_text.error()).contains("XML text"), "invalid XML character accepted");
    site.title = "Site";
    site.url = "https://example.org/" + std::string(2048, 'x') + "/";
    const auto invalid = build_site_pages({}, {}, site);
    require(!invalid && std::get<std::string>(invalid.error()).contains("2048"), "expected sitemap URL length error");
}
}

int main()
{
    try
    {
        check_publication(TemporarySite{}.path);
        check_limits();
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
