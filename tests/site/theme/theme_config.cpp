#include "../config_fixture.hpp"

namespace
{
using namespace site_test;

void theme_options()
{
    using formlight::folio::ThemeOptions;
    using Sidebar = ThemeOptions::LayoutOptions::Sidebar;
    constexpr ThemeOptions::LayoutOptions layout{};
    const ThemeOptions::TypographyOptions typography{};
    static_assert(std::same_as<decltype(layout.max_width.value), std::int64_t>);
    static_assert(std::same_as<decltype(typography.line_height.value), double>);
    static_assert(std::is_scoped_enum_v<Sidebar>);
    static_assert(layout.max_width.value == 1380 && layout.sidebar.value == Sidebar::value_left);
    static_assert(ThemeOptions::ShapeOptions{}.medium.value == 12);
    require(typography.line_height.value == 1.8 && typography.font_size.value == 16 &&
            !typography.body_font.value && !typography.heading_font.value && !typography.code_font.value,
            "unexpected typography defaults");
    constexpr ThemeOptions::FeaturesOptions features{};
    static_assert(features.reading_progress.value && features.back_to_top.value && features.search.value &&
                  features.reading_time.value && features.related_articles.value && features.previous_next.value);
    static_assert(layout.preset.value == ThemeOptions::LayoutOptions::Preset::value_blog);

    const TemporarySite directory;
    const auto& path = directory.path;
    const auto absent = load_site_config(path);
    require(absent && !absent->theme.options.layout.max_width.specified &&
            theme_css(absent->theme.options).empty(), "missing configuration changed the built-in CSS");
    const auto& appearance = absent->theme.options.appearance;
    require(!appearance.default_palette.specified &&
            appearance.default_palette.value == formlight::folio::builtin_palettes().front().id &&
            appearance.mode.value == ThemeOptions::AppearanceOptions::Mode::value_system &&
            appearance.show_palette_picker.value, "appearance defaults differ from the built-in theme");

    write_config(path, "sidebar = [{text='Home', link='/'}]\nbrand.text = 'Site'\n"
                       "layout.sidebar = 'right'\nfeatures.reading_progress = false\n"
                       "[shape]\nmedium = 12\n[typography]\n", "theme.toml");
    const auto partial = load_site_config(path);
    require(partial && partial->theme.sidebar.size() == 1 && partial->theme.brand.text == "Site",
            "manual and generated groups must coexist");
    const auto& options = partial->theme.options;
    require(options.layout.sidebar.specified && options.layout.sidebar.value == Sidebar::value_right &&
            !options.layout.max_width.specified && options.layout.max_width.value == 1380, "partial group lost defaults");
    require(options.features.reading_progress.specified && !options.features.reading_progress.value &&
            options.shape.medium.specified && !options.typography.line_height.specified && theme_css(options).empty(),
            "explicit defaults and non-CSS fields must not require an extra stylesheet");

    for (const auto& [width, radius, height] : {std::tuple{800, 0, 1}, std::tuple{2400, 100, 3}})
    {
        write_config(path, std::format("layout = {{max_width = {}, sidebar = 'hidden'}}\n"
                                       "shape.medium = {}\ntypography.line_height = {}", width, radius, height), "theme.toml");
        const auto config = load_site_config(path);
        require(config && config->theme.options.layout.sidebar.value == Sidebar::value_hidden &&
                config->theme.options.layout.max_width.specified && config->theme.options.layout.max_width.value == width &&
                config->theme.options.shape.medium.value == radius && config->theme.options.typography.line_height.value == height,
                "inclusive bounds or conversion of an integer into a number failed");
    }

    const auto reject = [&](std::string_view input, std::size_t line, std::size_t column, std::string_view reason) {
        error_at(path, input, line, column, reason, "theme.toml");
    };
    reject("[layuot]", 1, 2, "unknown theme configuration field: layuot");
    reject("layout = false", 1, 10, "layout must be a table");
    reject("[[layout]]", 1, 1, "layout must be a table");
    reject("[layout]\r\n  max_wdith = 1440", 2, 3, "unknown theme configuration field: layout.max_wdith");
    reject("[layout]\nmax_width = 799", 2, 13, "layout.max_width must be at least 800");
    reject("\xef\xbb\xbf[layout]\r\nmax_width = 2401", 2, 13, "layout.max_width must be at most 2400");
    reject("[layout]\nmax_width = 9223372036854775808", 2, 13, "");
    reject("layout.max_width = 4294968736", 1, 20, "at most 2400");
    for (auto value : {"true", "1440.0", "'1440'", "{}", "[]", "'12px; color:red'"})
        reject(std::format("layout.max_width = {}", value), 1, 20, "layout.max_width must be an integer");
    for (auto value : {"'Left'", "'left '", "false", "'📖'"})
        reject(std::format("layout.sidebar = {}", value), 1, 18, "layout.sidebar must be one of left, right, hidden");
    reject("features.reading_progress = 0", 1, 29, "must be a boolean");
    reject("[features]\nsearch = 'true'", 2, 10, "features.search must be a boolean");
    reject("[layout]\npreset = 'magazine'", 2, 10, "layout.preset must be one of blog, docs, minimal");
    reject("shape.medium = -1", 1, 16, "at least 0");
    reject("typography.line_height = 0.99", 1, 26, "at least 1");
    reject("typography.line_height = 3.01", 1, 26, "at most 3");
    for (auto value : {"true", "nan", "+inf", "-inf", "9007199254740993", "'1.8'"})
        reject(std::format("typography.line_height = {}", value), 1, 26, "finite number");
    reject("layout = { '📖' = true }", 1, 12, "layout.📖");
}

void theme_assets()
{
    const TemporarySite directory;
    const auto& path = directory.path;
    for (auto source : {"", "[assets]", "[assets]\nstylesheets = []\nscripts = []"})
    {
        write_config(path, source, "theme.toml");
        const auto config = load_site_config(path);
        require(config && config->theme.assets.stylesheets.empty() && config->theme.assets.scripts.empty(),
                "empty asset lists should not opt in any files");
    }
    write_config(path, "[assets]\nstylesheets = ['样 式/first.CSS', 'other/custom.css']\n"
                       "scripts = ['scripts/z.js', 'scripts/a.JS']", "theme.toml");
    const auto config = load_site_config(path);
    require(config && config->theme.assets.stylesheets == std::vector<std::string>{"样 式/first.CSS", "other/custom.css"} &&
            config->theme.assets.scripts == std::vector<std::string>{"scripts/z.js", "scripts/a.JS"},
            "expected ordered, unescaped file paths");

    error_at(path, "assets = false", 1, 10, "assets must be a table", "theme.toml");
    error_at(path, "[assets]\nscript = []", 2, 1, "assets.script", "theme.toml");
    error_at(path, "[assets]\nscripts = 'a.js'", 2, 11, "assets.scripts must be an array", "theme.toml");
    error_at(path, "[assets]\nstylesheets = [42]", 2, 16, "assets.stylesheets[0]", "theme.toml");
    error_at(path, "[assets]\nstylesheets = ['custom.css']", 2, 16, "automatically", "theme.toml");
    error_at(path, "[assets]\nstylesheets = ['a.css',\n 'a.css']", 3, 2, "assets.stylesheets[1] duplicates", "theme.toml");
    error_at(path, "[assets]\nscripts = ['a.js', 'a.js']", 2, 20, "assets.scripts[1] duplicates", "theme.toml");
    for (const auto* name : {"", "a.js", "/a.css", "a//b.css", "./a.css", "../a.css", "a/../b.css",
                             "a/%2e%2e/b.css", "a\\b.css", "C:/a.css", "//cdn/a.css", "https://cdn/a.css",
                             "file:style.css", "a.css?v=2", "a#b.css", "con.css", "dir./a.css"})
        error_at(path, std::format("[assets]\nstylesheets = ['{}']", name), 2, 16, "assets.stylesheets[0]", "theme.toml");
    for (const auto* name : {"a.css", "../b.js", "https://cdn/a.js", "a.js#part", "data:text/javascript,a.js"})
        error_at(path, std::format("[assets]\nscripts = ['{}']", name), 2, 12, "assets.scripts[0]", "theme.toml");
}

void theme_brand()
{
    const TemporarySite directory;
    const auto& path = directory.path;
    const auto missing = load_site_config(path);
    require(missing && !missing->theme.brand.text && !missing->theme.brand.image, "expected absent brand by default");

    write_config(path, "\xef\xbb\xbf[brand]\r\ntext = '\u3000Folio \U0001f4d6 '\r\n"
                       "image = '/logos/\u661f mark.svg?v=2#icon'", "theme.toml");
    const auto local = load_site_config(path);
    require(local && local->theme.brand.text == "Folio \U0001f4d6", "expected a trimmed brand without folio.toml");
    require(local->theme.brand.image == "logos/%E6%98%9F%20mark.svg?v=2#icon", "expected a site-relative SVG reference");

    write_config(path, "[site]\ntitle = 'Custom site'");
    write_config(path, "brand.image = 'HTTPS://CDN.Example:443/old/../logo.svg#mark'", "theme.toml");
    const auto remote = load_site_config(path);
    require(remote && remote->title == "Custom site" && !remote->theme.brand.text, "expected absent brand text");
    require(remote->theme.brand.image == "https://cdn.example/logo.svg#mark", "expected a normalized external image");

    for (auto source : {"", "[brand]", "[brand]\ntext = '\u3000'\nimage = ''"})
    {
        write_config(path, source, "theme.toml");
        const auto empty = load_site_config(path);
        require(empty && !empty->theme.brand.text && !empty->theme.brand.image, "expected an empty brand");
    }

    error_at(path, "[brnad]", 1, 2, "brnad", "theme.toml");
    error_at(path, "brand = false", 1, 9, "brand must be a table", "theme.toml");
    error_at(path, "[brand]\r\n logo = 'logo.png'", 2, 2, "brand.logo", "theme.toml");
    error_at(path, "[brand]\ntext = false", 2, 8, "brand.text", "theme.toml");
    error_at(path, "brand = { text = '\U0001f4d6', image = 42 }", 1, 32, "brand.image", "theme.toml");
    error_at(path, "[brand]\nimage = ]", 2, 9, "", "theme.toml");
    for (auto image : {"../logo.svg", "icons/%2e%2e/logo.svg", "//cdn.example/logo.png", "https://user@cdn.example/logo.svg"})
        error_at(path, std::format("[brand]\r\nimage = '{}'", image), 2, 9, "brand.image", "theme.toml");
}

void theme_hero()
{
    const TemporarySite directory;
    const auto& path = directory.path;
    write_config(path, "[site]\ntitle = 'Site heading'\ndescription = 'Site introduction'");
    const auto absent = load_site_config(path);
    require(absent && !absent->theme.hero, "expected no hero without a theme configuration");

    write_config(path, "[brand]\ntext = 'Site'", "theme.toml");
    const auto brand_only = load_site_config(path);
    require(brand_only && !brand_only->theme.hero, "brand configuration should not enable a hero");

    for (auto source : {"[hero]", "[hero]\ntitle = ' \u3000'\ndescription = '\u00a0'\nimage = ''\nfull_screen = false"})
    {
        write_config(path, source, "theme.toml");
        const auto compact = load_site_config(path);
        require(compact && compact->theme.hero, "expected a hero for an explicit table");
        const auto& hero = *compact->theme.hero;
        require(!hero.full_screen, "expected a compact hero by default");
        require(!hero.title && !hero.description && !hero.image, "expected unset hero overrides");
    }

    write_config(path, "[brand]\ntext = 'Brand'\n[hero]\ntitle = '\u3000Welcome '\ndescription = ' Hello \U0001f4d6\u00a0'\n"
                       "image = ' /icons/\u661f mark.svg?v=2#icon '\nfull_screen = true", "theme.toml");
    const auto config = load_site_config(path);
    require(config && config->theme.hero && config->theme.brand.text == "Brand", "expected both theme sections");
    const auto& hero = *config->theme.hero;
    require(hero.title == "Welcome" && hero.description == "Hello \U0001f4d6", "unexpected hero text overrides");
    require(hero.full_screen, "expected an explicit full-screen hero");
    require(hero.image == "icons/%E6%98%9F%20mark.svg?v=2#icon", "expected a normalized site-relative hero image");

    write_config(path, "hero.image = 'HTTPS://CDN.Example:443/old/../hero.svg#mark'", "theme.toml");
    const auto remote = load_site_config(path);
    require(remote && remote->theme.hero && remote->theme.hero->image == "https://cdn.example/hero.svg#mark",
            "expected a normalized external hero image");

    write_config(path, "[hero]\nbutton = { text = ' Start ', link = 'guide book.md?x=1#part' }\n"
                       "[feed]\ntitle = ' 使用指南 '", "theme.toml");
    const auto custom = load_site_config(path);
    require(custom && custom->theme.hero && custom->theme.hero->button &&
            custom->theme.hero->button->text == "Start" && custom->theme.hero->button->link == "guide%20book.md?x=1#part" &&
            custom->theme.feed_title == "使用指南", "unexpected hero button or feed title");
    error_at(path, "feed = []", 1, 8, "feed must be a table", "theme.toml");
    error_at(path, "[feed]\nname = 'N'", 2, 1, "feed.name", "theme.toml");
    for (auto title : {"false", "'　'"})
        error_at(path, std::format("[feed]\ntitle = {}", title), 2, 9, "feed.title", "theme.toml");
    error_at(path, "hero.button = 'Go'", 1, 15, "hero.button must be a table", "theme.toml");
    error_at(path, "hero.button = {text = 'Go'}", 1, 15, "hero.button.link is required", "theme.toml");
    error_at(path, "[hero.button]\nextra = 1", 2, 1, "hero.button.extra", "theme.toml");
    error_at(path, "[hero.button]\ntext = '  '", 2, 8, "hero.button.text", "theme.toml");
    for (auto link : {"javascript:alert(1)", "//bad.org", "https://a:b@example.org", "../file", "%2E%2E/file", ""})
        error_at(path, std::format("[hero.button]\ntext = 'Go'\nlink = '{}'", link), 3, 8, "hero.button.link", "theme.toml");

    error_at(path, "hero = []", 1, 8, "hero must be a table", "theme.toml");
    error_at(path, "[hero]\r\n fullscreen = true", 2, 2, "hero.fullscreen", "theme.toml");
    error_at(path, "[hero]\ntitle = false", 2, 9, "hero.title", "theme.toml");
    error_at(path, "[hero]\ndescription = 42", 2, 15, "hero.description", "theme.toml");
    error_at(path, "[hero]\nimage = []", 2, 9, "hero.image", "theme.toml");
    error_at(path, "[hero]\nimage = '../hero.svg'", 2, 9, "hero.image", "theme.toml");
    for (auto flag : {"'true'", "1"})
        error_at(path, std::format("hero = {{ title = '\U0001f4d6', full_screen = {} }}", flag),
                 1, 38, "hero.full_screen", "theme.toml");
}

void hero_background()
{
    using formlight::folio::HeroBackgroundMode;
    const TemporarySite directory;
    const auto& path = directory.path;
    for (auto source : {"[hero]", "[hero.background]", "hero.background.mode = 'none'"})
    {
        write_config(path, source, "theme.toml");
        const auto config = load_site_config(path);
        require(config && config->theme.hero, "expected a hero with default background");
        const auto& background = config->theme.hero->background;
        require(background.mode == HeroBackgroundMode::none && !background.image, "expected no background image by default");
    }

    write_config(path, "[hero]\nimage = 'emblem.svg'\n[hero.background]\n"
                       "image = ' /images/\u661f sky.svg?v=2#night '\nmode = 'image'", "theme.toml");
    const auto local = load_site_config(path);
    require(local && local->theme.hero && local->theme.hero->image == "emblem.svg", "expected a separate hero emblem");
    const auto& background = local->theme.hero->background;
    require(background.mode == HeroBackgroundMode::image && background.image == "images/%E6%98%9F%20sky.svg?v=2#night",
            "expected a normalized site-relative background");

    write_config(path, "[hero.background]\nmode = 'bing'", "theme.toml");
    const auto bing = load_site_config(path);
    require(bing && bing->theme.hero && bing->theme.hero->background.mode == HeroBackgroundMode::bing &&
            !bing->theme.hero->background.image, "expected bing mode to accept an absent image");

    for (auto mode : {"none", "bing"})
    {
        write_config(path, std::format("[hero.background]\nmode = '{}'\nimage = 'HTTPS://CDN.Example:443/sky.jpg'", mode),
                     "theme.toml");
        const auto config = load_site_config(path);
        require(config && config->theme.hero && config->theme.hero->background.image == "https://cdn.example/sky.jpg",
                std::format("expected a normalized optional image in {} mode", mode));
    }

    error_at(path, "[hero]\nbackground = false", 2, 14, "hero.background must be a table", "theme.toml");
    error_at(path, "[hero.background]\n colour = 'blue'", 2, 2, "hero.background.colour", "theme.toml");
    error_at(path, "[hero.background]\nmode = 1", 2, 8, "hero.background.mode", "theme.toml");
    for (auto mode : {"", "Bing", " image ", "video"})
        error_at(path, std::format("[hero.background]\r\nmode = '{}'", mode), 2, 8, "hero.background.mode", "theme.toml");
    error_at(path, "[hero.background]\nmode = 'image'", 2, 8, "hero.background.image is required", "theme.toml");
    error_at(path, "[hero.background]\nmode = 'image'\nimage = ' \u3000'", 3, 9, "hero.background.image is required", "theme.toml");
    error_at(path, "[hero.background]\nmode = 'bing'\nimage = true", 3, 9, "hero.background.image", "theme.toml");
    error_at(path, "[hero.background]\nmode = 'none'\nimage = '../sky.jpg'", 3, 9, "hero.background.image", "theme.toml");
}

void theme_profile()
{
    const TemporarySite directory;
    const auto& path = directory.path;
    write_config(path, "[author]\nname = 'Site author'");
    const auto absent = load_site_config(path);
    require(absent && !absent->theme.profile, "a site author alone should not enable a profile");

    for (auto source : {"profile.name = 'Guest'", "[profile]\nname = 'Guest'\navatar = ' '\ndescription = '\u3000'\nbio = ''\nlinks = []"})
    {
        write_config(path, source, "theme.toml");
        const auto config = load_site_config(path);
        require(config && config->theme.profile, "expected a named profile");
        const auto& profile = *config->theme.profile;
        require(profile.name == "Guest" && !profile.avatar && !profile.description && !profile.bio && profile.links.empty(),
                "expected absent optional profile values and empty links");
    }

    write_config(path, "[profile]\nname = '\u3000\u5c0f\u6797 \U0001f4d6 '\ndescription = ' Developer '\nbio = ' Hello\u00a0'\n"
                       "avatar = ' /avatars/\u661f mark.svg?v=2#face '\n"
                       "[[profile.links]]\ntext = ' About '\nlink = '/about.md#contact'\n"
                       "[[profile.links]]\ntext = 'Docs'\nlink = 'HTTPS://Docs.Example:443/api?q=1'\n"
                       "[[profile.links]]\ntext = 'About'\nlink = '/about.md#contact'", "theme.toml");
    const auto config = load_site_config(path);
    require(config && config->theme.profile && config->author == "Site author", "expected independent site and profile names");
    const auto& profile = *config->theme.profile;
    require(profile.name == "\u5c0f\u6797 \U0001f4d6" && profile.description == "Developer" && profile.bio == "Hello",
            "expected trimmed profile text");
    require(profile.avatar == "avatars/%E6%98%9F%20mark.svg?v=2#face", "expected a normalized avatar URL");
    require(profile.links.size() == 3 && profile.links[0].text == "About" && profile.links[0].link == "about.md#contact" &&
            profile.links[1].link == "https://docs.example/api?q=1" && profile.links[2].link == profile.links[0].link,
            "expected ordered profile links including duplicates");

    error_at(path, "profile = []", 1, 11, "profile must be a table", "theme.toml");
    error_at(path, "profile = {}", 1, 11, "profile.name is required", "theme.toml");
    error_at(path, "[profile]\r\nname = '\u3000'", 2, 8, "profile.name", "theme.toml");
    error_at(path, "[profile]\nname = true", 2, 8, "profile.name", "theme.toml");
    error_at(path, "[profile]\nname = 'A'\n photo = 'x'", 3, 2, "profile.photo", "theme.toml");
    error_at(path, "[profile]\nname = 'A'\navatar = '../x'", 3, 10, "profile.avatar", "theme.toml");
    error_at(path, "[profile]\nname = 'A'\ndescription = 42", 3, 15, "profile.description", "theme.toml");
    error_at(path, "[profile]\nname = 'A'\nbio = false", 3, 7, "profile.bio", "theme.toml");
    error_at(path, "[profile]\nname = 'A'\nlinks = {}", 3, 9, "profile.links must be an array", "theme.toml");
    error_at(path, "[profile]\r\nname = 'A'\r\nlinks = [\r\n { text = 'Home', link = '/' },\r\n"
                   " { text = '\U0001f4d6', link = '../oops' }]", 5, 24, "profile.links[1].link", "theme.toml");
}

void theme_sidebar_and_footer()
{
    const TemporarySite directory;
    const auto& path = directory.path;
    const auto missing = load_site_config(path);
    require(missing && missing->theme.sidebar.empty() && !missing->theme.footer, "expected absent sidebar and footer");

    write_config(path, "footer = '\u3000 \u00a0'\nsidebar = []", "theme.toml");
    const auto empty = load_site_config(path);
    require(empty && empty->theme.sidebar.empty() && !empty->theme.footer, "expected empty sidebar and blank footer");

    write_config(path, "navigation = [{ text = 'Home', link = '/' }]");
    write_config(path, "footer = '\u3000Notes  & <Lab> \U0001f4d6\u00a0'\n"
                       "[[sidebar]]\ntext = ' Guide '\nlink = '/docs/start.md?q=1#install'\n"
                       "[[sidebar]]\ntext = 'API'\nlink = 'HTTPS://Docs.Example:443/api'\n"
                       "[[sidebar]]\ntext = 'Guide'\nlink = '/docs/start.md?q=1#install'", "theme.toml");
    const auto config = load_site_config(path);
    require(config && config->navigation.size() == 1 && config->navigation.front().text == "Home",
            "expected the site navigation alongside the theme sidebar");
    require(config->theme.footer == "Notes  & <Lab> \U0001f4d6", "expected trimmed, unescaped footer text");
    const auto& links = config->theme.sidebar;
    require(links.size() == 3, "expected three sidebar entries");
    require(links[0].text == "Guide" && links[0].link == "docs/start.md?q=1#install", "unexpected first sidebar link");
    require(links[1].text == "API" && links[1].link == "https://docs.example/api", "unexpected external sidebar link");
    require(links[2].text == links[0].text && links[2].link == links[0].link, "expected repeated sidebar link");

    error_at(path, "footer = false", 1, 10, "footer must be a string", "theme.toml");
    error_at(path, "sidebar = {}", 1, 11, "sidebar must be an array", "theme.toml");
    error_at(path, "sidebar = [\n { text = 'OK', link = '/' },\n 42]", 3, 2, "sidebar[1]", "theme.toml");
    error_at(path, "[[sidebar]]\r\ntext = 'Missing link'", 1, 1, "sidebar[0].link", "theme.toml");
    error_at(path, "sidebar = [\r\n { text = 'OK', link = '/' },\r\n { text = '\U0001f4d6', link = '../bad' }]",
             3, 24, "sidebar[1].link", "theme.toml");
}

} // namespace

int main()
{
    try
    {
        theme_options();
        theme_assets();
        theme_brand();
        theme_hero();
        hero_background();
        theme_profile();
        theme_sidebar_and_footer();
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
