#include "../config_fixture.hpp"
import formlight.folio.publication;

namespace
{
using namespace formlight::folio;
using namespace site_test;

constexpr std::string_view selection = "[theme]\nname = 'sea-2'\n";
constexpr auto pack_file = "themes/sea-2/theme.toml";

void check_selection(const fs::path& root)
{
    for (auto input : {"", "[theme]"})
    {
        write_config(root, input);
        const auto site = load_site_config(root);
        require(site && !site->pack && !selected_theme_name(root), "unexpected pack selected");
    }
    for (auto name : {"''", "42", "'..'", "'/sun'", "'a/b'", "'a\\b'", "'a%2fb'", "'C:drive'", "'aux'", "'con.'", "'a '"})
        error_at(root, std::format("[theme]\nname = {}", name), 2, 8, "theme.name");
    error_at(root, "theme = []", 1, 9, "theme must be a table");
    error_at(root, "[theme]\nunknown = true", 2, 1, "theme.unknown");
    error_at(root, "[theme]\nallow_scripts = 'yes'", 2, 17, "theme.allow_scripts");
    error_at(root, "[theme]\nallow_scripts = true", 1, 1, "theme.name is required");
    write_config(root, selection);
    require(!load_site_config(root) && selected_theme_name(root) == "sea-2", "missing packs must remain watchable");
    fs::create_directories(root / "themes/sea-2");
    require(!load_site_config(root), "absent pack theme.toml accepted");
    error_at(root, "[theme]\nname = 'sea-2'", 1, 2, "unknown theme configuration field", pack_file);
    error_at(root, "layout.max_width = 1", 1, 20, "layout.max_width", pack_file);
    error_at(root, "[appearance]\ndefault_palette = 'gone'", 2, 19, "unknown palette", pack_file);
    write_config(root, "layout.sidebar = 'right'", pack_file);
    error_at(root, "[layout]\ntoc = 'right'", 2, 7, "same side", "theme.toml");
}

void check_merge(const fs::path& root)
{
    using Frame = ThemeOptions::AppearanceOptions::Frame;
    fs::create_directories(root / "themes/sea-2");
    write_config(root, selection);
    write_config(root, R"(
footer = "Sea"
sidebar = [{text="From pack", link="a.md"}]
layout = {preset="docs", max_width=1200, article_list="grid"}
features.search = false
typography.code_font = "Mono"
shape.medium = 0
appearance.default_palette = "coast"
appearance.frame = "flat"
brand = {text="Sea", image="mark.svg"}
hero = {title="Welcome", full_screen=true, button={text="Read", link="a.md"}}
profile = {name="Writer", bio="From pack", links=[{text="Home",link="/"}]}
[[palette]]
id="sky"
name="Sky"
hue=200
chroma=0.1
tertiary_hue=250
)", pack_file);
    write_config(root, R"(
footer = " "
sidebar = []
layout = {max_width=1380, article_list="list"}
features.search = true
shape.medium = 12
appearance.frame = "raised"
brand.image = "site.svg"
hero = {full_screen=false, button={text="Go"}}
profile = {bio="New", links=[]}
[[palette]]
id="sky"
name="New sky"
hue=205
chroma=0.12
tertiary_hue=250
[[palette]]
id="coast"
name="Coast"
hue=150
chroma=0.1
tertiary_hue=250
)", "theme.toml");
    const auto site = load_site_config(root);
    require(site && site->pack && !site->pack->allow_scripts, "pack merge failed or scripts enabled by default");
    const auto& theme = site->theme;
    const auto& options = theme.options;
    require(options.layout.max_width.specified && options.layout.max_width.value == 1380 &&
            options.features.search.value && options.shape.medium.value == 12 && options.layout.article_list.specified &&
            options.appearance.frame.specified && options.appearance.frame.value == Frame::value_raised &&
            theme_css(options) == ":root {\n    --font-mono: \"Mono\", var(--font-mono-fallback);\n}\n",
            "generated options lost inherited fields or explicit defaults");
    require(!theme.footer && theme.sidebar.empty() && theme.brand.text == "Sea" && theme.brand.image == "site.svg" &&
            theme.hero && theme.hero->title == "Welcome" && !theme.hero->full_screen && theme.hero->button &&
            theme.hero->button->text == "Go" && theme.hero->button->link == "a.md" &&
            theme.profile && theme.profile->name == "Writer" && theme.profile->bio == "New" && theme.profile->links.empty(),
            "manual fields or array replacement failed");
    require(theme.palettes.size() == 2 && theme.palettes.front().name == "New sky" && theme.palettes.back().id == "coast" &&
            options.appearance.default_palette.value == "coast", "palette replacement or cross-file reference failed");
    require(!build_site_pages({}, {}, *site), "a memory-only build silently omitted pack assets");
    write_config(root, "appearance.default_palette = 'sky'", "theme.toml");
    const auto inherited = load_site_config(root);
    require(inherited && inherited->theme.options.appearance.frame.value == Frame::value_flat &&
            inherited->theme.brand.image == "assets/themes/sea-2/mark.svg" &&
            inherited->theme.palettes.size() == 1 && inherited->theme.palettes.front().name == "Sky",
            "site did not inherit pack resources and palette");
}

void check_profile_position(const fs::path& root)
{
    fs::create_directories(root / "themes/sea-2");
    fs::create_directory(root / "content");
    write_config(root, selection);
    write_config(root, "layout.profile_position='intro'\nprofile.name='Writer'", pack_file);
    const auto check = [&](bool intro) {
        const auto site = build_site_output(root);
        require(site.has_value(), "could not build the profile from the selected pack");
        const auto& page = site->pages.html_by_path.at("index.html");
        const auto profile = page.find(R"(data-folio="profile")");
        require(profile != page.npos && (profile < page.find("data-home-feed")) == intro,
                "incorrect profile position after changing theme settings");
    };
    check(true);
    write_config(root, "layout.profile_position='sidebar'", "theme.toml");
    check(false);
    write_config(root, "", "theme.toml");
    check(true);
    fs::create_directories(root / "themes/paper");
    write_config(root, "profile.name='Writer'", "themes/paper/theme.toml");
    write_config(root, "theme.name='paper'");
    check(false);
    write_config(root, selection);
    check(true);
}

void check_assets(const fs::path& root)
{
    const auto pack = root / "themes/sea-2/static";
    const auto out = root / "public";
    fs::create_directories(pack / "ui");
    fs::create_directories(root / "static/ui");
    fs::create_directory(root / "content");
    write_config(root, std::string(selection) + "[site]\nurl='https://example.org/book/'");
    write_config(root, "assets.stylesheets=['ui/base.css']\nassets.scripts=['run.js']\n"
                       "brand.image='图 标.svg?v=1'\nlayout.max_width=1200", pack_file);
    write_config(root, "assets.stylesheets=['ui/base.css']\nassets.scripts=['run.js']", "theme.toml");
    write_file(pack / "ui/base.css", "abc");
    write_file(pack / "run.js", "abc");
    write_file(pack / u8"图 标.svg", "<svg/>");
    write_file(root / "static/ui/base.css", "");
    write_file(root / "static/run.js", "");
    write_file(root / "static/custom.css", "/* end */");
    write_file(root / "content/a.md", "+++\nurl='a/b/c.html'\n+++\n[style](/book/assets/themes/sea-2/ui/base.css)");
    const auto site = build_site_output(root);
    require(site && site->pages.diagnostics.empty(), "unresolved pack asset");
    for (const auto& [page, prefix] : {std::pair{"index.html", "./"}, {"a/b/c.html", "../../"}, {"404.html", "/book/"}})
    {
        const auto& html = site->pages.html_by_path.at(page);
        const auto sheet = html.find(std::string(prefix) + "assets/themes/sea-2/ui/base.ba7816bf8f01cfea.css");
        const auto local = html.find(std::string(prefix) + "ui/base.e3b0c44298fc1c14.css");
        require(html.find("assets/theme.") < sheet && sheet < local && local < html.find("custom.") &&
                html.contains(std::string(prefix) + "assets/themes/sea-2/%E5%9B%BE%20%E6%A0%87.svg?v=1") &&
                !html.contains("sea-2/run.") && html.contains("run.e3b0c44298fc1c14.js"), "wrong URLs, load order or script policy");
    }
    write_file(pack / "ui/base.css", "changed");
    write_file(pack / u8"图 标.svg", "changed");
    require(publish_site(*site, out).has_value() && read_bytes(out / "assets/themes/sea-2/ui/base.css") == "abc" &&
            read_bytes(out / u8"assets/themes/sea-2/图 标.svg") == "<svg/>" &&
            !fs::exists(out / "assets/themes/sea-2/run.js"), "incorrect pack snapshot");
    write_config(root, std::string(selection) + "allow_scripts=true\n[site]\nurl='https://example.org/book/'");
    const auto allowed = build_site_output(root);
    require(allowed.has_value(), "could not opt into pack scripts");
    const auto& html = allowed->pages.html_by_path.at("index.html");
    require(html.find("assets/themes/sea-2/run.ba7816bf8f01cfea.js") < html.find("run.e3b0c44298fc1c14.js"),
            "expected the pack script before site scripts");
}
}

int main()
{
    return site_test::run_site_tests({check_selection, check_merge, check_profile_position, check_assets});
}
