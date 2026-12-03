import std;
import formlight.folio.site_config;

namespace
{
namespace fs = std::filesystem;
using formlight::folio::load_site_config;
using formlight::folio::HiddenLicense;
using formlight::folio::NamedLicense;
using formlight::folio::UnspecifiedLicense;

struct ConfigDirectory
{
    fs::path path = fs::temp_directory_path() / std::format("formlight-site-config-{}", std::random_device{}());

    ConfigDirectory()
    {
        if (!fs::create_directory(path))
            throw std::runtime_error("test directory already exists");
    }

    ~ConfigDirectory()
    {
        std::error_code ec;
        fs::remove(path / "folio.toml", ec);
        fs::remove(path / "theme.toml", ec);
        fs::remove(path, ec);
    }
};

void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

void write_config(const fs::path& directory, std::string_view source, const char* filename = "folio.toml")
{
    std::ofstream file;
    file.exceptions(std::ios::badbit | std::ios::failbit);
    file.open(directory / filename, std::ios::binary);
    file << source;
    file.close();
}

void check_defaults(const fs::path& directory)
{
    const auto config = load_site_config(directory);
    require(config && config->title == "Formlight Folio" && config->language == "zh-CN" && !config->url,
            "missing configuration values should select the site defaults");
    require(!config->description && !config->share_image && config->page_size == 20,
            "expected no sharing metadata and 20 entries per page by default");
    require(std::holds_alternative<UnspecifiedLicense>(config->license), "expected an unspecified site license");
    require(config->navigation.empty(), "expected an empty navigation menu");
    require(!config->author, "expected no site author by default");
    require(!config->strict_links && config->port == 8080, "expected non-strict link checks and port 8080 by default");
}

void error_at(const fs::path& directory, std::string_view source, std::size_t line, std::size_t column,
              std::string_view detail, const char* filename = "folio.toml")
{
    write_config(directory, source, filename);
    const auto config = load_site_config(directory);
    require(!config, std::format("expected an error for [{}]", source));
    const auto& error = config.error();
    require(error.source_path == directory / filename && error.line == line && error.column == column &&
            !error.message.empty() && error.message.contains(detail),
            std::format("for [{}] got {}:{}: {}", source, error.line, error.column, error.message));
}

void site_values(const fs::path& directory)
{
    check_defaults(directory);
    for (auto source : {"", "[author]\n", "[site]\n"})
    {
        write_config(directory, source);
        check_defaults(directory);
    }

    write_config(directory, "\xef\xbb\xbf[site]\r\ntitle = '\u3000\u65e5\u8bb0 '\r\nlanguage = ' en-GB\u00a0'\r\n"
                            "url = ' HTTPS://ExAmple.Org:443/old/../blog/%E7%AB%99 '\r\npage_size = 10\r\n");
    const auto config = load_site_config(directory);
    require(config.has_value(), "expected a valid site configuration");
    require(config->title == "\u65e5\u8bb0", "Unicode title trimming failed");
    require(config->language == "en-GB", "language trimming failed");
    require(config->url == "https://example.org/blog/%E7%AB%99/", "deployment URL lost its directory");
    require(config->page_size == 10, "expected the configured page size");

    for (const auto& [input, expected] : {std::pair{"http://example.org:8080", "http://example.org:8080/"},
                                         {"https://example.org/blog/", "https://example.org/blog/"}})
    {
        write_config(directory, std::format("[site]\nurl = '{}'", input));
        const auto partial = load_site_config(directory);
        require(partial && partial->url == expected && partial->language == "zh-CN" && partial->title == "Formlight Folio",
                std::format("unexpected configuration with only url = '{}'", input));
    }
}

void sharing_and_pagination(const fs::path& directory)
{
    write_config(directory, "[site]\ndescription = ' \u7ad9\u70b9\u3000'\nurl = 'https://example.org/blog/'\n"
                            "share_image = ' /images/\u5c01 \u9762.png?v=2\u00a0'\npage_size = 1");
    const auto local = load_site_config(directory);
    require(local && local->description == "\u7ad9\u70b9", "expected trimmed site description");
    require(local->share_image == "images/%E5%B0%81%20%E9%9D%A2.png?v=2", "expected site-relative image with query");
    require(local->page_size == 1, "expected minimum page size");

    write_config(directory, "[site]\nshare_image = 'HTTPS://CDN.Example:443/old/../cover.png?v=1'\npage_size = 2147483647");
    const auto remote = load_site_config(directory);
    require(remote && remote->share_image == "https://cdn.example/cover.png?v=1", "expected normalized remote image");
    require(remote->page_size == 2147483647, "expected maximum page size");

    write_config(directory, "[site]\ndescription = '\u3000 '\nshare_image = ''");
    check_defaults(directory);
}

void site_licenses(const fs::path& directory)
{
    write_config(directory, "[license]\nenabled = false\nurl = '/unused'");
    const auto hidden = load_site_config(directory);
    require(hidden && std::holds_alternative<HiddenLicense>(hidden->license), "expected a disabled site license");

    write_config(directory, "license = { name = '\u3000MIT ' }");
    const auto text = load_site_config(directory);
    const auto* plain = text ? std::get_if<NamedLicense>(&text->license) : nullptr;
    require(plain && plain->name == "MIT" && !plain->url, "expected a plain-text license without a site section");

    write_config(directory, "[site]\ntitle = 'Notes'\n[license]\nenabled = true\nname = 'Custom'\n"
                            "url = ' HTTPS://Example.org:443/legal?q=1#terms '");
    const auto config = load_site_config(directory);
    require(config && config->title == "Notes", "expected site metadata alongside the license");
    const auto* linked = std::get_if<NamedLicense>(&config->license);
    require(linked && linked->name == "Custom" && linked->url == "https://example.org/legal?q=1#terms",
            "expected a normalized license link with its query and fragment");

    error_at(directory, "license = false", 1, 11, "license must be a table");
    error_at(directory, "license = {}", 1, 11, "license.name");
    error_at(directory, "[license]\r\nenabled = 0", 2, 11, "license.enabled");
    error_at(directory, "[license]\nname = '\u3000'", 2, 8, "license.name");
    error_at(directory, "[license]\nenabled = false\n typo = ''", 3, 2, "license.typo");
    error_at(directory, "license = { name = '\U0001f4d6', url = 42 }", 1, 32, "license.url");
    for (auto url : {"", "/license", "ftp://example.org/", "https://user@example.org/"})
        error_at(directory, std::format("[license]\r\nname = 'MIT'\r\nurl = '{}'", url), 3, 7, "license.url");
}

void navigation_items(const fs::path& directory)
{
    write_config(directory, "navigation = []");
    check_defaults(directory);

    write_config(directory,
        "navigation = [\n"
        "  { text = '\u3000Guide ', link = ' /docs/\u7b14 \u8bb0.md?q=a b#\u8282 ' },\n"
        "  { text = 'External', link = 'HTTPS://Docs.Example:443/a/../api?q=1#ref' },\n"
        "  { text = 'Home', link = '/' },\n"
        "  { text = 'Home', link = '?q=1#top' },\n"
        "  { text = 'Anchor', link = '#top' },\n"
        "  { text = 'Anchor', link = '#top' },\n"
        "]\n[site]\nurl = 'https://example.org/blog/'");
    const auto config = load_site_config(directory);
    require(config && config->navigation.size() == 6, "expected six navigation items in source order");
    const auto& items = config->navigation;
    require(items[0].text == "Guide" && items[0].link == "docs/%E7%AC%94%20%E8%AE%B0.md?q=a%20b#%E8%8A%82",
            "expected a trimmed label and site-relative Markdown path with query and fragment");
    require(items[1].text == "External" && items[1].link == "https://docs.example/api?q=1#ref",
            "expected a normalized external URL");
    require(items[2].link == "index.html" && items[3].link == "index.html?q=1#top",
            "empty paths should resolve against the site index");
    require(items[4].link == "index.html#top" && items[4].link == items[5].link && items[4].text == items[5].text,
            "expected repeated items and fragment-only links to survive");

    write_config(directory, "[[navigation]]\nlink = 'feed.xml'\ntext = 'Feed'");
    const auto table = load_site_config(directory);
    require(table && table->navigation.size() == 1 && table->navigation.front().link == "feed.xml",
            "expected a TOML array of tables without a site section");
}

void invalid_navigation(const fs::path& directory)
{
    error_at(directory, "navigation = {}", 1, 14, "navigation must be an array");
    error_at(directory, "navigation = [\n { text = 'Home', link = '/' },\n 5]", 3, 2, "navigation[1]");
    error_at(directory, "navigation = [{ link = '/' }]", 1, 15, "navigation[0].text");
    error_at(directory, "navigation = [{ text = 'Home' }]", 1, 15, "navigation[0].link");
    error_at(directory, "navigation = [{ text = '', link = '/' }]", 1, 24, "navigation[0].text");
    error_at(directory, "navigation = [{ text = '\U0001f4d6', link = 42 }]", 1, 37, "navigation[0].link");
    error_at(directory, "[[navigation]]\n other = true", 2, 2, "navigation[0].other");
    for (auto link : {" ", "../page", "a/%2e%2e/page", "a%2Fb", "a%5Cb", "//example.org/page",
                      "https://user@example.org/", "ftp://example.org", "https:///bad"})
        error_at(directory, std::format("[[navigation]]\r\ntext = 'Docs'\r\nlink = '{}'", link),
                 3, 8, "navigation[0].link");
}

void build_and_server_options(const fs::path& directory)
{
    write_config(directory, "[build]\n[server]");
    check_defaults(directory);

    write_config(directory, "[build]\nstrict_links = true");
    const auto build = load_site_config(directory);
    require(build && build->strict_links && build->port == 8080, "expected strict link checks with the default port");

    write_config(directory, "server.port = 1");
    const auto server = load_site_config(directory);
    require(server && server->port == 1 && !server->strict_links, "expected port 1 with default link checks");

    write_config(directory, "[site]\ntitle = 'Notes'\n[server]\nport = 65535\n[build]\nstrict_links = false");
    const auto combined = load_site_config(directory);
    require(combined && combined->port == 65535 && !combined->strict_links && combined->title == "Notes",
            "expected the maximum port and explicit non-strict link checks alongside site metadata");

    error_at(directory, "build = false", 1, 9, "build must be a table");
    error_at(directory, "server = []", 1, 10, "server must be a table");
    error_at(directory, "[build]\nstrict_links = true\n typo = false", 3, 2, "build.typo");
    error_at(directory, "[server]\n ports = [8080]", 2, 2, "server.ports");
    for (auto flag : {"'true'", "1", "[]"})
        error_at(directory, std::format("[build]\r\nstrict_links = {}", flag), 2, 16, "build.strict_links");
    for (auto port : {"0", "-1", "65536", "4294967297", "8080.0", "'8080'", "true"})
        error_at(directory, std::format("[server]\r\nport = {}", port), 2, 8, "server.port");
}

void site_author(const fs::path& directory)
{
    write_config(directory, "[author]\nname = 'Editor'");
    const auto standalone = load_site_config(directory);
    require(standalone && standalone->author == "Editor" && standalone->title == "Formlight Folio",
            "expected a site author without a site section");

    write_config(directory, "[site]\ntitle = 'Notes'\n[author]\nname = '\u3000\u5c0f\u6797 \U0001f4d6\u00a0'");
    const auto named = load_site_config(directory);
    require(named && named->author == "\u5c0f\u6797 \U0001f4d6" && named->title == "Notes",
            "expected the trimmed Unicode author name alongside the site title");

    for (auto source : {"author.name = ''", "author = { name = '\u00a0 \u3000' }"})
    {
        write_config(directory, source);
        check_defaults(directory);
    }
    error_at(directory, "author = []", 1, 10, "author must be a table");
    error_at(directory, "[author]\r\nname = 42", 2, 8, "author.name");
    error_at(directory, "author = { name = '\U0001f4d6', alias = 'x' }", 1, 25, "author.alias");
}

void theme_brand()
{
    const ConfigDirectory directory;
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
    const ConfigDirectory directory;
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
    const ConfigDirectory directory;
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
    const ConfigDirectory directory;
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
    const ConfigDirectory directory;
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

void invalid_config(const fs::path& directory)
{
    error_at(directory, "site = false", 1, 8, "site must be a table");
    error_at(directory, "[site]\r\ntitle = '\u3000'", 2, 9, "site.title");
    error_at(directory, "\xef\xbb\xbfsite = { title = '\U0001f4d6', language = false }", 1, 35, "site.language");
    error_at(directory, "[site]\nurl = 3", 2, 7, "site.url");
    error_at(directory, "[site]\ndescription = false", 2, 15, "site.description");
    error_at(directory, "[site]\nshare_image = []", 2, 15, "site.share_image");
    for (auto image : {"../cover.png", "img/%2e%2e/cover.png", "//cdn.example/cover.png",
                       "https://user@cdn.example/cover.png", "cover.png#section"})
        error_at(directory, std::format("[site]\r\nshare_image = '{}'", image), 2, 15, "site.share_image");
    for (auto size : {"0", "-1", "2147483648", "1.0", "'20'", "true"})
        error_at(directory, std::format("[site]\r\npage_size = {}", size), 2, 13, "site.page_size");
    error_at(directory, "[site]\n titel = 'A'", 2, 2, "site.titel");
    error_at(directory, "sit = {}", 1, 1, "sit");
    error_at(directory, "[site]\nurl = ]", 2, 7, "");

    for (auto url : {"", "  ", "/blog", "//example.org/blog", "ftp://example.org", "https://a@example.org/",
                     "https://example.org/blog?x=1", "https://example.org/blog#top", "https://example.org:99999/"})
        error_at(directory, std::format("[site]\nurl = '{}'", url), 2, 7, "site.url");

    const auto path = directory / "folio.toml";
    fs::remove(path);
    fs::create_directory(path);
    const auto config = load_site_config(directory);
    require(!config && config.error().source_path == path, "unreadable configuration treated as missing");
}
} // namespace

int main()
{
    try
    {
        const ConfigDirectory directory;
        site_values(directory.path);
        sharing_and_pagination(directory.path);
        site_licenses(directory.path);
        navigation_items(directory.path);
        invalid_navigation(directory.path);
        build_and_server_options(directory.path);
        site_author(directory.path);
        theme_brand();
        theme_hero();
        hero_background();
        theme_profile();
        theme_sidebar_and_footer();
        invalid_config(directory.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
