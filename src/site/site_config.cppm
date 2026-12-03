export module formlight.folio.site_config;

export import formlight.folio.license;
import std;

namespace formlight::folio
{
export struct NavigationItem
{
    std::string text;
    std::string link;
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
};

export struct SiteConfigError
{
    std::filesystem::path source_path;
    std::size_t line;
    std::size_t column; // One-based UTF-16 code units.
    std::string message;
};

// Load folio.toml from the site directory. A missing file selects the defaults.
export std::expected<SiteConfig, SiteConfigError> load_site_config(const std::filesystem::path& site_directory);
} // namespace formlight::folio
