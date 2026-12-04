#include <sha256.h>
#include "../site/site_fixture.hpp"
import formlight.folio.publication;

namespace
{
using namespace site_test;
using namespace formlight::folio;

void check_links(const fs::path& page, std::string_view prefix, std::span<const std::string> paths)
{
    const auto html = read_bytes(page);
    const auto end = html.find("</head>");
    require(end != html.npos, "missing document head");
    auto head = std::string_view(html).substr(0, end);
    constexpr std::string_view marker = "<link rel=\"stylesheet\"";
    for (const auto& path : paths)
    {
        const auto start = head.find(marker);
        const auto tag = std::format("{} href=\"{}{}\">", marker, prefix, path);
        require(start != head.npos && head.substr(start).starts_with(tag), "expected " + tag);
        head.remove_prefix(start + tag.size());
    }
    require(!head.contains(marker), "unexpected extra stylesheet");
}

void check_assets(const fs::path& root, const fs::path& sources)
{
    fs::create_directories(root / "content");
    const auto output = root / "public";
    std::vector<std::string> paths;
    std::map<std::string, std::string> expected_bytes;
    for (const auto* stem : {"razorfolio", "code", "search", "mermaid", "math", "images", "print"})
    {
        auto bytes = read_bytes(sources / (std::string(stem) + ".css"));
        paths.push_back(std::format("assets/{}.{}.css", stem, SHA256{}(bytes).substr(0, 16)));
        expected_bytes.emplace(paths.back(), std::move(bytes));
    }
    write_file(root / "content/note.md", "+++\nurl = 'docs/deep/note.html'\n+++\n[CSS](" + paths.front() + ")");
    for (auto mount : {"/", "/blog/"})
    {
        write_file(root / "folio.toml", std::format("[site]\nurl = 'https://example.org{}'\n", mount));
        const auto result = publish_site(root, output);
        require(result && result->empty(), "publication or stylesheet link resolution failed");
        check_links(output / "index.html", "./", paths);
        check_links(output / "docs/deep/note.html", "../../", paths);
        check_links(output / "404.html", mount, paths);
    }
    for (const auto& [path, bytes] : expected_bytes)
        require(read_bytes(output / path) == bytes, "published bytes differ for " + path);

    fs::create_directories(root / "static/assets");
    for (const auto& name : {std::string("assets/razorfolio.css"), paths.front()})
    {
        write_file(root / "static" / name, "occupied");
        const auto result = publish_site(root, output);
        require(!result && std::get<std::string>(result.error()).contains("default theme " + name),
                "static file collision should identify the theme asset");
        fs::remove(root / "static" / name);
    }
}
}

int main(int argc, char** argv)
{
    try
    {
        const site_test::TemporarySite site;
        site_test::require(argc == 2, "expected the stylesheet source directory");
        check_assets(site.path, argv[1]);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
