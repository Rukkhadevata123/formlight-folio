#include "../config_fixture.hpp"
import formlight.folio.publication;

namespace
{
using namespace formlight::folio;
using namespace site_test;

constexpr std::string_view sakura = R"([[palette]]
id = "sakura"
name = ' 樱花粉 <&" </script> '
hue = 350
chroma = 0.15
tertiary_hue = 280
)";

void check_pages(const fs::path& root)
{
    fs::create_directory(root / "content");
    write_file(root / "content/post.md", "+++\ntags=['Sea']\n+++\n# Colors\n");
    const auto theme = root / "theme.toml";
    write_file(theme, "[appearance]\nmode='dark'\ndefault_palette='sakura'\n[shape]\nmedium=0\n" +
                      std::string(sakura) + R"(
[[palette]]
id = "sea-blue_2"
name = "海蓝"
hue = 0
chroma = 0.4
tertiary_hue = 360

[[palette]]
id = "forest"
name = "青松"
hue = 163.5
chroma = 0
tertiary_hue = 90
)");
    const auto result = build_site_output(root);
    require(result && result->pages.theme_stylesheet, "could not prepare palette styles");
    const auto& sheet = *result->pages.theme_stylesheet;
    require(sheet.bytes.starts_with(":root {\n    --shape-md: 0px;\n}\n") &&
            sheet.bytes.contains(R"(:root[data-seed="sakura"] { --seed-h: 350; --seed-c: 0.15; --tert-h: 280; })") &&
            sheet.bytes.contains(R"([data-seed-option="sakura"] .swatch { background: oklch(0.55 0.15 350); })") &&
            sheet.bytes.contains("--seed-h: 0; --seed-c: 0.4; --tert-h: 360;") &&
            sheet.bytes.contains("--seed-h: 163.5; --seed-c: 0; --tert-h: 90;") &&
            !sheet.bytes.contains("樱花粉") && !sheet.bytes.contains("atri"), "custom palette CSS or defaults leaked");
    const auto& pages = result->pages.html_by_path;
    require(pages.contains("index.html") && pages.contains("404.html") && pages.contains("post.html") &&
            pages.contains("archives.html") && pages.size() >= 5, "incomplete page coverage");
    for (const auto& [path, html] : pages)
    {
        require(html.contains(R"(data-seed="sakura" data-seeds="atri yoimiya forest gentoo sakura sea-blue_2" data-theme="dark")") &&
                html.contains(sheet.path) && html.find("<script>") < html.find("rel=\"stylesheet\""),
                "missing initial state or stylesheet on " + path);
        const auto start = html.find("<script>");
        const auto script = html.substr(start, html.find("</script>", start) - start);
        require(!script.contains("sakura") && !script.contains("atri") && !script.contains("樱花粉"),
                "inline script contains palette data");
        require(html.contains(R"(aria-checked="true" data-seed-option="sakura")") &&
                html.find("aria-checked=\"true\"") == html.rfind("aria-checked=\"true\"") &&
                html.contains("樱花粉 &lt;&amp;&quot; &lt;/script&gt;") && html.contains("青松") &&
                !html.contains("森林松绿"), "selection, replacement or HTML escaping failed on " + path);
        std::size_t offset = 0;
        for (const auto id : {"atri", "yoimiya", "forest", "gentoo", "sakura", "sea-blue_2"})
        {
            const auto option = std::format("data-seed-option=\"{}\"", id);
            const auto pos = html.find(option, offset);
            require(pos != html.npos && pos == html.rfind(option), "wrong menu order or duplicate option on " + path);
            offset = pos + option.size();
        }
    }

    const auto output = root / "public";
    require(publish_site(*result, output).has_value(), "palette publication failed");
    write_file(theme, "appearance.default_palette = 'sakura'");
    const auto invalid = publish_site(root, output);
    require(!invalid && std::holds_alternative<SiteConfigError>(invalid.error()) &&
            read_bytes(output / sheet.path) == sheet.bytes && read_bytes(output / "index.html") == pages.at("index.html"),
            "invalid default replaced the published palette");
    write_file(theme, "[appearance]\nmode='light'\ndefault_palette='gentoo'\nshow_palette_picker=false");
    require(publish_site(root, output).has_value() && !fs::exists(output / sheet.path), "stale palette file");
    const auto html = read_bytes(output / "index.html");
    require(html.contains(R"(data-seed="gentoo" data-seeds="" data-theme="light")") &&
            !html.contains("data-seed-picker") && !html.contains("data-seed-option") &&
            html.contains("data-theme-toggle"), "disabled picker must not restore saved seeds or disable color mode");
}

void check_errors(const fs::path& root)
{
    // Direct callers may supply palettes without going through the TOML reader.
    SiteConfig site;
    site.theme.palettes.push_back({"x\"]{color:red}", "Invalid"});
    require(!build_site_pages({}, {}, site), "unsafe in-memory selector reached the stylesheet");
    site.theme.palettes.front() = {"ocean", "Invalid", std::numeric_limits<double>::infinity()};
    require(!build_site_pages({}, {}, site), "non-finite in-memory color reached the stylesheet");

    const auto reject = [&](std::string_view input, std::size_t line, std::size_t col, std::string_view error) {
        error_at(root, input, line, col, error, "theme.toml");
    };
    reject("appearance = 1", 1, 14, "appearance must be a table");
    reject("[appearance]\nmode = 'auto'", 2, 8, "appearance.mode");
    reject("[appearance]\nshow_palette_picker = 1", 2, 23, "must be a boolean");
    reject("[appearance]\nwrong = true", 2, 1, "appearance.wrong");
    reject("[appearance]\ndefault_palette = 'ATRI'", 2, 19, "unknown palette 'ATRI'");
    reject("[appearance]\ndefault_palette = 'a b'", 2, 19, "identifier");
    reject("[palette]\nid='ink'", 1, 1, "array of tables");
    reject("palette = [1]", 1, 12, "palette[0] must be a table");
    reject("[[palette]]\nfoo = 0", 2, 1, "palette[0].foo");
    reject("[[palette]]\nid='ink'", 1, 1, "palette[0].name is required");
    reject(std::string(sakura) + std::string(sakura), 8, 6, "palette[1].id duplicates");

    const auto invalid = [&](std::string_view field, std::string_view value, std::size_t line, std::size_t column) {
        std::string config(sakura);
        const auto start = config.find(field) + field.size() + 3;
        config.replace(start, config.find('\n', start) - start, value);
        reject(config, line, column, std::format("palette[0].{}", field));
    };
    for (auto value : {"''", "'1bad'", "'two words'", "'a\"]{color:red}'", "'中文'", "42"})
        invalid("id", value, 2, 6);
    for (auto value : {"'　 '", "42", "\"a\\nb\""})
        invalid("name", value, 3, 8);
    for (auto value : {"true", "'15'", "nan", "+inf", "-inf", "-0.01", "361"})
        invalid("hue", value, 4, 7);
    invalid("chroma", "0.401", 5, 10);
    invalid("tertiary_hue", "360.1", 6, 16);
}
}

int main()
{
    try
    {
        check_errors(site_test::TemporarySite{}.path);
        check_pages(site_test::TemporarySite{}.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
