#include "site_fixture.hpp"

import formlight.folio.publication;

namespace
{
using namespace formlight::folio;
using namespace site_test;

void expect_conflict(const std::expected<SiteOutput, SitePageError>& result,
                     std::string_view article, std::string_view asset, std::string_view output)
{
    require(!result, std::format("expected {} and {} to conflict at {}", article, asset, output));
    const auto* message = std::get_if<std::string>(&result.error());
    require(message && message->contains(article) && message->contains(asset) &&
            message->contains(std::format("'{}'", output)), "expected both source paths and the disputed output path");
}

void check_not_found_conflicts(const fs::path& root)
{
    const auto output = root / "public";
    fs::create_directory(root / "content");
    fs::create_directory(root / "static");
    require(publish_site(root, output).has_value(), "empty site publication failed");
    const auto original = read_bytes(output / "404.html");
    const auto manifest = read_bytes(root / ".public.folio-manifest.json");

    for (const auto source : {"content/404.md", "static/404.html"})
    {
        write_file(root / source, "user page");
        const auto result = publish_site(root, output);
        require(!result, "expected the 404 path to be reserved");
        const auto* error = std::get_if<std::string>(&result.error());
        require(error && error->contains(source) && error->contains("generated page 404.html"),
                "404 conflict should identify both owners");
        require(read_bytes(output / "404.html") == original && read_bytes(root / ".public.folio-manifest.json") == manifest,
                "404 conflict changed the previous publication");
        fs::remove(root / source);
    }
}

void check_asset_conflicts(const fs::path& root)
{
    fs::create_directory(root / "content");
    fs::create_directories(root / "static/ui");
    write_file(root / "theme.toml", "[assets]\nstylesheets = ['ui/site.css']\nscripts = ['ui/site.js']");
    write_file(root / "static/ui/site.css", "abc");
    write_file(root / "static/ui/site.js", "abc");
    for (const auto ext : {"css", "js"})
    {
        const auto name = std::format("ui/site.ba7816bf8f01cfea.{}", ext);
        const auto conflict = root / "static" / name;
        write_file(conflict, "occupied");
        expect_conflict(build_site_output(root), "static/" + name, "generated page", name);
        fs::remove(conflict);
        fs::create_directory(conflict);
        write_file(conflict / "child", "occupied");
        expect_conflict(build_site_output(root), "static/" + name + "/child", "generated page", name);
        fs::remove(conflict / "child");
        fs::remove(conflict);
    }
}

void check_conflicts(const fs::path& root)
{
    const auto content = root / "content";
    const auto assets = root / "static";
    fs::create_directories(content / "notes");
    fs::create_directory(assets);
    write_file(content / "about.md", "# About");
    write_file(assets / "about.html", "Static page");
    expect_conflict(build_site_output(root), "content/about.md", "static/about.html", "about.html");

    write_file(content / "about.md", "+++\ndraft = true\n+++");
    require(build_site_output(root).has_value(), "an excluded draft must leave the static page available");
    expect_conflict(build_site_output(root, {.include_drafts = true}),
                    "content/about.md", "static/about.html", "about.html");

    const auto article = content / "notes" / "guide.md";
    write_file(article, "+++\nurl = 'about.html/chapter/one.html'\n+++");
    expect_conflict(build_site_output(root), "content/notes/guide.md", "static/about.html", "about.html");

    fs::create_directories(assets / "manual.html" / "img");
    write_file(assets / "manual.html" / "img" / "cover.png", "cover");
    write_file(article, "+++\nurl = 'manual.html'\n+++");
    expect_conflict(build_site_output(root), "content/notes/guide.md",
                    "static/manual.html/img/cover.png", "manual.html");

    write_file(article, "+++\nurl = 'manual.html/intro.html'\n+++");
    require(build_site_output(root).has_value(), "articles and static files can share a parent directory");

    write_file(article, "+++\nurl = 'ABOUT.html'\n+++");
    const auto case_only = build_site_output(root);
#ifdef _WIN32
    expect_conflict(case_only, "content/notes/guide.md", "static/about.html", "ABOUT.html");
#else
    require(case_only.has_value(), "case-distinct output files should coexist on Linux");
#endif
    write_file(article, "+++\nurl = 'index.html'\n+++");
    expect_conflict(build_site_output(root), "content/notes/guide.md", "generated page", "index.html");
    write_file(article, "+++\nurl = 'archives.html'\n+++");
    expect_conflict(build_site_output(root), "content/notes/guide.md", "generated page", "archives.html");
    write_file(article, "# Guide");
    write_file(root / "folio.toml", "[site]\npage_size = 1\n");
    write_file(content / "second.md", "# Second");
    fs::create_directory(assets / "page");
    write_file(assets / "page" / "2.html", "user page");
    expect_conflict(build_site_output(root), "static/page/2.html", "generated page", "page/2.html");

}
}

int main()
{
    try
    {
        const site_test::TemporarySite site;
        check_conflicts(site.path);
        check_not_found_conflicts(site_test::TemporarySite{}.path);
        check_asset_conflicts(site_test::TemporarySite{}.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
