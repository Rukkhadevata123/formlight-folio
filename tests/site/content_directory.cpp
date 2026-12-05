#include "site_fixture.hpp"

import formlight.folio.site_pages;

namespace
{
using namespace site_test;
using namespace formlight::folio;

void check_directory_build(const fs::path& root)
{
    const auto content = root / "content";
    const auto missing = build_site_output(root);
    require(!missing && std::get<std::string>(missing.error()).contains("content"), "expected a missing content error");

    fs::create_directories(content / "notes");
    write_file(root / "outside.md", "+++\ndraft = 9\n");
    write_file(content / "notes" / "skip.txt", "+++\ndraft = 9\n");
    const auto empty = build_site_output(root);
    require(empty && empty->pages.html_by_path.size() == 2 && empty->pages.html_by_path.contains("404.html") &&
            empty->pages.html_by_path.contains("index.html") && empty->pages.diagnostics.empty(), "expected an empty article collection");

    const auto guide_file = content / u8"notes/指南.MD";
    std::array sources{
        ArticleSource{"entry.md", "# Home\r\n\r\n[footnote](notes/指南.MD#fn:1)\r\n"},
        ArticleSource{"notes/指南.MD", "+++\nurl = 'manual/guide.html'\n+++\n# Guide\n\nNote[^a].\n\n[^a]: End.\n"}};
    write_file(guide_file, sources[1].markdown);
    write_file(content / "entry.md", sources[0].markdown);

    const auto valid = build_site_output(root);
    require(valid && valid->pages.html_by_path.size() == 5 && valid->pages.diagnostics.empty(), "expected two linked article pages");
    require(valid->pages.html_by_path.at("entry.html").contains("href=\"./manual/guide.html#fn:1\""),
            "the Unicode source path should resolve to the custom URL");

    sources[0].markdown += "📖 [wrong](notes/指南.MD#fn:2)\r\n";
    sources[1].markdown += "\n![logo](/blog/logo.png) [missing](none.md)\n";
    write_file(content / "entry.md", sources[0].markdown);
    write_file(guide_file, sources[1].markdown);
    SiteBuildOptions options{.deployment_path = "/blog/"};
    const SiteFileInputs files{.additional_files = {"logo.png"}};
    const auto disk = build_site_output(root, options, files);
    const auto memory = build_site_pages(sources, options, {}, files);
    require(disk && memory && disk->pages.html_by_path == memory->html_by_path, "disk and memory builds should render identical HTML");
    const auto& issues = disk->pages.diagnostics;
    require(issues.size() == 2 && std::ranges::equal(issues, memory->diagnostics,
            [](const auto& a, const auto& b) { return a.format() == b.format(); }),
            "expected the same two diagnostics in source order");
    const auto& first = issues.front();
    require(first.source_path == "entry.md" && first.reference.line == 4 && first.reference.column == 4 &&
            first.reference.byte_offset == sources[0].markdown.find("[wrong]"), "expected original CRLF offset and UTF-16 column");
    require(std::get<MissingAnchor>(first.target).id == "fn:2", "expected the missing footnote diagnostic");
    require(issues.back().source_path == "notes/指南.MD", "expected a content-relative UTF-8 source path");

    write_file(guide_file, "+++\ndraft = 9\n+++\n");
    write_file(content / "entry.md", "+++\ndraft = 8\n+++\n");
    const auto invalid = build_site_output(root);
    require(!invalid && std::get<FrontmatterError>(invalid.error()).source_path == "entry.md",
            "expected the first frontmatter error in source-path order");
}
} // namespace

int main()
{
    try
    {
        const site_test::TemporarySite site;
        check_directory_build(site.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
