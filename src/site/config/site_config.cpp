module;
#include <toml++/toml.hpp>

module formlight.folio.site_config;
import formlight.folio.license_toml;
import formlight.folio.content_urls;
import formlight.folio.source_text;
import formlight.folio.config_file;
import formlight.folio.navigation_toml;
import formlight.folio.output_path;
import formlight.folio.toml_values;
import std;

namespace formlight::folio
{
namespace
{
template<class T>
std::optional<T> positive_integer(const toml::node& node)
{
    const auto* number = node.as_integer();
    if (!number || number->get() < 1 || !std::in_range<T>(number->get()))
        return std::nullopt;
    return static_cast<T>(number->get());
}

std::expected<void, SiteConfigError>
read_scalar_sections(const toml::table& root, SiteConfig& config, const ConfigFile& file)
{
    static constexpr std::pair<std::string_view, std::string_view> fields[]{
        {"author", "name"}, {"build", "strict_links"}, {"server", "port"}
    };
    for (const auto& [section, field] : fields)
    {
        const auto* node = root.get(section);
        if (!node)
            continue;
        const auto* table = node->as_table();
        if (!table)
            return file.error_at(node->source().begin, std::format("{} must be a table", section));
        for (const auto& [key, value] : *table)
            if (key.str() != field)
                return file.error_at(key.source().begin, std::format("unknown configuration field: {}.{}", section, key.str()));

        const auto* value = table->get(field);
        if (!value)
            continue;
        if (section == "author")
        {
            const auto name = trimmed_toml_string(*value);
            if (!name)
                return file.error_at(value->source().begin, "author.name must be a string");
            if (!name->empty())
                config.author = *name;
        }
        else if (section == "build")
        {
            const auto* flag = value->as_boolean();
            if (!flag)
                return file.error_at(value->source().begin, "build.strict_links must be a boolean");
            config.strict_links = flag->get();
        }
        else
        {
            const auto port = positive_integer<std::uint16_t>(*value);
            if (!port)
                return file.error_at(value->source().begin, "server.port must be an integer between 1 and 65535");
            config.port = *port;
        }
    }
    return {};
}

std::expected<std::optional<ThemePack>, SiteConfigError> read_pack(const ConfigFile& file)
{
    const auto* node = file.root.get("theme");
    if (!node)
        return std::nullopt;
    const auto* table = node->as_table();
    if (!table)
        return file.error_at(node->source().begin, "theme must be a table");
    ThemePack pack;
    for (const auto& [key, value] : *table)
    {
        if (key == "name")
        {
            const auto name = value.value_exact<std::string_view>();
            if (!name || !valid_theme_id(*name) || is_windows_device_name(*name))
                return file.error_at(value.source().begin,
                    "theme.name must be a portable directory name matching [A-Za-z][A-Za-z0-9_-]*");
            pack.name = *name;
        }
        else if (key == "allow_scripts")
        {
            const auto flag = value.value_exact<bool>();
            if (!flag)
                return file.error_at(value.source().begin, "theme.allow_scripts must be a boolean");
            pack.allow_scripts = *flag;
        }
        else
            return file.error_at(key.source().begin, std::format("unknown configuration field: theme.{}", key.str()));
    }
    if (table->empty())
        return std::nullopt;
    if (pack.name.empty())
        return file.error_at(node->source().begin, "theme.name is required");
    return pack;
}

std::expected<SiteConfig, SiteConfigError> read_site_fields(const ConfigFile& file)
{
    const auto& root = file.root;
    static constexpr std::string_view sections[]{"site", "build", "server", "author", "license", "navigation", "theme"};
    for (const auto& [key, node] : root)
    {
        if (!std::ranges::contains(sections, key.str()))
            return file.error_at(key.source().begin, std::format("unknown configuration field: {}", key.str()));
    }

    SiteConfig config;
    auto pack = read_pack(file);
    if (!pack)
        return std::unexpected(std::move(pack.error()));
    config.pack = std::move(*pack);
    if (auto options = read_scalar_sections(root, config, file); !options)
        return std::unexpected(std::move(options.error()));

    if (const auto* node = root.get("navigation"))
    {
        auto navigation = read_navigation(file, *node, "navigation");
        if (!navigation)
            return std::unexpected(std::move(navigation.error()));
        config.navigation = std::move(*navigation);
    }
    if (const auto* node = root.get("license"))
    {
        if (const auto* table = node->as_table())
        {
            static constexpr std::string_view fields[]{"enabled", "name", "url"};
            for (const auto& [key, value] : *table)
                if (!std::ranges::contains(fields, key.str()))
                    return file.error_at(key.source().begin, std::format("unknown configuration field: license.{}", key.str()));
        }
        auto license = read_license(*node);
        if (!license)
            return file.error_at(license.error().position, license.error().message);
        config.license = std::move(*license);
    }

    const auto* site = root.get("site");
    if (!site)
        return config;
    if (!site->is_table())
        return file.error_at(site->source().begin, "site must be a table");

    static constexpr std::string_view string_fields[]{"title", "language", "url", "description", "share_image"};
    for (const auto& [key, value] : *site->as_table())
    {
        const auto name = key.str();
        if (name == "page_size")
        {
            const auto size = positive_integer<std::int32_t>(value);
            if (!size)
                return file.error_at(value.source().begin, "site.page_size must be an integer between 1 and 2147483647");
            config.page_size = *size;
            continue;
        }
        if (!std::ranges::contains(string_fields, name))
            return file.error_at(key.source().begin, std::format("unknown configuration field: site.{}", name));

        const auto text = trimmed_toml_string(value);
        if (!text)
            return file.error_at(value.source().begin, std::format("site.{} must be a string", name));
        if (name == "description")
        {
            if (!text->empty())
                config.description = *text;
        }
        else if (name == "share_image")
        {
            if (text->empty())
                continue;
            config.share_image = normalize_share_image(*text);
            if (!config.share_image)
                return file.error_at(value.source().begin,
                                "site.share_image must be a site-relative path or HTTP(S) URL without credentials or a fragment");
        }
        else if (text->empty())
            return file.error_at(value.source().begin, std::format("site.{} must not be empty", name));
        else if (name == "title")
            config.title = *text;
        else if (name == "language")
            config.language = *text;
        else
        {
            auto url = normalize_site_url(*text);
            if (!url)
                return file.error_at(value.source().begin, std::format("site.url {}", url.error()));
            config.url = std::move(*url);
        }
    }
    return config;
}
} // namespace

std::expected<std::string, std::string_view> normalize_site_url(std::string_view url)
{
    auto normalized = normalize_http_url(trim_unicode_space(url));
    if (!normalized || url.find_first_of("?#") != url.npos)
        return std::unexpected("must be an absolute HTTP(S) URL without credentials, query or fragment");
    if (!normalized->ends_with('/'))
        normalized->push_back('/');
    return std::move(*normalized);
}

std::string site_url_path(std::string_view url)
{
    const auto start = url.find('/', url.find("://") + 3);
    if (start == url.npos)
        return "/";
    std::string path(url.substr(start));
    if (!path.ends_with('/'))
        path += '/';
    return path;
}

std::optional<std::string> selected_theme_name(const std::filesystem::path& site_directory)
{
    auto file = read_config_file(site_directory / "folio.toml");
    if (!file)
        return std::nullopt;
    auto pack = read_pack(*file);
    if (!pack || !*pack)
        return std::nullopt;
    return std::move((*pack)->name);
}

std::expected<SiteConfig, SiteConfigError> load_site_config(const std::filesystem::path& site_directory)
{
    auto file = read_config_file(site_directory / "folio.toml");
    if (!file)
        return std::unexpected(std::move(file.error()));
    auto config = read_site_fields(*file);
    if (!config)
        return config;

    if (auto theme = load_theme_config(site_directory, *config); !theme)
        return std::unexpected(std::move(theme.error()));
    return config;
}
} // namespace formlight::folio
