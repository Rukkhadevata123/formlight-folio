module formlight.folio.theme_schema;
import std;

namespace formlight::folio::schema
{
namespace
{
std::string type_name(const Name& name)
{
    auto type = name.cpp_name;
    type.front() = static_cast<char>(type.front() - 'a' + 'A');
    return type;
}

std::string literal(std::int64_t value)
{
    // The positive magnitude of INT64_MIN is not a signed decimal literal.
    if (value == std::numeric_limits<std::int64_t>::min())
        return "std::numeric_limits<std::int64_t>::min()";
    return std::format("{}", value);
}

std::string literal(double value)
{
    auto text = std::format("{}", value);
    if (text.find_first_of(".eE") == text.npos)
        text += ".0";
    return text;
}

template<class T>
std::string bound(std::optional<T> value)
{
    return value ? literal(*value) : "std::nullopt";
}

// Only validated identifiers, CSS bindings and typed values enter the generated sources.
// Descriptions are free text and belong to documentation, never to C++ or CSS.
struct FieldEmitter
{
    GeneratedTheme& out;
    const Name& name;
    std::string_view member;
    std::string_view group_type;

    void option(std::string_view type, std::string_view initial) const
    {
        out.options += std::format("        ThemeOption<{}> {}{{{}}};\n", type, name.cpp_name, initial);
    }

    void operator()(Boolean spec) const
    {
        option("bool", spec.default_value ? "true" : "false");
        out.reader += std::format("field.boolean(options.{});\n", member);
    }

    void operator()(const Identifier& spec) const
    {
        option("std::string", std::format("\"{}\"", spec.default_value));
        out.reader += std::format("field.identifier(options.{});\n", member);
    }

    void operator()(const Font& spec) const
    {
        option("std::optional<FontFamily>", "std::nullopt");
        out.reader += std::format("field.font(options.{});\n", member);
        out.defaults += std::format("    {0}: var({0}-fallback);\n", spec.css.variable);
        out.css += std::format("    if (const auto& family = options.{0}.value)\n"
                               "        css += std::format(\"    {1}: {{}}, var({1}-fallback);\\n\", family->css());\n",
                               member, spec.css.variable);
    }

    void operator()(const Enumeration& spec) const
    {
        const auto type = type_name(name);
        out.options += std::format("        enum class {} {{ ", type);
        out.reader += std::format("field.enumeration(options.{}, {{\n", member);
        std::string_view initial, separator;
        for (const auto& value : spec.values)
        {
            if (value.key == spec.default_value)
                initial = value.cpp_name;
            out.options += separator;
            out.options += value.cpp_name;
            separator = ", ";
            out.reader += std::format("                    {{\"{}\", ThemeOptions::{}::{}::{}}},\n",
                                      value.key, group_type, type, value.cpp_name);
        }
        out.options += " };\n";
        option(type, std::format("{}::{}", type, initial));
        out.reader += "                });\n";
    }

    template<class T>
    void operator()(const Numeric<T>& spec) const
    {
        option(std::same_as<T, double> ? "double" : "std::int64_t", literal(spec.default_value));
        out.reader += std::format("field.number(options.{}, {}, {});\n", member, bound(spec.minimum), bound(spec.maximum));
        if (!spec.css)
            return;
        const auto suffix = css_suffix(spec.css->unit);
        out.defaults += std::format("    {}: {}{};\n", spec.css->variable, spec.default_value, suffix);
        out.css += std::format("    if (options.{0}.value != defaults.{0}.value)\n"
                               "        css += std::format(\"    {1}: {{}}{2};\\n\", options.{0}.value);\n",
                               member, spec.css->variable, suffix);
    }
};
} // namespace

GeneratedTheme generate(const Schema& schema)
{
    GeneratedTheme out;
    out.options = R"(export module formlight.folio.theme_options;
export import formlight.folio.font_family;
import std;

namespace formlight::folio
{
export template<class T>
struct ThemeOption
{
    T value;
    bool specified = false;
};

export struct ThemeOptions
{
)";
    out.reader = R"(module;
#include <toml++/toml.hpp>

module formlight.folio.theme_reader;
import std;

namespace formlight::folio
{
FieldResult read_theme_group(const ConfigFile& file, const toml::key& group, const toml::node& node,
                             ThemeOptions& options)
{
)";
    out.css = R"(module formlight.folio.theme_options;
import std;

namespace formlight::folio
{
std::string theme_css(const ThemeOptions& options)
{
    const ThemeOptions defaults{};
    std::string css;
)";
    for (const auto& group : schema.groups)
    {
        const auto type = type_name(group.name) + "Options";
        out.options += std::format("    struct {}\n    {{\n", type);
        out.reader += std::format("    if (group == \"{}\")\n"
                                  "        return read_group(file, group, node, [&](const ThemeField& field) -> FieldResult {{\n",
                                  group.name.key);
        for (const auto& field : group.fields)
        {
            out.reader += std::format("            if (field.key == \"{}\")\n                return ", field.name.key);
            const auto member = group.name.cpp_name + "." + field.name.cpp_name;
            std::visit(FieldEmitter{out, field.name, member, type}, field.type);
        }
        out.options += std::format("    }} {};\n", group.name.cpp_name);
        out.reader += "            return field.unknown();\n        });\n";
    }
    out.options += R"(};

export std::string theme_css(const ThemeOptions& options);
} // namespace formlight::folio
)";
    out.reader += R"(    return file.error_at(group.source().begin, std::format("unknown theme configuration field: {}", group.str()));
}
} // namespace formlight::folio
)";
    out.css += R"(    if (css.empty())
        return {};
    return ":root {\n" + css + "}\n";
}
} // namespace formlight::folio
)";
    return out;
}
} // namespace formlight::folio::schema
