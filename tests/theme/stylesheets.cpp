#include <sha256.h>
#include "../site/site_fixture.hpp"
import formlight.folio.publication;

namespace
{
using namespace site_test;
using namespace formlight::folio;

void check_links(const fs::path& page, std::string_view prefix, std::span<const std::string> paths,
                 std::string_view script)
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
    require(head.contains(std::format(R"(<script src="{}{}" defer></script>)", prefix, script)),
            "missing deferred theme script in " + page.string());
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
    const auto script_bytes = read_bytes(sources.parent_path() / "scripts/theme.js");
    const auto script = std::format("assets/theme.{}.js", SHA256{}(script_bytes).substr(0, 16));
    expected_bytes.emplace(script, script_bytes);
    write_file(root / "theme.toml", "[brand]\ntext = 'Ink & Paper'\nimage = 'icons/a b.svg'");
    write_file(root / "content/note.md", "+++\nurl = 'docs/deep/note.html'\n+++\n[CSS](" + paths.front() + ")");
    for (auto mount : {"/", "/blog/"})
    {
        write_file(root / "folio.toml", std::format(
            "navigation = [{{ text = 'Note', link = 'note.md?q=1#part' }}]\n[site]\nurl = 'https://example.org{}'\n", mount));
        const auto result = publish_site(root, output);
        require(result && result->empty(), "publication or stylesheet link resolution failed");
        check_links(output / "index.html", "./", paths, script);
        check_links(output / "docs/deep/note.html", "../../", paths, script);
        check_links(output / "404.html", mount, paths, script);
        const auto post = read_bytes(output / "docs/deep/note.html");
        require(post.contains(R"(class="brand" href="../../index.html")") && post.contains("Ink &amp; Paper") &&
                post.contains(R"(src="../../icons/a%20b.svg")"), "expected nested brand link, text and image");
        const std::string current = R"(<a href="./note.html?q=1#part" aria-current="page">Note</a>)";
        require(post.contains(current) && post.find(current) != post.rfind(current), "expected both current links");
        require(read_bytes(output / "404.html").contains(std::format(R"(href="{}docs/deep/note.html?q=1#part")", mount)),
                "expected the custom article route under the deployment root");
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
