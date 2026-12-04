#include "site_fixture.hpp"

import formlight.folio.site_pages;

namespace
{
using namespace formlight::folio;
using namespace site_test;

void expect_conflict(const std::expected<SitePages, SitePageError>& result,
                     std::string_view article, std::string_view asset, std::string_view output)
{
    require(!result, std::format("expected {} and {} to conflict at {}", article, asset, output));
    const auto* message = std::get_if<std::string>(&result.error());
    require(message && message->contains(article) && message->contains(asset) &&
            message->contains(std::format("'{}'", output)), "expected both source paths and the disputed output path");
}

void check_conflicts(const fs::path& root)
{
    const auto content = root / "content";
    const auto assets = root / "static";
    fs::create_directories(content / "notes");
    fs::create_directory(assets);
    write_file(content / "about.md", "# About");
    write_file(assets / "about.html", "Static page");
    expect_conflict(build_site_pages_from_site(root), "content/about.md", "static/about.html", "about.html");

    write_file(content / "about.md", "+++\ndraft = true\n+++");
    require(build_site_pages_from_site(root).has_value(), "an excluded draft must leave the static page available");
    expect_conflict(build_site_pages_from_site(root, {.include_drafts = true}),
                    "content/about.md", "static/about.html", "about.html");

    const auto article = content / "notes" / "guide.md";
    write_file(article, "+++\nurl = 'about.html/chapter/one.html'\n+++");
    expect_conflict(build_site_pages_from_site(root), "content/notes/guide.md", "static/about.html", "about.html");

    fs::create_directories(assets / "manual.html" / "img");
    write_file(assets / "manual.html" / "img" / "cover.png", "cover");
    write_file(article, "+++\nurl = 'manual.html'\n+++");
    expect_conflict(build_site_pages_from_site(root), "content/notes/guide.md",
                    "static/manual.html/img/cover.png", "manual.html");

    write_file(article, "+++\nurl = 'manual.html/intro.html'\n+++");
    require(build_site_pages_from_site(root).has_value(), "articles and static files can share a parent directory");

    write_file(article, "+++\nurl = 'ABOUT.html'\n+++");
    const auto case_only = build_site_pages_from_site(root);
#ifdef _WIN32
    expect_conflict(case_only, "content/notes/guide.md", "static/about.html", "ABOUT.html");
#else
    require(case_only.has_value(), "case-distinct output files should coexist on Linux");
#endif
    write_file(article, "+++\nurl = 'index.html'\n+++");
    expect_conflict(build_site_pages_from_site(root), "content/notes/guide.md", "generated listing", "index.html");
    write_file(article, "+++\nurl = 'archives.html'\n+++");
    expect_conflict(build_site_pages_from_site(root), "content/notes/guide.md", "generated listing", "archives.html");
    write_file(article, "# Guide");
    write_file(root / "folio.toml", "[site]\npage_size = 1\n");
    write_file(content / "second.md", "# Second");
    fs::create_directory(assets / "page");
    write_file(assets / "page" / "2.html", "user page");
    expect_conflict(build_site_pages_from_site(root), "static/page/2.html", "generated listing", "page/2.html");

}
}

int main()
{
    try
    {
        const site_test::TemporarySite site;
        check_conflicts(site.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
