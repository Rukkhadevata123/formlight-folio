#include "theme_fixture.hpp"

namespace
{
using namespace site_test;
using namespace formlight::folio;

void check_typography(const fs::path& root)
{
    write_config(root, R"([typography]
body_font = '　正文 Font　'
heading_font = 'A"B\C'
code_font = "Mono 2"
font_size = 24
line_height = 1.8
[shape]
extra_small = 0
small = 1
medium = 2
large = 3
extra_large = 100
[animation]
duration = 2000
)", "theme.toml");
    auto site = load_site_config(root);
    require(site.has_value(), "valid typography rejected");
    const auto& font = site->theme.options.typography.body_font;
    require(font.specified && font.value && font.value->css() == "\"正文 Font\"", "lost trimmed font");
    const auto css = theme_css(site->theme.options);
    for (const auto* text : {R"(--font-body: "正文 Font", var(--font-body-fallback);)",
                             R"(--font-heading: "A\"B\\C", var(--font-heading-fallback);)",
                             R"(--font-mono: "Mono 2", var(--font-mono-fallback);)",
                             "--font-size: 24px;", "--shape-xs: 0px;", "--shape-sm: 1px;", "--shape-md: 2px;",
                             "--shape-lg: 3px;", "--shape-xl: 100px;", "--duration: 2000ms;"})
        require(css.contains(text), std::format("missing {} in {}", text, css));
    const auto pages = build_site_pages({}, {}, *site);
    require(pages && pages->theme_stylesheet && pages->theme_stylesheet->bytes == css &&
            pages->html_by_path.at("index.html").contains("custom-size custom-leading custom-motion") &&
            !pages->html_by_path.at("index.html").contains("正文 Font"), "incorrect typography output");

    for (auto bad : {"''", "'　'", "1", "'Arial, serif'", "'url(font)'", "'x; color:red'",
                     "'a}body{margin:0'", "'</style>'", "\"name\\nline\"", "\"name\\u0000\""})
        error_at(root, std::format("[typography]\nbody_font = {}", bad), 2, 13, "typography.body_font", "theme.toml");
    for (auto bad : {"11", "25", "16.5"})
        error_at(root, std::format("[typography]\nfont_size = {}", bad), 2, 13, "font_size", "theme.toml");
    for (auto bad : {"-1", "2001", "true"})
        error_at(root, std::format("[animation]\nduration = {}", bad), 2, 12, "duration", "theme.toml");
    error_at(root, "[shape]\nextra_large = 101", 2, 15, "at most 100", "theme.toml");
}

void check_frames(const fs::path& root)
{
    const ArticleSource sources[]{{"guide.md", "+++\ntags=['note']\n+++\n# Title\n\n## Section"}};
    const auto check = [&](std::string_view config, std::string_view expected) {
        const auto pages = render_theme(root, config, sources);
        require(!pages.theme_stylesheet, "frame selection should reuse the built-in stylesheet");
        for (const auto& [path, html] : pages.html_by_path)
        {
            const auto end = html.find('>', html.find("<html "));
            const auto tag = std::string_view(html).substr(0, end);
            require(tag.contains(expected) && tag.find("frame-") == tag.rfind("frame-"),
                    std::format("expected {} on {}", expected, path));
        }
    };
    check("", "frame-raised");
    check("layout.preset='docs'", "frame-outlined");
    check("layout.preset='minimal'", "frame-flat");
    check("layout.preset='docs'\nappearance.frame='raised'", "frame-raised");
    check("layout.preset='minimal'\nappearance.frame='outlined'", "frame-outlined");
    check("appearance.frame='flat'\nlayout.article_list='cards'", "frame-flat");
    error_at(root, "[appearance]\nframe = 'glass'", 2, 9, "appearance.frame", "theme.toml");
}

void check_profile_position(const fs::path& root)
{
    const auto home = [&](std::string_view config) {
        auto pages = render_theme(root, config, {});
        require(!pages.theme_stylesheet, "profile placement should not require a generated stylesheet");
        return std::move(pages.html_by_path.at("index.html"));
    };
    const auto plain = home("");
    require(home("layout.profile_position='intro'") == plain, "missing profile left an empty intro track");
    const auto intro = home("layout.profile_position='intro'\nprofile.name='Owner'");
    const auto profile = intro.find(R"(data-folio="profile")");
    require(intro.find("page-heading") < profile && profile < intro.find("data-home-feed") &&
            !intro.contains("home-sidebar") && intro.contains("home-grid without-profile"),
            "an intro without a hero must leave the empty listing at full width");
    const auto hidden = home("layout.sidebar='hidden'\nprofile.name='Owner'");
    require(hidden == plain, "a hidden sidebar must hide the default profile");
    const auto visible = home("layout.sidebar='hidden'\nlayout.profile_position='intro'\nprofile.name='Owner'");
    require(visible == intro, "a hidden sidebar must not hide the intro profile");
    error_at(root, "[layout]\nprofile_position = 'top'", 2, 20, "layout.profile_position", "theme.toml");
    error_at(root, "layout.profile_position='intro'\nprofile = {}", 2, 11, "profile.name is required", "theme.toml");
}

void check_layout(const fs::path& root)
{
    const ArticleSource sources[]{
        {"guide.md", "+++\ntags=['note']\n+++\n# Title\n\n## One\n\n### Two"},
        {"other.md", "# Other"}
    };
    const auto render = [&](std::string_view theme) { return render_theme(root, theme, sources); };
    const auto hidden = render("[layout]\nsidebar='hidden'\ntoc='hidden'\nheader='static'\n"
                               "article_list='compact'\ndensity='compact'\n[animation]\nenabled=false");
    for (const auto& [path, html] : hidden.html_by_path)
    {
        require(html.contains("feed-compact header-static density-compact motion-off") && !html.contains("@view-transition") &&
                !html.contains("data-folio=\"sidebar\"") && !html.contains("data-folio=\"toc\""),
                "layout missing or hidden controls rendered on " + path);
    }
    require(hidden.html_by_path.at("guide.html").contains("article-grid without-toc without-sidebar") &&
            hidden.html_by_path.at("index.html").contains("home-grid without-profile") &&
            hidden.theme_stylesheet && hidden.theme_stylesheet->bytes.contains("navigation: none"),
            "empty tracks or animated navigation survived");
    for (auto config : {"sidebar='right'", "toc='left'", "sidebar='right'\ntoc='left'"})
    {
        const auto pages = render(std::string("[layout]\n") + config);
        const auto& article = pages.html_by_path.at("guide.html");
        require(!pages.theme_stylesheet && article.contains("reverse-rails") && article.contains("mobile-sidebar") &&
                article.contains("mobile-toc"), "changing sides should preserve collapsible panels");
    }
    const auto left = render("[layout]\nsidebar='left'\ntoc='hidden'\narticle_list='grid'\n"
                             "density='comfortable'\nheader='fixed'\n[animation]\nduration=0");
    require(left.html_by_path.at("index.html").contains("home-sidebar-left feed-grid header-fixed density-comfortable motion-off") &&
            !left.html_by_path.at("index.html").contains("@view-transition") &&
            left.html_by_path.at("guide.html").contains("mobile-sidebar") &&
            !left.html_by_path.at("guide.html").contains("mobile-toc"), "wrong left sidebar or zero duration");
    const auto toc = render("[layout]\nsidebar='hidden'\ntoc='right'");
    require(toc.html_by_path.at("guide.html").contains("mobile-toc") &&
            !toc.html_by_path.at("guide.html").contains("mobile-sidebar"), "hidden sidebar suppressed the TOC");
    const auto cards = render("[layout]\npreset='minimal'\narticle_list='cards'\nsidebar='right'\ntoc='left'");
    require(cards.html_by_path.at("index.html").contains("feed-cards") &&
            cards.html_by_path.at("guide.html").contains("reverse-rails") &&
            cards.html_by_path.at("guide.html").contains("mobile-sidebar") &&
            cards.html_by_path.at("guide.html").contains("mobile-toc"), "explicit options should override minimal defaults");
    const auto list = render("[layout]\npreset='docs'\narticle_list='list'\nsidebar='hidden'");
    require(list.html_by_path.at("index.html").contains("guide-index") &&
            !list.html_by_path.at("index.html").contains("feed-cards") &&
            !list.html_by_path.at("index.html").contains("home-grid"), "explicit options should override docs defaults");
    error_at(root, "[layout]\nsidebar='left'\ntoc='left'", 3, 5, "same side", "theme.toml");
    error_at(root, "[layout]\ntoc='right'\nsidebar='right'", 3, 9, "same side", "theme.toml");
    error_at(root, "[layout]\nheader = 'floating'", 2, 10, "layout.header", "theme.toml");
    error_at(root, "[layout]\narticle_list = 'tiles'", 2, 16, "layout.article_list", "theme.toml");
    error_at(root, "[layout]\ndensity = 'wide'", 2, 11, "layout.density", "theme.toml");
}
}

int main()
{
    return site_test::run_site_tests({check_typography, check_layout, check_frames, check_profile_position});
}
