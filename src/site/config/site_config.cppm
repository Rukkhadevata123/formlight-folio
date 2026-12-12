export module formlight.folio.site_config;

export import formlight.folio.license;
export import formlight.folio.navigation;
export import formlight.folio.palettes;
export import formlight.folio.config_error;
export import formlight.folio.theme_options;
import std;

namespace formlight::folio
{
export struct BrandConfig
{
    std::optional<std::string> text;
    std::optional<std::string> image;
};

export enum class HeroBackgroundMode { none, image, bing };

export struct HeroBackgroundConfig
{
    HeroBackgroundMode mode = HeroBackgroundMode::none;
    std::optional<std::string> image;
};

export struct HeroConfig
{
    std::optional<std::string> title;
    std::optional<std::string> description;
    std::optional<std::string> image;
    bool full_screen = false;
    HeroBackgroundConfig background;
    std::optional<NavigationItem> button;
};

export struct ProfileConfig
{
    std::string name;
    std::optional<std::string> avatar;
    std::optional<std::string> description;
    std::optional<std::string> bio;
    std::vector<NavigationItem> links;
};

export struct AssetConfig
{
    std::vector<std::string> stylesheets, scripts;
};

export struct ThemePack
{
    std::string name;
    bool allow_scripts = false;
    AssetConfig assets;

    std::string output_prefix() const { return "assets/themes/" + name + "/"; }
};

export struct ThemeConfig
{
    BrandConfig brand;
    std::optional<HeroConfig> hero;
    std::optional<std::string> feed_title;
    std::optional<ProfileConfig> profile;
    std::vector<NavigationItem> sidebar;
    std::optional<std::string> footer;
    AssetConfig assets;
    ThemeOptions options;
    std::vector<Palette> palettes;
};

export struct SiteConfig
{
    std::string title = "Formlight Folio";
    std::string language = "zh-CN";
    std::optional<std::string> url;
    std::optional<std::string> description;
    std::optional<std::string> author;
    std::optional<std::string> share_image;
    std::int32_t page_size = 20;
    License license{};
    std::vector<NavigationItem> navigation;
    bool strict_links = false;
    std::uint16_t port = 8080;
    ThemeConfig theme;
    std::optional<ThemePack> pack;
};

std::expected<void, SiteConfigError> load_theme_config(const std::filesystem::path& directory, SiteConfig& site);

// Resolve the watch path even while the selected pack is missing or invalid.
export std::optional<std::string> selected_theme_name(const std::filesystem::path& site_directory);

// A site URL denotes a directory. Errors borrow static storage.
export std::expected<std::string, std::string_view> normalize_site_url(std::string_view url);
export std::string site_url_path(std::string_view url);

// Load folio.toml and theme.toml from the site directory. Missing files select their defaults.
export std::expected<SiteConfig, SiteConfigError> load_site_config(const std::filesystem::path& site_directory);
} // namespace formlight::folio
