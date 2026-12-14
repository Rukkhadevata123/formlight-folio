#include "../site_fixture.hpp"
import formlight.folio.publication;

namespace
{
using namespace formlight::folio;
using namespace site_test;

// SHA-256 of the three UTF-8 bytes in "C++".
constexpr std::string_view cpp_tag = "tags/f1deb75fa21d3c47a6e7a45967b79fad2d053947066dc95322c5bcee1e9fe21c.html";

void contains_in_order(std::string_view html, std::initializer_list<std::string_view> fragments)
{
    for (const auto fragment : fragments)
    {
        const auto pos = html.find(fragment);
        require(pos != html.npos, std::format("expected {} in the remaining markup", fragment));
        html.remove_prefix(pos + fragment.size());
    }
}

void check_browsing(const fs::path& root)
{
    const auto content = root / "content";
    const auto output = root / "public";
    fs::create_directory(content);
    write_file(root / "folio.toml", "[site]\npage_size = 1\nurl = 'https://example.org/blog/'\n");
    write_file(content / "one.md", "+++\ntitle = 'First'\ndate = 2025-10-02\nurl = 'posts/deep/one.html'\n"
               "category = ['开发', 'A & B']\ntags = ['C++', 'c++', '\uE000', '😀', 'C++']\n+++\n"
               "[group](categories.html#category-e5bc80e58f91) [year](archives.html#year-2025)");
    write_file(content / "two.md", "+++\ntitle = 'Second'\ncategory = ['开发']\ntags = ['C++']\n+++");
    write_file(content / "january.md", "+++\ndate = 2025-01-01\n+++");
    write_file(content / "early.md", "+++\ndate = 0007-12-31\n+++");
    write_file(content / "draft.md", "+++\ndraft = true\ndate = 2026-01-01\ncategory = ['隐']\ntags = ['C++']\n+++");
    write_file(content / "about.md", "+++\narticle = false\ndate = 2030-01-01\ncategory = ['隐']\ntags = ['Other']\n+++");

    const auto site = build_site_output(root);
    require(site && site->pages.diagnostics.empty(), "archive generation or anchor resolution failed");
    const auto& pages = site->pages.html_by_path;
    const auto deep_tag = std::format("href=\"../../{}\"", cpp_tag);
    const auto home_tag = std::format("href=\"./{}\"", cpp_tag);
    contains_in_order(pages.at("page/2.html"), {"../archives.html", "../categories.html", "../tags.html"});
    contains_in_order(pages.at("page/4.html"), {"../categories.html#category-e5bc80e58f91", "../tags/"});
    contains_in_order(pages.at("posts/deep/one.html"),
                      {"article-categories", "../../categories.html#category-e5bc80e58f91", "A &amp; B", "article-tags", deep_tag});
    contains_in_order(pages.at("index.html"), {"./archives.html", "./categories.html", "./tags.html",
                                                            "./categories.html#category-e5bc80e58f91", home_tag});
    const auto& years = pages.at("archives.html");
    contains_in_order(years, {"archive-shell year-archive", "返回首页", "文章归档", "./archives.html\" aria-current=\"page",
                              "年份索引", "#year-2025\">2025", "#year-0007\">0007", "#undated\">未注明日期",
                              "id=\"year-2025\">2025 年", "2 篇", "./posts/deep/one.html", "./january.html",
                              "id=\"year-0007\">0007 年", "1 篇", "0007-12-31", "./early.html",
                              "id=\"undated\">未注明日期", "1 篇", "./two.html"});
    require(!years.contains("year-2026") && !years.contains("year-2030"), "draft or ordinary page entered year archive");
    require(!years.contains("archive-date"), "the undated year group repeated its heading on each row");
    const auto& categories = pages.at("categories.html");
    contains_in_order(categories, {"分类索引", ">A &amp; B ", ">开发 ", "id=\"category-e5bc80e58f91\"",
                                   "2 篇", R"(<time datetime="2025-10-02">2025-10-02</time>)",
                                   "./posts/deep/one.html", "未注明日期", "./two.html"});
    require(!categories.contains(">隐 "), "draft or ordinary page leaked into the category index");
    const auto& tags = pages.at("tags.html");
    contains_in_order(tags, {"./archives.html", home_tag, ">C++ ", ">c++ ", ">😀 ", ">\uE000 ", "id=\"tag-432b2b\"", "2 篇",
                             R"(<time datetime="2025-10-02">2025-10-02</time>)",
                             "./posts/deep/one.html", "未注明日期", "./two.html"});
    require(!tags.contains(">Other "), "ordinary page leaked into the tag index");
    const auto& detail = pages.at(std::string(cpp_tag));
    for (const auto* index : {&years, &categories, &tags})
        require(index->contains(R"(<body data-folio-page="archive">)"), "missing archive page hook");
    require(detail.contains(R"(<body data-folio-page="tag-detail">)") && detail.contains(R"(data-folio="card")") &&
            !detail.contains(R"(data-folio="feed")"), "tag detail should share cards but not the home feed");
    contains_in_order(detail, {"../index.html", "../tags.html", "<h1>标签：C++</h1>", "../archives.html", "2 篇",
                               "../posts/deep/one.html", "../two.html"});

    require(publish_site(root, output, {.include_drafts = true}).has_value(), "preview failed");
    contains_in_order(read_bytes(output / "archives.html"), {"#year-2026", "#year-2025", "id=\"year-2026\"", "./draft.html", "草稿"});
    contains_in_order(read_bytes(output / cpp_tag), {"3 篇", "draft-badge", "../draft.html"});
    require(read_bytes(output / "categories.html").contains(">隐 "), "preview category missing");
    write_file(content / "two.md", "# Second");
    write_file(content / "one.md", "# First");
    require(publish_site(root, output).has_value(), "republishing without terms failed");
    require(!fs::exists(output / "categories.html") && !fs::exists(output / "tags.html") &&
            !fs::exists(output / cpp_tag), "obsolete archives survived republication");

    for (const auto name : {"one.md", "two.md", "january.md", "early.md"})
        fs::remove(content / name);
    require(publish_site(root, output).has_value() && !fs::exists(output / "archives.html") &&
            !read_bytes(output / "index.html").contains("archives.html"), "last public article left a stale year archive");

    write_file(content / "two.md", "+++\ntags = ['C++']\n+++");
    fs::create_directories(root / "static/tags");
    write_file(root / "static" / cpp_tag, "occupied");
    const auto conflict = publish_site(root, output);
    require(!conflict && std::get<std::string>(conflict.error()).contains("static/tags/") &&
            !fs::exists(output / cpp_tag), "generated detail overwrote a static file");
}

void check_undated(const fs::path&)
{
    const ArticleSource sources[]{
        {"a.md", "+++\ncategory=['手册']\ntags=['C++']\n+++"},
        {"b.md", "+++\ncategory=['手册']\ntags=['C++']\ndraft=true\n+++"}
    };
    const auto pages = build_site_pages(sources, {.include_drafts = true});
    require(pages.has_value(), "could not render undated archive groups");
    for (const auto* path : {"archives.html", "categories.html", "tags.html"})
    {
        const std::string_view html = pages->html_by_path.at(path);
        const auto start = html.find(R"(<ul class="archive-entries">)");
        require(start != html.npos, std::format("missing entries on {}", path));
        const auto entries = html.substr(start);
        require(!entries.contains("<time") && !entries.contains("未注明日期") && !entries.contains("archive-date"),
                std::format("unexpected date column on {}", path));
        contains_in_order(entries, {"./a.html", "./b.html", "草稿"});
    }
}
}

int main()
{
    return site_test::run_site_tests({check_browsing, check_undated});
}
