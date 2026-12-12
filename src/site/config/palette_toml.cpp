module;
#include <toml++/toml.hpp>

module formlight.folio.palette_toml;
import formlight.folio.source_text;
import formlight.folio.toml_values;
import std;

namespace formlight::folio
{
namespace
{
std::expected<Palette, SiteConfigError> read_palette(const ConfigFile& file, const toml::node& node,
                                                    std::size_t index, std::set<std::string_view>& ids)
{
    const auto path = std::format("palette[{}]", index);
    const auto* table = node.as_table();
    if (!table)
        return file.error_at(node.source().begin, path + " must be a table");

    static constexpr std::string_view fields[]{"id", "name", "hue", "chroma", "tertiary_hue"};
    for (const auto& [key, value] : *table)
        if (!std::ranges::contains(fields, key.str()))
            return file.error_at(key.source().begin,
                                 std::format("unknown theme configuration field: {}.{}", path, key.str()));
    for (const auto field : fields)
        if (!table->contains(field))
            return file.error_at(node.source().begin, std::format("{}.{} is required", path, field));

    const auto& id_node = table->at("id");
    const auto id = id_node.value_exact<std::string_view>();
    if (!id || !valid_theme_id(*id))
        return file.error_at(id_node.source().begin, path + ".id must match [A-Za-z][A-Za-z0-9_-]*");
    if (!ids.insert(*id).second)
        return file.error_at(id_node.source().begin, std::format("{}.id duplicates '{}'", path, *id));

    const auto& name_node = table->at("name");
    const auto name = trimmed_toml_string(name_node);
    if (!name || name->empty() || std::ranges::any_of(*name, [](unsigned char c) { return c < 0x20 || c == 0x7f; }))
        return file.error_at(name_node.source().begin, path + ".name must be nonempty text without control characters");

    Palette palette{std::string(*id), std::string(*name)};
    for (const auto& [field, target] : {std::pair{"hue", &palette.hue}, {"chroma", &palette.chroma},
                                        {"tertiary_hue", &palette.tertiary_hue}})
    {
        const auto& input = table->at(field);
        const auto value = input.is_number() ? input.value<double>() : std::nullopt;
        const double maximum = std::string_view(field) == "chroma" ? 0.4 : 360.0;
        if (!value || !std::isfinite(*value) || *value < 0 || *value > maximum)
            return file.error_at(input.source().begin,
                                 std::format("{}.{} must be a finite number from 0 to {}", path, field, maximum));
        *target = *value;
    }
    return palette;
}
}

std::expected<std::vector<Palette>, SiteConfigError> read_palettes(const ConfigFile& file, std::string_view default_id)
{
    std::vector<Palette> palettes;
    if (const auto* node = file.root.get("palette"))
    {
        const auto* array = node->as_array();
        if (!array)
            return file.error_at(node->source().begin, "palette must be an array of tables ([[palette]])");
        // IDs borrow the parsed TOML, never the growing output vector.
        std::set<std::string_view> ids;
        for (const auto& item : *array)
        {
            auto palette = read_palette(file, item, palettes.size(), ids);
            if (!palette)
                return std::unexpected(std::move(palette.error()));
            palettes.push_back(std::move(*palette));
        }
    }
    if (!std::ranges::contains(builtin_palettes(), default_id, &Palette::id) &&
        !std::ranges::contains(palettes, default_id, &Palette::id))
    {
        const auto* ref = file.root["appearance"]["default_palette"].node();
        return file.error_at(ref ? ref->source().begin : toml::source_position{1, 1},
                             std::format("appearance.default_palette refers to unknown palette '{}'", default_id));
    }
    return palettes;
}
} // namespace formlight::folio
