module;
#include <toml++/toml.hpp>

module formlight.folio.site_config;
import formlight.folio.config_file;
import formlight.folio.content_urls;
import formlight.folio.navigation_toml;
import formlight.folio.output_path;
import formlight.folio.palette_toml;
import formlight.folio.theme_reader;
import formlight.folio.toml_values;
import std;

namespace formlight::folio
{
namespace
{
using FieldResult = std::expected<void, SiteConfigError>;

FieldResult read_assets(const ConfigFile& file, const toml::node& node, AssetConfig& assets, bool is_pack)
{
    const auto* table = node.as_table();
    if (!table)
        return file.error_at(node.source().begin, "assets must be a table");

    for (const auto& [key, value] : *table)
    {
        if (key != "stylesheets" && key != "scripts")
            return file.error_at(key.source().begin, std::format("unknown theme configuration field: assets.{}", key.str()));
        const auto* items = value.as_array();
        if (!items)
            return file.error_at(value.source().begin, std::format("assets.{} must be an array", key.str()));

        const bool stylesheet = key == "stylesheets";
        auto& paths = stylesheet ? assets.stylesheets : assets.scripts;
        const std::string_view extension = stylesheet ? ".css" : ".js";
        for (const auto& item : *items)
        {
            const auto* text = item.as_string();
            const auto field = std::format("assets.{}[{}]", key.str(), paths.size());
            if (!text || !valid_output_path(text->get(), extension))
                return file.error_at(item.source().begin,
                    std::format("{} must be a portable, unescaped {} path relative to static/", field, extension));
            const auto& path = text->get();
            if (!is_pack && path == "custom.css")
                return file.error_at(item.source().begin, field + ": static/custom.css is already loaded automatically");
            if (std::ranges::contains(paths, path))
                return file.error_at(item.source().begin, std::format("{} duplicates '{}'", field, path));
            paths.push_back(path);
        }
    }
    return {};
}

FieldResult read_text(const ConfigFile& file, const toml::node& node, std::string_view field,
                      std::optional<std::string>& destination)
{
    const auto text = trimmed_toml_string(node);
    if (!text)
        return file.error_at(node.source().begin, std::format("{} must be a string", field));
    if (text->empty())
        destination.reset();
    else
        destination = *text;
    return {};
}

FieldResult read_image(const ConfigFile& file, const toml::node& node, std::string_view field,
                       std::optional<std::string>& destination)
{
    const auto text = trimmed_toml_string(node);
    if (!text)
        return file.error_at(node.source().begin, std::format("{} must be a string", field));
    if (text->empty())
    {
        destination.reset();
        return {};
    }
    destination = normalize_navigation_link(*text);
    if (!destination)
        return file.error_at(node.source().begin,
                             std::format("{} must be a site-relative path or HTTP(S) URL without credentials", field));
    return {};
}

FieldResult read_brand(const ConfigFile& file, const toml::node& node, BrandConfig& brand)
{
    if (!node.is_table())
        return file.error_at(node.source().begin, "brand must be a table");
    for (const auto& [key, value] : *node.as_table())
    {
        FieldResult result;
        if (key == "text")
            result = read_text(file, value, "brand.text", brand.text);
        else if (key == "image")
            result = read_image(file, value, "brand.image", brand.image);
        else
            return file.error_at(key.source().begin, std::format("unknown theme configuration field: brand.{}", key.str()));
        if (!result)
            return result;
    }
    return {};
}

FieldResult read_hero_background(const ConfigFile& file, const toml::node& node, HeroBackgroundConfig& background)
{
    const auto* table = node.as_table();
    if (!table)
        return file.error_at(node.source().begin, "hero.background must be a table");
    for (const auto& [key, value] : *table)
        if (key != "mode" && key != "image")
            return file.error_at(key.source().begin, std::format("unknown theme configuration field: hero.background.{}", key.str()));

    const auto* mode = table->get("mode");
    if (mode)
    {
        const auto* text = mode->as_string();
        if (!text)
            return file.error_at(mode->source().begin, "hero.background.mode must be a string");
        if (text->get() == "none")
            background.mode = HeroBackgroundMode::none;
        else if (text->get() == "image")
            background.mode = HeroBackgroundMode::image;
        else if (text->get() == "bing")
            background.mode = HeroBackgroundMode::bing;
        else
            return file.error_at(mode->source().begin, "hero.background.mode must be none, image or bing");
    }

    const auto* image = table->get("image");
    if (image)
    {
        if (auto result = read_image(file, *image, "hero.background.image", background.image); !result)
            return result;
    }
    return {};
}

FieldResult read_hero(const ConfigFile& file, const toml::node& node, HeroConfig& hero)
{
    if (!node.is_table())
        return file.error_at(node.source().begin, "hero must be a table");
    for (const auto& [key, value] : *node.as_table())
    {
        FieldResult result;
        if (key == "title")
            result = read_text(file, value, "hero.title", hero.title);
        else if (key == "description")
            result = read_text(file, value, "hero.description", hero.description);
        else if (key == "image")
            result = read_image(file, value, "hero.image", hero.image);
        else if (key == "button")
        {
            auto button = read_navigation_item(file, value, "hero.button",
                                               std::move(hero.button).value_or(NavigationItem{}));
            if (!button)
                return std::unexpected(std::move(button.error()));
            hero.button = std::move(*button);
        }
        else if (key == "full_screen")
        {
            const auto* flag = value.as_boolean();
            if (!flag)
                return file.error_at(value.source().begin, "hero.full_screen must be a boolean");
            hero.full_screen = flag->get();
        }
        else if (key == "background")
            result = read_hero_background(file, value, hero.background);
        else
            return file.error_at(key.source().begin, std::format("unknown theme configuration field: hero.{}", key.str()));
        if (!result)
            return result;
    }
    return {};
}

FieldResult read_feed(const ConfigFile& file, const toml::node& node, std::optional<std::string>& title)
{
    const auto* table = node.as_table();
    if (!table)
        return file.error_at(node.source().begin, "feed must be a table");
    for (const auto& [key, value] : *table)
    {
        if (key != "title")
            return file.error_at(key.source().begin, std::format("unknown theme configuration field: feed.{}", key.str()));
        const auto text = trimmed_toml_string(value);
        if (!text || text->empty())
            return file.error_at(value.source().begin, "feed.title must be a nonempty string");
        title = *text;
    }
    return {};
}

FieldResult read_profile(const ConfigFile& file, const toml::node& node, ProfileConfig& profile)
{
    const auto* table = node.as_table();
    if (!table)
        return file.error_at(node.source().begin, "profile must be a table");
    for (const auto& [key, value] : *table)
    {
        FieldResult result;
        if (key == "name")
        {
            const auto name = trimmed_toml_string(value);
            if (!name || name->empty())
                return file.error_at(value.source().begin, "profile.name must be a nonempty string");
            profile.name = *name;
        }
        else if (key == "avatar")
            result = read_image(file, value, "profile.avatar", profile.avatar);
        else if (key == "description")
            result = read_text(file, value, "profile.description", profile.description);
        else if (key == "bio")
            result = read_text(file, value, "profile.bio", profile.bio);
        else if (key == "links")
        {
            auto links = read_navigation(file, value, "profile.links");
            if (!links)
                return std::unexpected(std::move(links.error()));
            profile.links = std::move(*links);
        }
        else
            return file.error_at(key.source().begin, std::format("unknown theme configuration field: profile.{}", key.str()));
        if (!result)
            return result;
    }
    return {};
}

// Read only present fields into the same model, including explicit writes of built-in defaults.
FieldResult apply_theme(const ConfigFile& file, ThemeConfig& theme, ThemePack* pack)
{
    for (const auto& [key, node] : file.root)
    {
        FieldResult result;
        if (key == "assets")
            result = read_assets(file, node, pack ? pack->assets : theme.assets, pack != nullptr);
        else if (key == "brand")
            result = read_brand(file, node, theme.brand);
        else if (key == "hero")
            result = read_hero(file, node, theme.hero ? *theme.hero : theme.hero.emplace());
        else if (key == "feed")
            result = read_feed(file, node, theme.feed_title);
        else if (key == "profile")
            result = read_profile(file, node, theme.profile ? *theme.profile : theme.profile.emplace());
        else if (key == "sidebar")
        {
            auto sidebar = read_navigation(file, node, "sidebar");
            if (!sidebar)
                return std::unexpected(std::move(sidebar.error()));
            theme.sidebar = std::move(*sidebar);
        }
        else if (key == "footer")
            result = read_text(file, node, "footer", theme.footer);
        else if (key == "palette")
            result = read_palettes(file, theme.palettes);
        else
            result = read_theme_group(file, key, node, theme.options);
        if (!result)
            return result;
    }
    return {};
}

void qualify_images(ThemeConfig& theme, std::string_view prefix)
{
    // Navigation still resolves against the site's routes. Only local images belong to the pack.
    const auto qualify = [&](std::optional<std::string>& url) {
        if (url && !is_external_url(*url))
            url->insert(0, prefix);
    };
    qualify(theme.brand.image);
    if (theme.hero)
    {
        qualify(theme.hero->image);
        qualify(theme.hero->background.image);
    }
    if (theme.profile)
        qualify(theme.profile->avatar);
}

FieldResult validate_theme(const ThemeConfig& theme, const ConfigFile& site, const ConfigFile& pack)
{
    if (theme.profile && theme.profile->name.empty())
    {
        const auto& file = site.root.contains("profile") ? site : pack;
        return file.error_at(file.root.at("profile").source().begin, "profile.name is required");
    }
    if (theme.hero && theme.hero->background.mode == HeroBackgroundMode::image && !theme.hero->background.image)
    {
        const auto local = site.root["hero"]["background"];
        const auto& file = local["image"] || local["mode"] ? site : pack;
        const auto background = file.root["hero"]["background"];
        const auto* cause = background["image"] ? background["image"].node() : background["mode"].node();
        return file.error_at(cause->source().begin, "hero.background.image is required in image mode");
    }
    const auto& layout = theme.options.layout;
    using Sidebar = ThemeOptions::LayoutOptions::Sidebar;
    using Toc = ThemeOptions::LayoutOptions::Toc;
    if (layout.sidebar.specified && layout.toc.specified &&
        ((layout.sidebar.value == Sidebar::value_left && layout.toc.value == Toc::value_left) ||
         (layout.sidebar.value == Sidebar::value_right && layout.toc.value == Toc::value_right)))
    {
        const auto& file = site.root["layout"]["sidebar"] || site.root["layout"]["toc"] ? site : pack;
        const auto* sidebar = file.root["layout"]["sidebar"].node();
        const auto* toc = file.root["layout"]["toc"].node();
        const auto* cause = !sidebar || (toc && toc->source().begin > sidebar->source().begin) ? toc : sidebar;
        return file.error_at(cause->source().begin, "layout.sidebar and layout.toc cannot occupy the same side");
    }
    const auto& id = theme.options.appearance.default_palette.value;
    if (!std::ranges::contains(builtin_palettes(), id, &Palette::id) &&
        !std::ranges::contains(theme.palettes, id, &Palette::id))
    {
        const auto& file = site.root["appearance"]["default_palette"] ? site : pack;
        const auto* ref = file.root["appearance"]["default_palette"].node();
        return file.error_at(ref ? ref->source().begin : toml::source_position{1, 1},
                             std::format("appearance.default_palette refers to unknown palette '{}'", id));
    }
    return {};
}

std::expected<ConfigFile, SiteConfigError> read_pack_file(const std::filesystem::path& directory, const ThemePack& pack)
{
    namespace fs = std::filesystem;
    const auto themes = directory / "themes";
    const auto root = themes / pack.name;
    std::error_code ec;
    for (const auto& parent : {themes, root})
        if (!fs::is_directory(fs::symlink_status(parent, ec)))
            return std::unexpected(SiteConfigError{parent, 1, 1,
                std::format("theme.name '{}': expected a theme directory without links", pack.name)});
    return read_config_file(root / "theme.toml", ConfigSource::required_pack_file);
}
} // namespace

std::expected<void, SiteConfigError> load_theme_config(const std::filesystem::path& directory, SiteConfig& site)
{
    std::optional<ConfigFile> base;
    if (site.pack)
    {
        auto file = read_pack_file(directory, *site.pack);
        if (!file)
            return std::unexpected(std::move(file.error()));
        base.emplace(std::move(*file));
        if (auto result = apply_theme(*base, site.theme, &*site.pack); !result)
            return result;
        qualify_images(site.theme, site.pack->output_prefix());
    }
    auto local = read_config_file(directory / "theme.toml");
    if (!local)
        return std::unexpected(std::move(local.error()));
    if (auto result = apply_theme(*local, site.theme, nullptr); !result)
        return result;
    return validate_theme(site.theme, *local, base ? *base : *local);
}
} // namespace formlight::folio
