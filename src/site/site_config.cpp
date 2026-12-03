module;
#include <toml++/toml.hpp>

module formlight.folio.site_config;
import formlight.folio.license_toml;
import formlight.folio.content_urls;
import formlight.folio.source_text;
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
read_scalar_sections(const toml::table& root, SiteConfig& config, const auto& error_at)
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
            return error_at(node->source().begin, std::format("{} must be a table", section));
        for (const auto& [key, value] : *table)
            if (key.str() != field)
                return error_at(key.source().begin, std::format("unknown configuration field: {}.{}", section, key.str()));

        const auto* value = table->get(field);
        if (!value)
            continue;
        if (section == "author")
        {
            const auto name = trimmed_toml_string(*value);
            if (!name)
                return error_at(value->source().begin, "author.name must be a string");
            if (!name->empty())
                config.author = *name;
        }
        else if (section == "build")
        {
            const auto* flag = value->as_boolean();
            if (!flag)
                return error_at(value->source().begin, "build.strict_links must be a boolean");
            config.strict_links = flag->get();
        }
        else
        {
            const auto port = positive_integer<std::uint16_t>(*value);
            if (!port)
                return error_at(value->source().begin, "server.port must be an integer between 1 and 65535");
            config.port = *port;
        }
    }
    return {};
}

std::expected<std::vector<NavigationItem>, SiteConfigError>
read_navigation(const toml::node& node, const auto& error_at)
{
    const auto* items = node.as_array();
    if (!items)
        return error_at(node.source().begin, "navigation must be an array");

    std::vector<NavigationItem> navigation;
    navigation.reserve(items->size());
    for (const auto& entry : *items)
    {
        const auto index = navigation.size();
        const auto* table = entry.as_table();
        if (!table)
            return error_at(entry.source().begin, std::format("navigation[{}] must be a table", index));

        NavigationItem item;
        for (const auto& [key, value] : *table)
        {
            const auto field = key.str();
            if (field != "text" && field != "link")
                return error_at(key.source().begin, std::format("unknown configuration field: navigation[{}].{}", index, field));
            const auto text = trimmed_toml_string(value);
            if (!text || text->empty())
                return error_at(value.source().begin, std::format("navigation[{}].{} must be a nonempty string", index, field));

            if (field == "text")
                item.text = *text;
            else
            {
                auto link = normalize_navigation_link(*text);
                if (!link)
                    return error_at(value.source().begin,
                                    std::format("navigation[{}].link must be a site-relative path or HTTP(S) URL without credentials", index));
                item.link = std::move(*link);
            }
        }
        if (item.text.empty() || item.link.empty())
            return error_at(entry.source().begin,
                            std::format("navigation[{}].{} is required", index, item.text.empty() ? "text" : "link"));
        navigation.push_back(std::move(item));
    }
    return navigation;
}

std::expected<SiteConfig, SiteConfigError> parse_config(const std::filesystem::path& path, std::string_view source)
{
    if (source.starts_with("\xef\xbb\xbf"))
        source.remove_prefix(3);
    const auto error_at = [&](toml::source_position pos, std::string_view message) {
        return std::unexpected(SiteConfigError{path, pos.line, utf16_column(source, pos.line, pos.column),
                                               std::string(message)});
    };

    try
    {
        const auto root = toml::parse(source);
        static constexpr std::string_view sections[]{"site", "build", "server", "author", "license", "navigation", "theme"};
        for (const auto& [key, node] : root)
        {
            if (!std::ranges::contains(sections, key.str()))
                return error_at(key.source().begin, std::format("unknown configuration field: {}", key.str()));
        }

        SiteConfig config;
        if (auto options = read_scalar_sections(root, config, error_at); !options)
            return std::unexpected(std::move(options.error()));

        if (const auto* node = root.get("navigation"))
        {
            auto navigation = read_navigation(*node, error_at);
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
                        return error_at(key.source().begin, std::format("unknown configuration field: license.{}", key.str()));
            }
            auto license = read_license(*node);
            if (!license)
                return error_at(license.error().position, license.error().message);
            config.license = std::move(*license);
        }

        const auto* site = root.get("site");
        if (!site)
            return config;
        if (!site->is_table())
            return error_at(site->source().begin, "site must be a table");

        static constexpr std::string_view string_fields[]{"title", "language", "url", "description", "share_image"};
        for (const auto& [key, value] : *site->as_table())
        {
            const auto name = key.str();
            if (name == "page_size")
            {
                const auto size = positive_integer<std::int32_t>(value);
                if (!size)
                    return error_at(value.source().begin, "site.page_size must be an integer between 1 and 2147483647");
                config.page_size = *size;
                continue;
            }
            if (!std::ranges::contains(string_fields, name))
                return error_at(key.source().begin, std::format("unknown configuration field: site.{}", name));

            const auto text = trimmed_toml_string(value);
            if (!text)
                return error_at(value.source().begin, std::format("site.{} must be a string", name));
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
                    return error_at(value.source().begin,
                                    "site.share_image must be a site-relative path or HTTP(S) URL without credentials or a fragment");
            }
            else if (text->empty())
                return error_at(value.source().begin, std::format("site.{} must not be empty", name));
            else if (name == "title")
                config.title = *text;
            else if (name == "language")
                config.language = *text;
            else
            {
                auto url = normalize_http_url(*text);
                if (!url || text->find_first_of("?#") != text->npos)
                    return error_at(value.source().begin,
                                    "site.url must be an absolute HTTP(S) URL without credentials, query or fragment");
                if (!url->ends_with('/'))
                    url->push_back('/');
                config.url = std::move(url);
            }
        }
        return config;
    }
    catch (const toml::parse_error& error)
    {
        return error_at(error.source().begin, error.description());
    }
}
} // namespace

std::expected<SiteConfig, SiteConfigError> load_site_config(const std::filesystem::path& site_directory)
{
    const auto path = site_directory / "folio.toml";
    std::error_code ec;
    const auto status = std::filesystem::status(path, ec);
    if (status.type() == std::filesystem::file_type::not_found && (!ec || ec == std::errc::no_such_file_or_directory))
        return SiteConfig{};
    if (ec)
        return std::unexpected(SiteConfigError{path, 1, 1, ec.message()});
    if (!std::filesystem::is_regular_file(status))
        return std::unexpected(SiteConfigError{path, 1, 1, "expected a regular configuration file"});

    std::ifstream file(path, std::ios::binary);
    if (!file)
        return std::unexpected(SiteConfigError{path, 1, 1, "could not open configuration file"});
    std::string source;
    std::array<char, 8192> buffer;
    do
    {
        file.read(buffer.data(), buffer.size());
        source.append(buffer.data(), static_cast<std::size_t>(file.gcount()));
    } while (file);
    if (file.bad() || !file.eof())
        return std::unexpected(SiteConfigError{path, 1, 1, "could not read configuration file"});
    return parse_config(path, source);
}
} // namespace formlight::folio
