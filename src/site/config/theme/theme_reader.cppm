module;
#include <toml++/toml.hpp>

export module formlight.folio.theme_reader;
import formlight.folio.config_error;
import formlight.folio.config_file;
import formlight.folio.source_text;
import formlight.folio.theme_options;
import std;

namespace formlight::folio
{
using FieldResult = std::expected<void, SiteConfigError>;

export FieldResult read_theme_group(const ConfigFile& file, const toml::key& group, const toml::node& node,
                                    ThemeOptions& options);

// Borrow the parsed document only for the duration of one field dispatch.
struct ThemeField
{
    const ConfigFile& file;
    std::string_view group;
    const toml::key& key;
    const toml::node& node;

    FieldResult unknown() const
    {
        return file.error_at(key.source().begin, std::format("unknown theme configuration field: {}.{}", group, key.str()));
    }

    FieldResult invalid(std::string_view reason) const
    {
        return file.error_at(node.source().begin, std::format("{}.{} must be {}", group, key.str(), reason));
    }

    FieldResult identifier(ThemeOption<std::string>& option) const
    {
        const auto value = node.value_exact<std::string_view>();
        if (!value || !valid_theme_id(*value))
            return invalid("an identifier matching [A-Za-z][A-Za-z0-9_-]*");
        option = {std::string(*value), true};
        return {};
    }

    FieldResult boolean(ThemeOption<bool>& option) const
    {
        const auto value = node.value_exact<bool>();
        if (!value)
            return invalid("a boolean");
        option = {*value, true};
        return {};
    }

    FieldResult font(ThemeOption<std::optional<FontFamily>>& option) const
    {
        const auto text = node.value_exact<std::string_view>();
        auto family = text ? FontFamily::parse(*text) : std::nullopt;
        if (!family)
            return invalid("a single nonempty font family name without controls, commas or CSS syntax");
        option = {std::move(family), true};
        return {};
    }

    template<class T>
    FieldResult number(ThemeOption<T>& option, std::type_identity_t<std::optional<T>> minimum,
                       std::type_identity_t<std::optional<T>> maximum) const
    {
        std::optional<T> value;
        if constexpr (std::same_as<T, double>)
        {
            // toml++ checks integer precision before converting to double.
            if (node.is_number())
                value = node.value<double>();
            if (!value || !std::isfinite(*value))
                return invalid("a finite number (integer inputs must be within ±2^53)");
        }
        else
        {
            value = node.value_exact<std::int64_t>();
            if (!value)
                return invalid("an integer");
        }
        if (minimum && *value < *minimum)
            return invalid(std::format("at least {}", *minimum));
        if (maximum && *value > *maximum)
            return invalid(std::format("at most {}", *maximum));
        option = {*value, true};
        return {};
    }

    template<class T>
    FieldResult enumeration(ThemeOption<T>& option, std::initializer_list<std::pair<std::string_view, T>> choices) const
    {
        const auto text = node.value_exact<std::string_view>();
        for (const auto& [name, value] : choices)
        {
            if (text == name)
            {
                option = {value, true};
                return {};
            }
        }
        std::string reason = "one of ";
        std::string_view separator;
        for (const auto& [name, value] : choices)
        {
            reason += separator;
            reason += name;
            separator = ", ";
        }
        return invalid(reason);
    }
};

FieldResult read_group(const ConfigFile& file, const toml::key& group, const toml::node& node, auto&& read)
{
    const auto* table = node.as_table();
    if (!table)
        return file.error_at(node.source().begin, std::format("{} must be a table", group.str()));
    for (const auto& [key, value] : *table)
        if (auto result = read(ThemeField{file, group.str(), key, value}); !result)
            return result;
    return {};
}
} // namespace formlight::folio
