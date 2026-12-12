#include "site_fixture.hpp"
import formlight.folio.publication;

namespace
{
using namespace formlight::folio;
using namespace site_test;

void check_asset_snapshot(const fs::path& root)
{
    const auto source = root / "static";
    const auto output = root / "public";
    fs::create_directory(root / "content");
    fs::create_directories(source / u8"样 式/nested");
    fs::create_directories(source / "scripts");
    fs::create_directory(source / "other");
    write_file(root / "theme.toml", "[assets]\nstylesheets = ['样 式/nested/main.css', 'other/main.css']\n"
                                    "scripts = ['scripts/lib.JS', 'scripts/empty.js']");
    const auto css = source / u8"样 式/nested/main.css";
    constexpr auto style = "@font-face{src:url(../font.woff2)}body{background:url(bg.svg)}";
    write_file(css, style);
    write_file(css.parent_path() / "bg.svg", "<svg/>");
    write_file(source / u8"样 式/font.woff2", "font");
    write_file(source / "other/main.css", "abc");
    write_file(source / "scripts/lib.JS", "abc");
    write_file(source / "scripts/empty.js", "");
    write_file(source / "custom.js", "never loaded");
    write_file(root / "content/post.md", "[Original](scripts/lib.JS) [Current](scripts/lib.ba7816bf8f01cfea.JS)");

    const auto site = build_site_output(root);
    require(site && site->pages.diagnostics.empty(), "both names should be valid link targets");
    const auto config = load_site_config(root);
    require(config && !build_site_pages({}, {}, *config), "the in-memory renderer cannot silently omit configured assets");
    require(site->static_files == StaticFilePaths{"custom.js", "样 式/font.woff2", "样 式/nested/bg.svg"},
            "only unlisted files should be copied from disk");
    write_file(css, "changed");
    fs::remove(source / "scripts/lib.JS");
    require(publish_site(*site, output).has_value(), "could not publish prepared assets after an edit");
    require(read_bytes(output / u8"样 式/nested/main.e6eb53cdeaff8899.css") == style &&
            read_bytes(output / u8"样 式/nested/main.css") == style, "CSS references or snapshot changed");
    require(read_bytes(output / "scripts/lib.JS") == "abc" && read_bytes(output / "scripts/lib.ba7816bf8f01cfea.JS") == "abc" &&
            read_bytes(output / "scripts/empty.e3b0c44298fc1c14.js").empty() &&
            read_bytes(output / "other/main.ba7816bf8f01cfea.css") == "abc", "incorrect script or stylesheet snapshot");
    require(!read_bytes(output / "index.html").contains("custom.js") && read_bytes(output / "custom.js") == "never loaded",
            "unlisted scripts must remain ordinary static files");
}

void check_missing_assets(const fs::path& root)
{
    const auto source = root / "static";
    fs::create_directory(root / "content");
    fs::create_directory(source);
    write_file(source / "local.js", "abc");
    fs::create_directory(source / "dir.js");
    const auto reject = [&](std::string_view name) {
        write_file(root / "theme.toml", std::format("assets.scripts = ['local.js', '{}']", name));
        const SiteFileInputs inputs{.static_files = {std::string(name)}};
        const auto result = build_site_output(root, {}, inputs);
        require(!result, "expected a missing or invalid script");
        const auto* error = std::get_if<std::string>(&result.error());
        require(error && error->contains("assets.scripts[1]") && error->contains(name),
                "missing script should identify its configuration entry and path");
    };
    reject("missing.js");
    reject("Local.js");
    reject("dir.js");
#ifndef _WIN32
    fs::create_directory(root / "outside");
    write_file(root / "outside/script.js", "outside");
    fs::create_symlink(root / "outside/script.js", source / "link.js");
    fs::create_directory_symlink(root / "outside", source / "linked");
    reject("link.js");
    reject("linked/script.js");
#endif
}

void check_pages(const fs::path& output, std::string_view stylesheet, std::string_view icon, std::string_view root)
{
    using namespace std::string_view_literals;
    for (const auto& [page, prefix] : {std::pair{"index.html", "./"sv}, {"docs/deep/post.html", "../../"sv},
                                       {"404.html", root}})
    {
        const auto html = read_bytes(output / page);
        const auto last = html.rfind("<link rel=\"stylesheet\"");
        require(last != html.npos, "missing default theme stylesheets");
        const auto custom = html.find("custom.");
        if (stylesheet.empty())
            require(custom == html.npos, std::format("{} retained the custom stylesheet", page));
        else
        {
            const auto link = std::format("<link rel=\"stylesheet\" href=\"{}{}\">", prefix, stylesheet);
            require(html.compare(last, link.size(), link) == 0 && html.find("assets/") < last,
                    std::format("{}: expected {} after the theme", page, link));
        }
        const auto icon_link = std::format("<link rel=\"icon\" type=\"image/svg+xml\" href=\"{}{}\">", prefix, icon);
        require(icon.empty() ? !html.contains("<link rel=\"icon\"") : html.contains(icon_link),
                std::format("{}: incorrect favicon", page));
    }
}

void check_republication(const fs::path& site)
{
    const auto source = site / "static";
    const auto output = site / "public";
    fs::create_directories(source / "other");
    fs::create_directory(site / "content");
    write_file(site / "folio.toml", "[site]\nurl='https://example.org/blog/'\n");
    write_file(site / "content/post.md", "+++\nurl='docs/deep/post.html'\n+++\n");
    write_file(source / "other/favicon.svg", "<svg/>");
    write_file(source / "other/custom.css", "body{}");

    auto publish = [&](bool drafts = false) {
        const auto result = publish_site(site, output, {.include_drafts = drafts});
        require(result && result->empty(), "publication failed or a linked target is missing");
    };
    publish();
    check_pages(output, {}, {}, "/blog/");
    write_file(output / "custom.unmanaged.css", "mine");

    constexpr auto empty_css = "custom.e3b0c44298fc1c14.css";
    constexpr auto abc_css = "custom.ba7816bf8f01cfea.css";
    write_file(source / "custom.css", "");
    const auto initial = build_site_output(site);
    require(initial && initial->pages.diagnostics.empty(), "could not prepare empty CSS");
    write_file(source / "custom.css", "abc");
    require(publish_site(*initial, output).has_value(), "could not publish prepared CSS");
    check_pages(output, empty_css, {}, "/blog/");
    require(read_bytes(output / empty_css).empty() && read_bytes(output / "custom.css").empty(),
            "both CSS paths must use the prepared bytes even after an edit");

    write_file(source / "favicon.svg", "<svg/>");
    write_file(source / abc_css, "occupied");
    const auto conflict = publish_site(site, output);
    require(!conflict && std::get<std::string>(conflict.error()).contains(std::string("static/") + abc_css),
            "expected fingerprint collision");
    require(fs::exists(output / empty_css) && !fs::exists(output / abc_css), "collision changed published output");
    fs::remove(source / abc_css);
    const auto post = site / "content/post.md";
    const auto body = read_bytes(post);
    write_file(post, body + std::format("[Current]({}) [Stable](custom.css) [Icon](favicon.svg)", abc_css));
    publish(true);
    check_pages(output, abc_css, "favicon.svg", "/");
    require(read_bytes(output / "custom.css") == "abc" && read_bytes(output / abc_css) == "abc" &&
            !fs::exists(output / empty_css), "CSS replacement retained stale or incorrect bytes");

    fs::remove(source / "custom.css");
    write_file(post, body);
    write_file(source / "favicon.svg", "<svg><!-- updated --></svg>");
    publish();
    check_pages(output, {}, "favicon.svg", "/blog/");
    require(!fs::exists(output / abc_css) && !fs::exists(output / "custom.css") &&
            read_bytes(output / "favicon.svg") == "<svg><!-- updated --></svg>", "resource update did not reach output");

    fs::remove(source / "favicon.svg");
    publish();
    check_pages(output, {}, {}, "/blog/");
    require(!fs::exists(output / "favicon.svg") && read_bytes(output / "custom.unmanaged.css") == "mine",
            "cleanup removed an unmanaged file or retained the deleted icon");

    write_file(source / "Custom.CSS", "abc");
    write_file(source / "Favicon.SVG", "<svg/>");
    publish();
#ifdef _WIN32
    check_pages(output, abc_css, "Favicon.SVG", "/blog/");
#else
    check_pages(output, {}, {}, "/blog/");
#endif
    require(read_bytes(output / "Custom.CSS") == "abc", "original static filename missing");

    write_file(site / "theme.toml", "assets.stylesheets = ['Custom.CSS']");
#ifdef _WIN32
    const auto duplicate = build_site_output(site);
    require(!duplicate && std::get<std::string>(duplicate.error()).contains("already loaded automatically"),
            "the automatic Windows alias cannot also be listed explicitly");
#else
    publish();
    check_pages(output, "Custom.ba7816bf8f01cfea.CSS", {}, "/blog/");
#endif
}
}

int main()
{
    try
    {
        check_republication(site_test::TemporarySite{}.path);
        check_asset_snapshot(site_test::TemporarySite{}.path);
        check_missing_assets(site_test::TemporarySite{}.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
