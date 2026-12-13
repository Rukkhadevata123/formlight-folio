import std;
import formlight.folio.theme_schema;

namespace
{
using namespace formlight::folio::schema;

void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

Schema valid(std::string_view source)
{
    auto result = parse(source);
    if (!result)
    {
        const auto& [pos, field, message] = result.error();
        throw std::runtime_error(std::format("{}:{}: {}: {}", pos.line, pos.column, field, message));
    }
    return std::move(*result);
}

void error_at(std::string_view source, std::size_t line, std::size_t column,
              std::string_view field, std::string_view reason)
{
    const auto result = parse(source);
    if (result)
        throw std::runtime_error(std::format("expected a failure for [{}]", source));
    const auto& [pos, path, message] = result.error();
    if (pos.line != line || pos.column != column || path != field || !message.contains(reason))
        throw std::runtime_error(std::format("for [{}] expected {}:{}: {}: {}, got {}:{}: {}: {}",
            source, line, column, field, reason, pos.line, pos.column, path, message));
}

void owned_fields()
{
    // Destroy both the original input and the TOML nodes before reading any of the resulting strings.
    const auto schema = valid(std::string(R"([Typography.line-height]
type = "number"
default = 1.8
min = 1
max = 3.0
css_variable = "--line-height"
description = "第一行\n\"line height\" \\ 排版"

[layout.width]
type = "integer"
min = 0
max = 1440
default = 1440
css_variable = "--content-max"
unit = "px"

[layout.header]
type = "enum"
values = ["sticky", "static", "fixed"]
default = "static"

[features.progress]
type = "boolean"
default = false
)"));
    const auto& groups = schema.groups;
    require(groups.size() == 3 && groups[0].name.key == "Typography" && groups[0].name.cpp_name == "typography" &&
            groups[1].name.key == "features" && groups[2].name.key == "layout", "unexpected group order or spelling");
    const auto& line = groups[0].fields.at(0);
    const auto& height = std::get<Numeric<double>>(line.type);
    require(line.name.key == "line-height" && line.name.cpp_name == "line_height" &&
            line.name.position.line == 1 && line.name.position.column == 13 &&
            line.description == "第一行\n\"line height\" \\ 排版", "lost field metadata");
    require(height.minimum == 1.0 && height.maximum == 3.0 && height.default_value == 1.8 &&
            height.css && height.css->variable == "--line-height" && height.css->unit == CssUnit::none &&
            height.css->position.line == 6, "unexpected number or unitless binding");
    require(!std::get<Boolean>(groups[1].fields.at(0).type).default_value, "lost false default");
    const auto& header = std::get<Enumeration>(groups[2].fields.at(0).type);
    require(header.default_value == "static" && header.values.size() == 3 && header.values[0].key == "sticky" &&
            header.values[1].cpp_name == "value_static" && header.values[2].key == "fixed", "unexpected enum");
    const auto& width = std::get<Numeric<std::int64_t>>(groups[2].fields.at(1).type);
    require(width.default_value == 1440 && width.minimum == 0 && width.maximum == 1440 &&
            width.css && width.css->variable == "--content-max" && width.css->unit == CssUnit::px, "unexpected width");

    const auto text = dump(schema);
    const auto copy = valid(text);
    require(text == dump(copy) && copy.groups.at(0).fields.at(0).description == line.description,
            "escaped descriptions must survive a round trip");
    const auto output = generate(schema);
    require(output.options.contains("ThemeOption<double> line_height{1.8}") &&
            output.options.contains("Header::value_static") && output.reader.contains("group == \"Typography\"") &&
            output.reader.contains("field.key == \"line-height\""), "generated code lost the C++ or TOML spelling");
    require(output.defaults == "    --line-height: 1.8;\n    --content-max: 1440px;\n", "unexpected generated CSS defaults");
    auto edited = schema;
    edited.groups.front().fields.front().description = "*/\n#error \"提示\"\\\n:root { --danger: 42; }";
    const auto other = generate(edited);
    require(output.options == other.options && output.reader == other.reader &&
            output.defaults == other.defaults && output.css == other.css, "free text leaked into generated C++ or CSS");
    edited.groups.front().fields.front().description = "A|B\n<script>";
    const auto docs = reference(edited);
    require(docs.markdown.contains("Typography.line-height") && docs.markdown.contains("A&#124;B &lt;script>") &&
            docs.example.contains("[Typography]\nline-height = 1.8\n") && !docs.example.contains("<script>") &&
            docs.json_schema.contains("A|B\\n<script>"), "reference lost field spelling or leaked unescaped text");
}

void stable_output()
{
    const auto ordered = valid("[a.b]\ntype='number'\nmin=0\ndefault=0.5\n[a.c]\ntype='integer'\ndefault=1\n"
                               "[z.d]\ntype='boolean'\ndefault=true");
    const auto shuffled = valid("\xef\xbb\xbf# example\r\n[z]\r\nd = { default = true, type = 'boolean' }\r\n"
                                "[a.c]\r\ndefault = 0x1\r\ntype = 'integer'\r\n"
                                "[a.b]\r\ndefault=0.50\r\ntype='number'\r\nmin=0.0");
    require(dump(ordered) == dump(shuffled), "position, formatting or declaration order changed the output");
    for (auto unit : {"px", "rem", "em", "%", "ms"})
    {
        const auto schema = valid(std::format("[a.b]\ntype='integer'\ndefault=0\ncss_variable='--x'\nunit='{}'", unit));
        const auto& value = std::get<Numeric<std::int64_t>>(schema.groups.at(0).fields.at(0).type);
        require(value.css && css_suffix(value.css->unit) == unit, "lost CSS unit");
        const auto result = generate(schema);
        require(result.defaults == std::format("    --x: 0{};\n", unit) &&
                result.css.contains(std::format("--x: {{}}{};", unit)), "default and override units differ");
    }
    const auto bounds = valid("[a.b]\ntype='integer'\nmin=-9223372036854775808\ndefault=-9223372036854775808\n"
                              "max=9223372036854775807");
    const auto& spec = std::get<Numeric<std::int64_t>>(bounds.groups.at(0).fields.at(0).type);
    require(spec.minimum == std::numeric_limits<std::int64_t>::min() && spec.default_value == *spec.minimum &&
            spec.maximum == std::numeric_limits<std::int64_t>::max() && !spec.css, "integer precision loss");
    const auto result = generate(bounds);
    require(result.options.contains("std::numeric_limits<std::int64_t>::min()") &&
            result.reader.contains("9223372036854775807") && result.defaults.empty(), "unsafe integer literal or stray CSS");
}

void structure()
{
    error_at("", 1, 1, "<schema>", "at least one");
    error_at("bad = 1", 1, 1, "bad", "group");
    error_at("[a]", 1, 2, "a", "nonempty");
    error_at("[a]\nb = true", 2, 1, "a.b", "table");
    error_at("[a.b]\ntype='boolean'\ndefault=true\n[a.b.other]", 4, 6, "a.b.other", "also be a group");
    error_at("[a.b.c]\ntype='boolean'\ndefault=true", 1, 6, "a.b.c", "group.field");
    error_at("[a.b]\ndefault=1", 1, 1, "a.b.type", "missing");
    error_at("[a.b]\ntpye='integer'\ndefault=1", 2, 1, "a.b.tpye", "unknown");
    error_at("[a.b]\ntype='integer'\ndefault 1380", 3, 9, "a.b.default", "expected '='");
    error_at("[a.b]\ntype='enum'\ndefault='x'\nvalues=[\n'x',\n'y'\n", 6, 5, "a.b.values", "end-of-file");
    error_at("[a.b]\ntype='integer'", 1, 1, "a.b.default", "missing");
    error_at("[a.b]\ntype='string'", 2, 6, "a.b.type", "expected");
    error_at("[a.b]\ntype='integer'\ndefault=1\n  descripton='test'", 4, 3, "a.b.descripton", "unknown");
    error_at("[a.b]\ntype='integer'\ndefault=1\ndescription=false", 4, 13, "a.b.description", "string");
    error_at("[a.b]\ntype='boolean'\ndefault=1", 3, 9, "a.b.default", "boolean");
    error_at("[a.b]\ntype='boolean'\ndefault=false\nmin=0", 4, 1, "a.b.min", "unknown");
    error_at("[a.b]\ntype='boolean'\ndefault=false\ncss_variable='--x'", 4, 1, "a.b.css_variable", "unknown");
    error_at("[a.b]\ntype='number'\nvalues=[]", 3, 1, "a.b.values", "unknown");
    error_at("\xef\xbb\xbf[layout]\r\nwidth={description='📖',type='number',default=false}",
             2, 47, "layout.width.default", "number");
}

void names()
{
    error_at("[hero.title]\ntype='boolean'\ndefault=true", 1, 2, "hero", "manual theme reader");
    for (const auto* group : {"theme", "Theme", "THEME"})
        error_at(std::format("[{}.enabled]\ntype='boolean'\ndefault=true", group), 1, 2, group, "ThemeOptions");
    const auto fonts = valid("[text.face]\ntype='font'\ndefault=''\ncss_variable='--font-body'");
    const auto generated = generate(fonts);
    require(dump(valid(dump(fonts))) == dump(fonts) &&
            generated.options.contains("std::optional<FontFamily>") &&
            generated.reader.contains("field.font(options.text.face)") &&
            generated.defaults == "    --font-body: var(--font-body-fallback);\n" &&
            generated.css.contains("family->css()"), "font binding did not survive generation");
    error_at("[a.b]\ntype='font'\ndefault='test'", 3, 9, "a.b.default", "empty string");
    error_at("[a.b]\ntype='font'\ndefault=''", 1, 1, "a.b.css_variable", "missing");
    error_at("[a.b]\ntype='font'\ndefault=''\nunit='px'", 4, 1, "a.b.unit", "unknown");
    error_at("[a.b]\ntype='font'\ndefault=''\ncss_variable='--x'\n[a.c]\ntype='number'\ndefault=1\ncss_variable='--x'",
             8, 14, "a.c.css_variable", "conflicts");

    const auto ids = valid("[appearance.selected]\ntype='identifier'\ndefault='Sea-blue_2'");
    require(std::get<Identifier>(ids.groups.front().fields.front().type).default_value == "Sea-blue_2" &&
            dump(valid(dump(ids))) == dump(ids), "identifier was not preserved");
    const auto output = generate(ids);
    require(output.options.contains("ThemeOption<std::string> selected{\"Sea-blue_2\"}") &&
            output.reader.contains("field.identifier(options.appearance.selected)") && output.defaults.empty(),
            "identifier must be an owning, non-CSS option");
    for (auto bad : {"0", "''", "'a b'", "'a\"b'", "'a;b'", "'_first'"})
        error_at(std::format("[a.b]\ntype='identifier'\ndefault={}", bad), 3, 9, "a.b.default", "identifier");
    error_at("[a.b]\ntype='identifier'\ndefault='ok'\ncss_variable='--x'", 4, 1, "a.b.css_variable", "unknown");
    for (const auto* name : {"2d", "_X", "a.b", "x/y", "宽度", "bad key"})
        error_at(std::format("[a.'{}']", name), 1, 4, std::format("a.{}", name), "expected");
    for (const auto* name : {"co-await", "class", "new", "xor_eq", "Module", "a__b", "a--b"})
        error_at(std::format("[{}.b]", name), 1, 2, name, "reserved");
    error_at("[a.private]", 1, 4, "a.private", "reserved");
    error_at("[a.b_c]\ntype='boolean'\ndefault=true\n[a.b-c]\ntype='boolean'\ndefault=false",
             4, 4, "a.b-c", "conflicts with a.b_c at 1:4");
    error_at("[Aa.b]\ntype='boolean'\ndefault=true\n[aa.c]\ntype='boolean'\ndefault=false",
             4, 2, "aa", "conflicts with Aa at 1:2");
}

void ranges_and_bindings()
{
    for (const auto* bad : {"false", "1.0", "'1'"})
        error_at(std::format("[a.b]\ntype='integer'\ndefault={}", bad), 3, 9, "a.b.default", "integer");
    error_at("[a.b]\ntype='integer'\ndefault=1\nmin=2\nmax=1", 5, 5, "a.b.max", "min");
    error_at("[a.b]\ntype='integer'\ndefault=-1\nmin=0", 3, 9, "a.b.default", "at least 0");
    error_at("[a.b]\ntype='number'\ndefault=0.5\nmax=0.4", 3, 9, "a.b.default", "at most 0.4");
    for (const auto* bad : {"nan", "+inf", "-inf", "true", "'1'", "9007199254740993"})
        error_at(std::format("[a.b]\ntype='number'\ndefault={}", bad), 3, 9, "a.b.default", "finite");
    error_at("[a.b]\ntype='number'\ndefault=1\nmin=-inf", 4, 5, "a.b.min", "finite");
    error_at("[a.b]\ntype='number'\ndefault=1\nmax=nan", 4, 5, "a.b.max", "finite");
    error_at("[a.b]\ntype='integer'\ndefault=1\nunit='px'", 4, 6, "a.b.unit", "requires");
    for (const auto* bad : {"'--'", "'width'", "'--x:0;--y'", "'--a b'", "false"})
        error_at(std::format("[a.b]\ntype='number'\ndefault=1\ncss_variable={}", bad),
                 4, 14, "a.b.css_variable", "CSS");
    for (const auto* bad : {"''", "'PX'", "'px;}'", "42"})
        error_at(std::format("[a.b]\ntype='number'\ndefault=1\ncss_variable='--x'\nunit={}", bad),
                 5, 6, "a.b.unit", "expected");
    error_at("[z.a]\ntype='number'\ndefault=1\ncss_variable='--x'\n[a.b]\ntype='integer'\ndefault=1\ncss_variable='--x'",
             8, 14, "a.b.css_variable", "conflicts with z.a.css_variable at 4:14");
}

void enums()
{
    error_at("[a.b]\ntype='enum'\ndefault='x'", 1, 1, "a.b.values", "nonempty");
    error_at("[a.b]\ntype='enum'\ndefault='x'\nvalues=[]", 4, 8, "a.b.values", "nonempty");
    error_at("[a.b]\ntype='enum'\ndefault='x'\nvalues=['y']", 3, 9, "a.b.default", "listed");
    error_at("[a.b]\ntype='enum'\ndefault='x'\nvalues=['x', 42]", 4, 14, "a.b.values[1]", "expected");
    error_at("[a.b]\ntype='enum'\ndefault='x'\nvalues=['x', 'x']", 4, 14, "a.b.values[1]", "conflicts");
    error_at("[a.b]\ntype='enum'\ndefault='x-y'\nvalues=['x-y', 'x_y']", 4, 16, "a.b.values[1]", "conflicts");
}
}

int main()
{
    try
    {
        owned_fields();
        stable_output();
        structure();
        names();
        ranges_and_bindings();
        enums();
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
