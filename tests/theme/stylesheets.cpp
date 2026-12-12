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

using AssetBytes = std::map<std::string, std::string>;

std::string expect_asset(AssetBytes& assets, const fs::path& logical_path, std::string bytes)
{
    const auto filename = std::format("{}.{}{}", logical_path.stem().string(), SHA256{}(bytes).substr(0, 16),
                                      logical_path.extension().string());
    const auto path = (fs::path("assets") / logical_path.parent_path() / filename).generic_string();
    assets.emplace(path, std::move(bytes));
    return path;
}

void replace_asset_url(std::string& text, const std::string& reference, const fs::path& target,
                       const fs::path& directory = "assets")
{
    const auto token = "@" + reference + "@";
    const auto pos = text.find(token);
    require(pos != text.npos, "missing asset reference " + token);
    text.replace(pos, token.size(), "./" + target.lexically_relative(directory).generic_string());
}

std::string expect_math_assets(AssetBytes& assets, const fs::path& scripts)
{
    const auto root = scripts / "vendor/katex";
    auto css = read_bytes(root / "katex.min.css.in");
    for (const auto& entry : fs::directory_iterator(root / "fonts"))
    {
        const auto relative = entry.path().lexically_relative(root);
        const auto output = expect_asset(assets, "katex" / relative, read_bytes(entry.path()));
        replace_asset_url(css, relative.generic_string(), output, "assets/katex");
    }
    const auto stylesheet = expect_asset(assets, "katex/katex.min.css", std::move(css));
    const auto runtime = expect_asset(assets, "katex/katex.min.js", read_bytes(root / "katex.min.js"));
    expect_asset(assets, "katex/LICENSE.txt", read_bytes(root / "LICENSE.txt"));
    auto loader = read_bytes(scripts / "math.js.in");
    replace_asset_url(loader, "katex/katex.min.css", stylesheet);
    replace_asset_url(loader, "katex/katex.min.js", runtime);
    return expect_asset(assets, "math.js", std::move(loader));
}

std::string expected_theme_css(const fs::path& sources)
{
    // Reconstruct the public cascade independently of CMake's input list and output.
    const auto fragments = sources / "main";
    std::string css;
    for (const auto* file : {"tokens.css.in", "base.css", "header.css",
                             "home.css", "cards.css", "home-sidebar.css",
                             "article-layout.css", "prose.css", "article-navigation.css",
                             "pagination.css", "not-found.css", "archives.css", "shared.css",
                             "responsive.css", "presets.css", "motion.css"})
    {
        if (!css.empty())
            css += '\n';
        auto fragment = read_bytes(fragments / file);
        while (fragment.ends_with('\n'))
            fragment.pop_back();
        css += fragment;
        css += '\n';
    }
    constexpr std::string_view defaults = "@theme_defaults@";
    const auto pos = css.find(defaults);
    require(pos != css.npos, "missing schema defaults");
    css.replace(pos, defaults.size(), R"(    --duration: 180ms;
    --content-max: 1380px;
    --shape-xl: 28px;
    --shape-xs: 8px;
    --shape-lg: 24px;
    --shape-md: 16px;
    --shape-sm: 12px;
    --font-body: var(--font-body-fallback);
    --font-mono: var(--font-mono-fallback);
    --font-size: 16px;
    --font-heading: var(--font-heading-fallback);
    --line-height: 1.8;
)");
    constexpr std::string_view palettes = "@theme_palettes@";
    const auto colors = css.find(palettes);
    require(colors != css.npos, "missing palette declarations");
    css.replace(colors, palettes.size(), R"(:root, :root[data-seed="atri"] { --seed-h: 256; --seed-c: 0.165; --tert-h: 350; }
[data-seed-option="atri"] .swatch { background: #5472E4; }
:root[data-seed="yoimiya"] { --seed-h: 26; --seed-c: 0.175; --tert-h: 72; }
[data-seed-option="yoimiya"] .swatch { background: #E05D3E; }
:root[data-seed="forest"] { --seed-h: 158; --seed-c: 0.125; --tert-h: 230; }
[data-seed-option="forest"] .swatch { background: #2E8B67; }
:root[data-seed="gentoo"] { --seed-h: 292; --seed-c: 0.155; --tert-h: 185; }
[data-seed-option="gentoo"] .swatch { background: #8E5CE6; }
)");
    const auto dark = read_bytes(fragments / "dark.css.inc");
    require(dark.contains("color-scheme: dark") && dark.contains("--md-surface:") && dark.contains("--code-background:"),
            "the dark palette must cover the page and code blocks");
    constexpr std::string_view token = "@dark_colors@";
    // Both selectors must receive the same declarations without relying on JavaScript.
    for (const auto selector : {R"(:root:not([data-theme="light"]))", R"(:root[data-theme="dark"])"})
    {
        const auto start = css.find(selector);
        const auto pos = css.find(token, start);
        require(pos != css.npos && pos < css.find('}', start), std::format("missing dark palette for {}", selector));
        css.replace(pos, token.size(), dark);
    }
    require(!css.contains(token), "unexpected extra copy of the dark palette");
    return css;
}

void check_assets(const fs::path& root, const fs::path& sources)
{
    fs::create_directories(root / "content");
    const auto output = root / "public";
    AssetBytes expected_bytes;
    const auto asset_path = [&](const fs::path& source) {
        return expect_asset(expected_bytes, source.filename(), read_bytes(source));
    };
    std::vector paths{expect_asset(expected_bytes, "razorfolio.css", expected_theme_css(sources))};
    for (const auto* file : {"code.css", "search.css", "mermaid.css", "math.css", "images.css", "print.css"})
        paths.push_back(asset_path(sources / file));

    const auto js = sources.parent_path() / "scripts";
    const std::array scripts{asset_path(js / "theme.js"), asset_path(js / "search.js"), asset_path(js / "pagination.js")};
    const auto runtime = asset_path(js / "vendor/mermaid.tiny.js");
    auto loader = read_bytes(js / "mermaid.js.in");
    replace_asset_url(loader, "mermaid.tiny.js", runtime);
    const std::array content_scripts{asset_path(js / "vendor/highlight.min.js"), asset_path(js / "code-blocks.js"),
                                     expect_asset(expected_bytes, "mermaid.js", std::move(loader)),
                                     expect_math_assets(expected_bytes, js), asset_path(js / "images.js"),
                                     asset_path(js / "print.js")};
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
        require(!post.contains("assets/katex/"), "article should load KaTeX resources on demand");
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
    for (const auto& entry : fs::recursive_directory_iterator(output / "assets"))
    {
        if (entry.is_regular_file())
        {
            const auto path = entry.path().lexically_relative(output).generic_string();
            require(expected_bytes.contains(path), "unexpected published asset " + path);
        }
    }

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
