#include "../site_fixture.hpp"

import formlight.folio.publication;

namespace
{
using namespace site_test;
using namespace formlight::folio;
using namespace std::string_view_literals;

void check_publication(const fs::path& root)
{
    const auto content = root / "content";
    const auto assets = root / "static";
    fs::create_directories(content / "notes");
    fs::create_directories(assets / "images");
    const auto gif = "GIF89a\x01\0\x01\0\x80\0\0\0\0\0\xff\xff\xff"
                     "\x2c\0\0\0\0\x01\0\x01\0\0\x02\x02\x44\x01\0\x3b"sv;
    write_file(assets / "images" / "pixel.gif", gif);
    write_file(assets / u8"空附件", "");
    write_file(content / "notes" / "picture.md",
               "+++\nurl = '手册/deep/page.html'\n+++\n# Picture\n\n![Pixel](../images/pixel.gif)\n");
    write_file(content / "entry.md", "[Picture](notes/picture.md) [Broken](missing.md)\n");
    write_file(content / "draft.md", "+++\ndraft = true\ndate = 2025-06-01\n+++\n# Draft");
    write_file(content / "about.md", "+++\ndraft = true\narticle = false\n+++\n# Draft page");

    const auto expected = build_site_output(root);
    require(expected && expected->pages.diagnostics.size() == 1, "expected one broken link in the source site");
    const auto output = root / "public";
    fs::create_directory(output);
    for (const auto& directory : {output, root / "second"})
    {
        const auto published = publish_site(root, directory);
        require(published && published->size() == 1 && published->front().format() == expected->pages.diagnostics.front().format(),
                "publishing should return the original link warning");
        for (const auto& [path, html] : expected->pages.html_by_path)
            require(read_bytes(directory / std::u8string(path.begin(), path.end())) == html, "published HTML bytes changed");

        const auto page = directory / u8"手册/deep/page.html";
        const auto html = read_bytes(page);
        const std::string_view marker = "<img src=\"";
        const auto start = html.find(marker);
        require(start != html.npos, "article image is missing");
        const auto value_start = start + marker.size();
        const auto src = html.substr(value_start, html.find('"', value_start) - value_start);
        require(src == "../../images/pixel.gif", "expected an image URL relative to the published article");
        require(read_bytes(page.parent_path() / src) == gif, "following the rendered src should return the original GIF bytes");
        require(fs::file_size(directory / u8"空附件") == 0, "expected an empty attachment");
        require(!fs::exists(directory / "draft.html") && !fs::exists(directory / "about.html"),
                "formal publication included a draft");
    }

    const auto preview = root / "preview";
    require(publish_site(root, preview, {.include_drafts = true}).has_value(), "draft preview failed");
    for (const auto name : {"draft.html", "about.html"})
        require(read_bytes(preview / name).contains("draft-badge"), std::format("missing draft badge in {}", name));
    const auto live = read_bytes(preview / "entry.html");
    const auto formal = read_bytes(output / "entry.html");
    const auto article = [](std::string_view html) {
        const auto start = html.find(R"(<article data-folio="article">)");
        const auto end = html.find("</article>", start);
        require(end != html.npos, "missing published article");
        return html.substr(start, end - start);
    };
    require(!live.contains("draft-badge") && article(live) == article(formal),
            "article content changed between preview and formal output");
    require(live.contains("sidebar-draft") && !formal.contains("sidebar-draft"),
            "only the preview sidebar should include draft articles");
}

void check_destinations(const fs::path& root)
{
    fs::create_directory(root / "content");
    write_file(root / "content" / "about.md", "# About");
    const auto output = root / "public";
    fs::create_directory(output);
    write_file(output / "about.html", "keep this");
    require(!publish_site(root, output) && read_bytes(output / "about.html") == "keep this",
            "publishing to a nonempty directory should preserve existing files");
    require(!publish_site(root, root / "static" / "nested") && !fs::exists(root / "static"),
            "publishing must not create files in the static source tree");

    fs::create_directory(root / "static");
    write_file(root / "static" / "about.html", "conflict");
    const auto fresh = root / "fresh";
    fs::create_directory(fresh);
    require(!publish_site(root, fresh) && fs::is_empty(fresh), "a conflicting build should leave the destination empty");
}

void check_failed_write(const fs::path& root)
{
    const auto content = root / "content";
    fs::create_directory(content);
    write_file(content / "first.md", "# First");
    // A single output filename exceeds the filesystem limit after the first page has been staged.
    const auto last = content / "last.md";
    write_file(last, "+++\nurl = '" + std::string(300, 'z') + ".html'\n+++\n# Last");
    const auto output = root / "public";
    const auto failed = publish_site(root, output);
    require(!failed && fs::is_empty(output), "a failed write should leave no partial HTML or staging directory");
    write_file(last, "# Last");
    require(publish_site(root, output).has_value() && fs::exists(output / "last.html"),
            "publishing should succeed after correcting the filename");
}
}

int main()
{
    try
    {
        check_publication(site_test::TemporarySite{}.path);
        check_destinations(site_test::TemporarySite{}.path);
        check_failed_write(site_test::TemporarySite{}.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
