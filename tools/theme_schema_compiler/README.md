# 内置主题的配置 Schema

[默认 Schema](../../src/theme/default/schema.toml) 由主题开发者维护。它描述字段的类型、默认值和 CSS 映射。目前 `theme_schema_compiler` 可以独立校验和显示 Schema，`folio` 尚未接入这些字段。站点配置仍放在 `theme.toml`。

## 检查改动

在已配置好 Windows 构建环境的仓库根目录执行以下命令。Linux 使用 `release-linux` 和无扩展名的可执行文件。

```powershell
cmake --build --preset release-win --target theme_schema_compiler theme_schema_test --parallel 4
$tool = './build/release-win/theme_schema_compiler.exe'
& $tool --check src/theme/default/schema.toml
& $tool --dump src/theme/default/schema.toml
ctest --preset release-win -R '^theme_schema' --output-on-failure --no-tests=error
```

- `--check <schema.toml>` 校验一个 UTF-8 文件，成功时无输出。
- `--dump <schema.toml>` 在校验通过后，将中间表示重新序列化为 TOML 并写入标准输出。分组和字段按原始键名排序，枚举项保留声明顺序。注释、源位置、空说明和原始排版不写入结果。
- 两种模式都不写文件。成功返回 `0`，读写或校验失败返回 `1`，命令行参数错误返回 `2`。校验失败时标准输出为空，错误写入标准错误流。

## 声明字段

每个字段使用一个 `[分组.字段]` 表，必填 `type` 和 `default`，可选字符串 `description`。例如下列声明将内容区宽度的单位固定为像素。

```toml
[layout.max_width]
type = "integer"
default = 1380
min = 800
max = 2400
css_variable = "--content-max"
unit = "px"
description = "内容区最大宽度"
```

| `type` | 默认值及约束 |
| --- | --- |
| `integer` | TOML 有符号 64 位整数。可单独或同时指定整数 `min`、`max`，含端点 |
| `number` | 有限的双精度数，允许绝对值不超过 2⁵³ 的整数输入。可指定相同规则的 `min`、`max`，含端点 |
| `boolean` | `true` 或 `false` |
| `enum` | 必填非空字符串数组 `values`。默认值必须与其中一项完全相同 |

只有数值字段能绑定 `css_variable`，格式为 `--[A-Za-z][A-Za-z0-9_-]*`，区分大小写，整个文件内唯一。省略 `unit` 表示无单位，填写时须同时声明变量，单位可选 `px`、`rem`、`em`、`%` 或 `ms`。

分组、字段和枚举项的名称均匹配 `[A-Za-z][A-Za-z0-9_-]*`。TOML 保留原名，C++ 名称转换为小写并把连字符替换为下划线。枚举项额外加 `value_` 前缀，因此 `"static"` 对应 `value_static`。转换结果不能含双下划线、使用 C++ 关键字或与同一作用域内的其他名称冲突。工具也保留 `module` 和 `import`。

## 定位错误

如果把示例的第 3 行改为 `default = 2401`，运行 `--check schema.toml` 将得到以下诊断。

```text
schema.toml:3:11: layout.max_width.default: must be at most 2400
```

行列从 1 开始，列按 UTF-16 代码单元计数。未知属性定位到键，非法值定位到值，缺失属性定位到所属表。命名或 CSS 映射冲突会标出两处位置。TOML 语法错误使用 toml++ 报告的行列和原因，并根据出错行附近的表头和赋值补充字段上下文。
