export module formlight.folio.theme_schema;

import formlight.folio.source_text;
import std;

namespace formlight::folio::schema
{
export struct Diagnostic
{
    SourcePosition position;
    std::string field;
    std::string message;
};

export struct Name
{
    std::string key;
    std::string cpp_name;
    SourcePosition position;
};

export enum class CssUnit { none, px, rem, em, percent, ms };

export struct CssBinding
{
    std::string variable;
    CssUnit unit = CssUnit::none;
    SourcePosition position;
};

export template<class T>
struct Numeric
{
    T default_value{};
    std::optional<T> minimum;
    std::optional<T> maximum;
    std::optional<CssBinding> css;
};

export struct Boolean
{
    bool default_value;
};

export struct Enumeration
{
    std::string default_value;
    std::vector<Name> values;
};

export struct Identifier
{
    std::string default_value;
};

export struct Font
{
    CssBinding css;
};

export using FieldType = std::variant<Numeric<std::int64_t>, Numeric<double>, Boolean, Enumeration, Identifier, Font>;

export struct Field
{
    Name name;
    FieldType type;
    std::string description;
};

export struct Group
{
    Name name;
    std::vector<Field> fields;
};

export struct Schema
{
    std::vector<Group> groups;
};

export struct GeneratedTheme
{
    std::string options, reader, css, defaults;
};

export struct ThemeReference
{
    std::string markdown, example, json_schema;
};

bool is_manual_group(std::string_view key);
export std::expected<Schema, Diagnostic> parse(std::string_view source);
export std::string dump(const Schema& schema);
export GeneratedTheme generate(const Schema& schema);
export ThemeReference reference(const Schema& schema);
export std::string_view css_suffix(CssUnit unit);
} // namespace formlight::folio::schema
