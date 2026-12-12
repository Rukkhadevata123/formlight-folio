module;
#include <toml++/toml.hpp>

module formlight.folio.theme_schema;
import std;

namespace formlight::folio::schema
{
namespace
{
template<class T>
toml::table attributes(const Numeric<T>& spec)
{
    toml::table result{{"type", std::same_as<T, double> ? "number" : "integer"}, {"default", spec.default_value}};
    if (spec.minimum)
        result.insert("min", *spec.minimum);
    if (spec.maximum)
        result.insert("max", *spec.maximum);
    if (spec.css)
    {
        result.insert("css_variable", spec.css->variable);
        if (spec.css->unit != CssUnit::none)
            result.insert("unit", css_suffix(spec.css->unit));
    }
    return result;
}

toml::table attributes(Boolean spec)
{
    return toml::table{{"type", "boolean"}, {"default", spec.default_value}};
}

toml::table attributes(const Identifier& spec)
{
    return toml::table{{"type", "identifier"}, {"default", spec.default_value}};
}

toml::table attributes(const Font& spec)
{
    return toml::table{{"type", "font"}, {"default", ""}, {"css_variable", spec.css.variable}};
}

toml::table attributes(const Enumeration& spec)
{
    toml::array values;
    for (const auto& value : spec.values)
        values.push_back(value.key);
    return toml::table{{"type", "enum"}, {"default", spec.default_value}, {"values", std::move(values)}};
}
}

std::string dump(const Schema& schema)
{
    toml::table root;
    for (const auto& group : schema.groups)
    {
        toml::table members;
        for (const auto& field : group.fields)
        {
            auto entry = std::visit([](const auto& spec) { return attributes(spec); }, field.type);
            if (!field.description.empty())
                entry.insert("description", field.description);
            members.insert(field.name.key, std::move(entry));
        }
        root.insert(group.name.key, std::move(members));
    }
    std::ostringstream out;
    out << toml::toml_formatter(root, toml::format_flags::allow_unicode_strings) << '\n';
    return std::move(out).str();
}
} // namespace formlight::folio::schema
