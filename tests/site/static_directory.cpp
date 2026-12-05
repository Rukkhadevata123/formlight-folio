#include "site_fixture.hpp"

import formlight.folio.site_pages;

namespace
{
using namespace site_test;
using namespace formlight::folio;

void check_static_targets(const fs::path& root)
{
    const auto content = root / "content";
    const auto assets = root / "static";
    fs::create_directories(content / "notes");
    fs::create_directories(assets / "images");
    fs::create_directories(assets / "manual");
    const auto image = assets / u8"images/示意 图.png";
    write_file(image, "image bytes");
    write_file(assets / "manual" / "index.html", "<p>Manual</p>");
    write_file(assets / "download", "attachment");

    const SiteBuildOptions options{.deployment_path = "/blog/"};
    const SiteFileInputs files{.additional_files = {"feed.xml"}};
    const std::string markdown =
        "+++\r\nurl = 'guides/deep/page.html'\r\n+++\r\n# Demo\r\n\r\n"
        "📷 ![图](../images/示意%20图.png)\r\n"
        "[manual](/blog/manual/) [file](../download) [feed](/blog/feed.xml)\r\n";
    write_file(content / "notes" / "page.md", markdown);

    const auto present = build_site_output(root, options, files);
    require(present && present->pages.diagnostics.empty(), "expected the image, directory index, attachment and feed to resolve");
    fs::rename(image, root / image.filename());
    const auto removed = build_site_output(root, options, files);
    require(removed && removed->pages.diagnostics.size() == 1, "moving the image outside static/ should break only its link");
    const auto& issue = removed->pages.diagnostics.front();
    const auto* missing = std::get_if<UnpublishedTarget>(&issue.target);
    require(missing && missing->output_path == "images/示意 图.png", "expected the decoded site-relative image path");
    require(issue.reference.kind == ReferenceKind::image && issue.reference.target == "../images/示意%20图.png",
            "expected the original image reference");
    require(issue.source_path == "notes/page.md" && issue.reference.line == 6 && issue.reference.column == 4 &&
            issue.reference.byte_offset == markdown.find("!["), "expected the CRLF source offset and UTF-16 column");
}

void check_static_root(const fs::path& root)
{
    fs::create_directory(root / "content");
    write_file(root / "content" / "entry.md", "![missing](photo.png)");
    const auto absent = build_site_output(root);
    require(absent && absent->pages.diagnostics.size() == 1, "an absent static/ should contribute no published files");

    write_file(root / "static", "regular file");
    const auto invalid = build_site_output(root);
    require(!invalid && std::get<std::string>(invalid.error()).contains("static"), "expected an invalid static directory error");
}
} // namespace

int main()
{
    try
    {
        check_static_targets(site_test::TemporarySite{}.path);
        check_static_root(site_test::TemporarySite{}.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
