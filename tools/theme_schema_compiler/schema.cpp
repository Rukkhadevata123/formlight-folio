module;
#include <toml++/toml.hpp>

module formlight.folio.theme_schema;
import formlight.folio.source_text;
import std;

namespace formlight::folio::schema
{
namespace
{
struct Source
{
    std::string_view text;

    SourcePosition position(toml::source_position pos) const
    {
        return {pos.line, utf16_column(text, pos.line, pos.column)};
    }

    // A syntax error has no TOML tree. Retain the nearest table and assignment for the diagnostic.
    std::string syntax_context(std::size_t line) const
    {
        std::string_view table;
        std::string_view attribute;
        std::size_t offset = 0;
        for (std::size_t i = 1; i <= line && offset < text.size(); ++i)
        {
            auto row = trim_ascii_space(next_line(text, offset));
            if (row.empty() || row.starts_with('#'))
                continue;
            if (row.starts_with('['))
            {
                row.remove_prefix(1);
                table = trim_ascii_space(row.substr(0, row.find_first_of("]#")));
                attribute = {};
            }
            else if (const auto end = row.find('='); end != row.npos)
                attribute = trim_ascii_space(row.substr(0, end));
            else if (i == line)
            {
                // A missing '=' should not blame the previous assignment.
                const auto key = row.substr(0, row.find_first_of(" \t:"));
                if (valid_theme_id(key))
                    attribute = key;
            }
        }
        if (table.empty())
            return attribute.empty() ? "<schema>" : std::string(attribute);
        return attribute.empty() ? std::string(table) : std::format("{}.{}", table, attribute);
    }
};

bool reserved(std::string_view name)
{
    static constexpr std::string_view keywords[]{
        "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor", "bool", "break",
        "case", "catch", "char", "char8_t", "char16_t", "char32_t", "class", "compl", "concept", "const",
        "consteval", "constexpr", "constinit", "const_cast", "continue", "co_await", "co_return", "co_yield",
        "decltype", "default", "delete", "do", "double", "dynamic_cast", "else", "enum", "explicit", "export",
        "extern", "false", "float", "for", "friend", "goto", "if", "import", "inline", "int", "long", "module",
        "mutable", "namespace", "new", "noexcept", "not", "not_eq", "nullptr", "operator", "or", "or_eq",
        "private", "protected", "public", "register", "reinterpret_cast", "requires", "return", "short",
        "signed", "sizeof", "static", "static_assert", "static_cast", "struct", "switch", "template", "this",
        "thread_local", "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned",
        "using", "virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq"
    };
    return name.contains("__") || std::ranges::contains(keywords, name);
}

struct Declaration
{
    SourcePosition position;
    std::string path;
};

using Declarations = std::map<std::string, Declaration>;

std::expected<void, Diagnostic> declare(Declarations& names, const std::string& name, Declaration current)
{
    const auto [it, inserted] = names.try_emplace(name, std::move(current));
    if (inserted)
        return {};

    // toml++ traverses keys lexically. Always diagnose the later declaration in the source.
    const auto& previous = it->second;
    const auto earlier = [](const Declaration& a, const Declaration& b) {
        return std::tie(a.position.line, a.position.column) < std::tie(b.position.line, b.position.column);
    };
    const auto& [first, second] = std::minmax(current, previous, earlier);
    return std::unexpected(Diagnostic{second.position, second.path,
        std::format("'{}' conflicts with {} at {}:{}", name, first.path, first.position.line, first.position.column)});
}

std::expected<Name, Diagnostic> read_name(Declarations& names, std::string_view key, Declaration location,
                                          std::string_view prefix = {})
{
    if (!valid_theme_id(key))
        return std::unexpected(Diagnostic{location.position, location.path, "expected [A-Za-z][A-Za-z0-9_-]*"});
    std::string cpp_name(prefix);
    for (char c : key)
    {
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
        cpp_name += c == '-' ? '_' : c;
    }
    if (reserved(cpp_name))
        return std::unexpected(Diagnostic{location.position, location.path,
                                          std::format("'{}' is a reserved C++ name", cpp_name)});
    const auto position = location.position;
    if (auto result = declare(names, cpp_name, std::move(location)); !result)
        return std::unexpected(std::move(result.error()));
    return Name{std::string(key), std::move(cpp_name), position};
}

constexpr std::pair<std::string_view, CssUnit> units[]{
    {"px", CssUnit::px}, {"rem", CssUnit::rem}, {"em", CssUnit::em}, {"%", CssUnit::percent}, {"ms", CssUnit::ms}
};

struct FieldReader
{
    Source source;
    const toml::table& table;
    std::string path;

    std::unexpected<Diagnostic> error(std::string_view attribute, std::string message) const
    {
        const auto* node = table.get(attribute);
        const auto pos = node ? node->source().begin : table.source().begin;
        return std::unexpected(Diagnostic{source.position(pos), std::format("{}.{}", path, attribute), std::move(message)});
    }

    std::expected<CssBinding, Diagnostic> binding(const toml::node& node, Declarations& variables) const
    {
        const auto variable = node.value_exact<std::string_view>();
        if (!variable || !variable->starts_with("--") || !valid_theme_id(variable->substr(2)))
            return error("css_variable", "expected a CSS custom property matching --[A-Za-z][A-Za-z0-9_-]*");
        CssBinding css{std::string(*variable), CssUnit::none, source.position(node.source().begin)};
        if (const auto* unit = table.get("unit"))
        {
            const auto suffix = unit->value_exact<std::string_view>();
            const auto found = std::ranges::find_if(units, [&](const auto& entry) { return entry.first == suffix; });
            if (found == std::end(units))
                return error("unit", "expected px, rem, em, % or ms");
            css.unit = found->second;
        }
        if (auto result = declare(variables, css.variable, {css.position, path + ".css_variable"}); !result)
            return std::unexpected(std::move(result.error()));
        return css;
    }

    template<class T>
    std::expected<T, Diagnostic> number(std::string_view key) const
    {
        const auto& node = table.at(key);
        if constexpr (std::same_as<T, std::int64_t>)
        {
            if (const auto value = node.value_exact<T>())
                return *value;
            return error(key, "expected an integer");
        }
        else
        {
            // Check the TOML kind before requesting a numeric conversion.
            if (node.is_number())
            {
                if (const auto value = node.value<double>(); value && std::isfinite(*value))
                    return *value;
            }
            return error(key, "expected a finite number (integer inputs must be within ±2^53)");
        }
    }

    template<class T>
    std::expected<FieldType, Diagnostic> numeric(Declarations& variables) const
    {
        Numeric<T> spec;
        auto value = number<T>("default");
        if (!value)
            return std::unexpected(std::move(value.error()));
        spec.default_value = *value;
        for (const std::string_view key : {"min", "max"})
        {
            if (!table.contains(key))
                continue;
            auto limit = number<T>(key);
            if (!limit)
                return std::unexpected(std::move(limit.error()));
            if (key == "min")
                spec.minimum = *limit;
            else
                spec.maximum = *limit;
        }
        if (spec.minimum && spec.maximum && *spec.minimum > *spec.maximum)
            return error("max", "max must be greater than or equal to min");
        if (spec.minimum && spec.default_value < *spec.minimum)
            return error("default", std::format("must be at least {}", *spec.minimum));
        if (spec.maximum && spec.default_value > *spec.maximum)
            return error("default", std::format("must be at most {}", *spec.maximum));

        if (const auto* variable = table.get("css_variable"))
        {
            auto css = binding(*variable, variables);
            if (!css)
                return std::unexpected(std::move(css.error()));
            spec.css = std::move(*css);
        }
        else if (table.contains("unit"))
            return error("unit", "requires css_variable");
        return spec;
    }

    std::expected<FieldType, Diagnostic> enumeration() const
    {
        const auto* items = table.get_as<toml::array>("values");
        if (!items || items->empty())
            return error("values", "expected a nonempty array of enum names");
        Enumeration spec;
        Declarations names;
        for (const auto& item : *items)
        {
            const auto key = item.value_exact<std::string_view>().value_or("");
            const auto position = source.position(item.source().begin);
            // The prefix allows public values such as "static" without generating a C++ keyword.
            auto name = read_name(names, key, {position, std::format("{}.values[{}]", path, spec.values.size())}, "value_");
            if (!name)
                return std::unexpected(std::move(name.error()));
            spec.values.push_back(std::move(*name));
        }
        const auto key = table.at("default").value_exact<std::string_view>();
        if (!key || !std::ranges::contains(spec.values, *key, &Name::key))
            return error("default", "expected a string listed in values");
        spec.default_value = *key;
        return spec;
    }

    std::expected<FieldType, Diagnostic> read_type(Declarations& variables) const
    {
        const auto type = table["type"].value_exact<std::string_view>();
        const bool is_numeric = type == "integer" || type == "number";
        if (table.contains("type") && !is_numeric && type != "boolean" && type != "enum" &&
            type != "identifier" && type != "font")
            return error("type", "expected integer, number, boolean, enum, identifier or font");

        // Check misspelled attributes before reporting a missing type or default.
        for (const auto& [key, value] : table)
        {
            if (value.is_table())
                return std::unexpected(Diagnostic{source.position(key.source().begin), std::format("{}.{}", path, key.str()),
                    "expected [group.field], a field cannot also be a group"});
            if (key == "type" || key == "default" || key == "description" ||
                ((!type || type == "enum") && key == "values") ||
                (type == "font" && key == "css_variable") ||
                ((!type || is_numeric) && (key == "min" || key == "max" || key == "css_variable" || key == "unit")))
                continue;
            return std::unexpected(Diagnostic{source.position(key.source().begin), std::format("{}.{}", path, key.str()),
                type ? std::format("unknown attribute for {}", *type) : "unknown attribute"});
        }
        if (!type)
            return error("type", "missing required attribute");
        if (!table.contains("default"))
            return error("default", "missing required attribute");

        if (type == "integer")
            return numeric<std::int64_t>(variables);
        if (type == "number")
            return numeric<double>(variables);
        if (type == "enum")
            return enumeration();
        if (type == "font")
        {
            if (table.at("default").value_exact<std::string_view>() != "")
                return error("default", "expected an empty string to use the built-in font stack");
            const auto* variable = table.get("css_variable");
            if (!variable)
                return error("css_variable", "missing required attribute");
            auto css = binding(*variable, variables);
            if (!css)
                return std::unexpected(std::move(css.error()));
            return Font{std::move(*css)};
        }
        if (type == "identifier")
        {
            const auto id = table.at("default").value_exact<std::string_view>();
            if (!id || !valid_theme_id(*id))
                return error("default", "expected an identifier matching [A-Za-z][A-Za-z0-9_-]*");
            return Identifier{std::string(*id)};
        }
        const auto value = table.at("default").value_exact<bool>();
        if (!value)
            return error("default", "expected a boolean");
        return Boolean{*value};
    }
};

std::expected<Schema, Diagnostic> read_schema(Source source, const toml::table& root)
{
    if (root.empty())
        return std::unexpected(Diagnostic{{}, "<schema>", "expected at least one [group.field] table"});

    Schema schema;
    Declarations groups;
    Declarations variables;
    // TOML tables iterate in key order. Enum arrays retain their declared order.
    for (const auto& [key, node] : root)
    {
        auto name = read_name(groups, key.str(), {source.position(key.source().begin), std::string(key.str())});
        if (!name)
            return std::unexpected(std::move(name.error()));
        if (is_manual_group(name->key))
            return std::unexpected(Diagnostic{name->position, name->key, "already handled by the manual theme reader"});
        // The nested type for this group would have the same name as its enclosing struct.
        if (name->cpp_name == "theme")
            return std::unexpected(Diagnostic{name->position, name->key, "group type conflicts with ThemeOptions"});
        const auto* members = node.as_table();
        if (!members || members->empty())
            return std::unexpected(Diagnostic{name->position, name->key, "expected a nonempty group of [group.field] tables"});

        Group group{std::move(*name), {}};
        Declarations fields;
        for (const auto& [member, value] : *members)
        {
            const auto path = std::format("{}.{}", key.str(), member.str());
            const auto position = source.position(member.source().begin);
            const auto* table = value.as_table();
            if (!table)
                return std::unexpected(Diagnostic{position, path, "expected a [group.field] table, a group cannot also be a field"});
            auto field = read_name(fields, member.str(), {position, path});
            if (!field)
                return std::unexpected(std::move(field.error()));

            const FieldReader reader{source, *table, path};
            auto type = reader.read_type(variables);
            if (!type)
                return std::unexpected(std::move(type.error()));
            Field result{std::move(*field), std::move(*type), {}};
            if (const auto* description = table->get("description"))
            {
                const auto text = description->value_exact<std::string_view>();
                if (!text)
                    return reader.error("description", "expected a string");
                result.description = *text;
            }
            group.fields.push_back(std::move(result));
        }
        schema.groups.push_back(std::move(group));
    }
    return schema;
}
} // namespace

std::string_view css_suffix(CssUnit unit)
{
    for (const auto& [suffix, value] : units)
        if (value == unit)
            return suffix;
    return {};
}

std::expected<Schema, Diagnostic> parse(std::string_view source)
{
    if (source.starts_with("\xef\xbb\xbf"))
        source.remove_prefix(3);
    const Source input{source};
    try
    {
        return read_schema(input, toml::parse(source));
    }
    catch (const toml::parse_error& error)
    {
        const auto position = input.position(error.source().begin);
        return std::unexpected(Diagnostic{position, input.syntax_context(position.line), std::string(error.description())});
    }
}
} // namespace formlight::folio::schema
