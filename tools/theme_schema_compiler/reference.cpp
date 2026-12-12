module;
#include <nlohmann/json.hpp>

module formlight.folio.theme_schema;
import std;

namespace formlight::folio::schema
{
namespace
{
using Json = nlohmann::json;
constexpr auto id_pattern = "^[A-Za-z][A-Za-z0-9_-]*$";

Json table(Json properties)
{
    return {{"type", "object"}, {"properties", std::move(properties)}, {"additionalProperties", false}};
}

Json text(std::string_view description)
{
    return {{"type", "string"}, {"description", description}};
}

Json nonempty(std::string_view description)
{
    auto property = text(description);
    property["minLength"] = 1;
    return property;
}

Json array_of(Json item)
{
    return {{"type", "array"}, {"items", std::move(item)}};
}

// Keep the non-scalar part aligned with site/config/theme/theme_config.cpp.
// A pack may supply a profile name or the other half of a button. Navigation arrays replace as a whole.
const Json& manual_properties()
{
    static const auto properties = [] {
        auto button = table({{"text", nonempty("按钮文字")}, {"link", nonempty("站内路径或 HTTP(S) 地址")}});
        auto link = button;
        link["required"] = {"text", "link"};
        link["properties"]["text"] = nonempty("链接文字");
        const auto links = array_of(std::move(link));

        const auto hue = Json{{"type", "number"}, {"minimum", 0}, {"maximum", 360}, {"description", "色相角度"}};
        auto palette = table({
            {"id", {{"type", "string"}, {"pattern", id_pattern}, {"description", "同一文件内唯一的配色 ID"}}},
            {"name", nonempty("配色菜单中的名称")},
            {"hue", hue}, {"tertiary_hue", hue},
            {"chroma", {{"type", "number"}, {"minimum", 0}, {"maximum", 0.4}, {"description", "浅色主色的色度"}}}
        });
        palette["required"] = {"id", "name", "hue", "chroma", "tertiary_hue"};

        const auto background = table({
            {"mode", {{"type", "string"}, {"enum", {"none", "image", "bing"}}, {"default", "none"},
                      {"description", "使用主题色、自选图片或必应每日背景"}}},
            {"image", text("图片路径或 HTTP(S) 地址，image 模式下必填")}
        });
        return Json{
            {"footer", text("页脚文字")},
            {"sidebar", links},
            {"brand", table({{"text", text("顶栏站名")}, {"image", text("顶栏图标")}})},
            {"hero", table({
                {"title", text("首页横幅标题")}, {"description", text("首页横幅说明")},
                {"image", text("横幅配图")}, {"background", background}, {"button", std::move(button)},
                {"full_screen", {{"type", "boolean"}, {"default", false}, {"description", "使用全屏横幅"}}}
            })},
            {"feed", table({{"title", nonempty("首页列表标题，默认为「最新文章」")}})},
            {"profile", table({
                {"name", nonempty("资料卡名称，合并后必填")}, {"avatar", text("头像")},
                {"description", text("简短介绍")}, {"bio", text("详细介绍")}, {"links", links}
            })},
            {"assets", table({
                {"stylesheets", array_of(nonempty("相对于 static/ 的 .css 路径"))},
                {"scripts", array_of(nonempty("相对于 static/ 的可信 .js 路径"))}
            })},
            {"palette", array_of(std::move(palette))}
        };
    }();
    return properties;
}

struct Entry
{
    Json property;
    std::string_view type;
    std::string choices;
    const CssBinding* css = nullptr;
};

Entry describe(Boolean spec)
{
    return {{{"type", "boolean"}, {"default", spec.default_value}}, "布尔值", "true / false"};
}

Entry describe(const Identifier& spec)
{
    return {{{"type", "string"}, {"pattern", id_pattern}, {"default", spec.default_value}}, "字符串", "英文字母开头的 ID"};
}

Entry describe(const Font& spec)
{
    // The empty IR sentinel is not a legal value in a site's theme.toml.
    return {{{"type", "string"}, {"minLength", 1}, {"pattern", R"(^[^,;{}()<>\u0000-\u001f\u007f]+$)"}},
            "字符串", "单个字体族名", &spec.css};
}

Entry describe(const Enumeration& spec)
{
    auto values = Json::array();
    std::string choices;
    for (const auto& value : spec.values)
    {
        values.push_back(value.key);
        if (!choices.empty())
            choices += " / ";
        choices += value.key;
    }
    return {{{"type", "string"}, {"enum", std::move(values)}, {"default", spec.default_value}}, "枚举", std::move(choices)};
}

template<class T>
Entry describe(const Numeric<T>& spec)
{
    constexpr bool integer = std::same_as<T, std::int64_t>;
    Json property{{"type", integer ? "integer" : "number"}, {"default", spec.default_value}};
    if (spec.minimum)
        property["minimum"] = *spec.minimum;
    if (spec.maximum)
        property["maximum"] = *spec.maximum;

    std::string range;
    if (spec.minimum && spec.maximum)
        range = std::format("{}–{}", *spec.minimum, *spec.maximum);
    else if (spec.minimum)
        range = std::format("≥ {}", *spec.minimum);
    else if (spec.maximum)
        range = std::format("≤ {}", *spec.maximum);
    return {std::move(property), integer ? "整数" : "数值", std::move(range), spec.css ? &*spec.css : nullptr};
}

std::string markdown_cell(std::string_view description)
{
    std::string cell;
    for (const char c : description)
    {
        if (c == '|')
            cell += "&#124;";
        else if (c == '<')
            cell += "&lt;";
        else if (c == '&')
            cell += "&amp;";
        else if (static_cast<unsigned char>(c) < 0x20)
            cell += ' ';
        else
            cell += c;
    }
    return cell;
}

Json append_field(ThemeReference& out, const Group& group, const Field& field)
{
    auto entry = std::visit([](const auto& spec) { return describe(spec); }, field.type);
    auto& property = entry.property;
    const auto& key = field.name.key;
    const auto unit = entry.css ? css_suffix(entry.css->unit) : std::string_view{};

    // Schema defaults are numbers, booleans or validated ASCII identifiers.
    // Their JSON literals are also TOML values, including quotes around strings.
    const auto initial = property.contains("default") ? property.at("default").dump() : "内置字体栈";
    if (property.contains("default"))
        out.example += std::format("{} = {}\n", key, initial);
    else
        out.example += std::format("# {} = \"字体族名\"\n", key);

    out.markdown += std::format("| `{}.{}` | {} | `{}` | {} | {} | {} | {} |\n",
                                group.name.key, key, entry.type, initial, entry.choices.empty() ? "—" : entry.choices,
                                unit.empty() ? "—" : unit, entry.css ? "`" + entry.css->variable + "`" : "—",
                                markdown_cell(field.description));
    std::string hint = field.description;
    if (!hint.empty())
        hint += "。";
    hint += "基础值 " + initial;
    if (!entry.choices.empty())
        hint += "，取值 " + entry.choices;
    if (!unit.empty())
        hint += std::format("，单位 {}", unit);
    if (entry.css)
        hint += "，CSS 变量 " + entry.css->variable;
    property["description"] = std::move(hint);
    return std::move(property);
}
} // namespace

bool is_manual_group(std::string_view key)
{
    return manual_properties().contains(key);
}

ThemeReference reference(const Schema& schema)
{
    ThemeReference out;
    out.markdown = "# theme.toml 配置参考\n\n"
                   "只需填写要调整的字段。下表列出内置基础值，省略字段时还会继承样式包和布局预设。"
                   "范围包含两端，数值直接写数字，单位由程序添加。\n";
    out.example = "#:schema ./theme.schema.json\n"
                  "# 这是显式填写基础值的示例。按需复制字段，省略时可继承布局预设和样式包。\n";
    auto properties = manual_properties();
    for (const auto& group : schema.groups)
    {
        out.markdown += std::format("\n## [{}]\n\n", group.name.key);
        out.markdown += "| 字段 | 类型 | 基础值 | 取值 | 单位 | CSS 变量 | 用途 |\n"
                        "| --- | --- | --- | --- | --- | --- | --- |\n";
        out.example += std::format("\n[{}]\n", group.name.key);
        auto fields = Json::object();
        for (const auto& field : group.fields)
            fields[field.name.key] = append_field(out, group, field);
        properties[group.name.key] = table(std::move(fields));
    }
    auto root = table(std::move(properties));
    root["$schema"] = "http://json-schema.org/draft-07/schema#";
    root["title"] = "Formlight Folio · theme.toml";
    out.json_schema = root.dump(2) + '\n';
    return out;
}
} // namespace formlight::folio::schema
