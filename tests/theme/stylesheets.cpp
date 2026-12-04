#include <sha256.h>
#include "../site/site_fixture.hpp"
import formlight.folio.publication;

namespace
{
using namespace site_test;
using namespace formlight::folio;

void check_links(const fs::path& page, std::string_view prefix, std::span<const std::string> paths,
                 std::span<const std::string> scripts)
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
    for (const auto& script : scripts)
    {
        const auto tag = std::format(R"(<script src="{}{}" defer></script>)", prefix, script);
        const auto pos = head.find(tag);
        require(pos != head.npos, "expected deferred script " + tag + " in " + page.string());
        head.remove_prefix(pos + tag.size());
    }
}

void check_assets(const fs::path& root, const fs::path& sources)
{
    fs::create_directories(root / "content");
    const auto output = root / "public";
    std::map<std::string, std::string> expected_bytes;
    const auto register_asset = [&](const fs::path& source, std::string bytes) {
        const auto path = std::format("assets/{}.{}{}", source.stem().string(), SHA256{}(bytes).substr(0, 16),
                                      source.extension().string());
        expected_bytes.emplace(path, std::move(bytes));
        return path;
    };
    const auto asset_path = [&](const fs::path& source) { return register_asset(source, read_bytes(source)); };
    std::vector<std::string> paths;
    for (const auto* file : {"razorfolio.css", "code.css", "search.css", "mermaid.css", "math.css", "images.css", "print.css"})
        paths.push_back(asset_path(sources / file));

    const auto js = sources.parent_path() / "scripts";
    const std::array scripts{asset_path(js / "theme.js"), asset_path(js / "pagination.js")};
    const auto runtime = asset_path(js / "vendor/mermaid.tiny.js");
    auto loader = read_bytes(js / "mermaid.js.in");
    constexpr std::string_view reference = "@mermaid.tiny.js@";
    const auto token = loader.find(reference);
    require(token != loader.npos, "missing Mermaid runtime reference");
    loader.replace(token, reference.size(), "./" + fs::path(runtime).filename().string());
    const std::array content_scripts{asset_path(js / "vendor/highlight.min.js"), asset_path(js / "code-blocks.js"),
                                     register_asset("mermaid.js", std::move(loader))};
    asset_path(js / "vendor/mermaid-LICENSE.txt");
    asset_path(js / "vendor/highlight-LICENSE.txt");
    write_file(root / "theme.toml", "[brand]\ntext = 'Ink & Paper'\nimage = 'icons/a b.svg'");
    write_file(root / "content/note.md", "+++\nurl = 'docs/deep/note.html'\n+++\n[CSS](" + paths.front() + ")");
    for (auto mount : {"/", "/blog/"})
    {
        write_file(root / "folio.toml", std::format(
            "navigation = [{{ text = 'Note', link = 'note.md?q=1#part' }}]\n[site]\nurl = 'https://example.org{}'\n", mount));
        const auto result = publish_site(root, output);
        require(result && result->empty(), "publication or stylesheet link resolution failed");
        check_links(output / "index.html", "./", paths, scripts);
        check_links(output / "docs/deep/note.html", "../../", paths, scripts);
        check_links(output / "404.html", mount, paths, scripts);
        const auto post = read_bytes(output / "docs/deep/note.html");
        require(!post.contains(runtime), "article should load the Mermaid runtime on demand");
        auto after_article = post.find("</article>");
        require(after_article != post.npos, "missing article");
        for (const auto& script : content_scripts)
        {
            const auto tag = std::format(R"(<script src="../../{}" defer></script>)", script);
            const auto position = post.find(tag);
            require(position != post.npos && position > after_article, "incorrect article script order: " + script);
            after_article = position;
            for (const auto* path : {"index.html", "404.html"})
                require(!read_bytes(output / path).contains(script), std::format("{} loaded {}", path, script));
        }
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
