# 内置主题的配置 Schema

[默认 Schema](../../src/theme/default/schema.toml) 由主题开发者维护。构建 `folio` 时，`theme_schema_compiler` 校验字段并生成 C++23 代码和内置 CSS 默认值。建站时，`folio` 读取站点的 `theme.toml`，直接调用编译好的函数。站点作者可以查阅[主题配置与编辑器提示](../../examples/reference/README.md)和[默认主题的样式变量](../../src/theme/default/styles/README.md)，无需安装编译器。

## 检查改动

在已配置好 Windows 构建环境的仓库根目录执行以下命令。Linux 使用 `release-linux` 和无扩展名的可执行文件。

```powershell
cmake --build --preset release-win --target theme_tests --parallel 4
ctest --preset release-win -L '^theme$' --parallel 4 --output-on-failure --no-tests=error
```

`theme_tests` 构建主题配置编译器及对应的测试程序。`theme` 标签覆盖 Schema、[站点主题配置](../../tests/site/theme/)、内置样式、模板渲染和生成文件检查。单项调试仍可指定 `--target theme_config_test`，搭配 `ctest --preset release-win -R '^theme_config$'`。需要同时构建建站程序时，在 `--target` 后写 `folio theme_tests`。

直接查看编译器输出时可以运行下列命令。

```powershell
$tool = './build/release-win/theme_schema_compiler.exe'
& $tool --check src/theme/default/schema.toml
& $tool --dump src/theme/default/schema.toml
& $tool --generate src/theme/default/schema.toml build/schema-preview
```

- `--check <schema.toml>` 校验一个 UTF-8 文件，成功时无输出。
- `--dump <schema.toml>` 在校验通过后，将中间表示重新序列化为 TOML 并写入标准输出。分组和字段按原始键名排序，枚举项保留声明顺序。注释、源位置、空说明和原始排版不写入结果。
- `--generate <schema.toml> <输出目录>` 校验通过后创建目录并写入下表的八个文件。手动预览时使用独立目录，避免覆盖 CMake 管理的文件。

前两种模式都不写文件。成功返回 `0`，读写或校验失败返回 `1`，命令行参数错误返回 `2`。校验失败时标准输出为空，错误写入标准错误流。

## 生成文件

[CMake 规则](../../cmake/GenerateThemeOptions.cmake) 先生成到 `build/<预设>/src/theme_schema/tmp/`，成功后用 `copy_if_different` 更新上一级目录。修改注释、字段声明顺序或说明不会改变编译输入。生成的代码和工具都不进入发行包。

| 生成文件 | 用途 |
| --- | --- |
| `theme_options.generated.cppm` | 导出 `ThemeOptions`、各组的类型、枚举和默认值。`ThemeConfig::options` 持有配置，每个字段的 `value` 表示当前值，`specified` 表示站点是否显式填写，包括显式写回默认值 |
| `theme_reader.generated.cpp` | 按原始 TOML 键名分派，调用[字段读取器](../../src/site/config/theme/theme_reader.cppm)进行类型、范围、枚举校验，借用当前 `ConfigFile` 定位错误 |
| `theme_defaults.css.inc` | 将绑定 CSS 的数值默认声明与字体回退变量引用插入内置主样式的 `:root` |
| `theme_palettes.css.inc` | 从[内置配色表](../../src/theme/palettes.cpp)生成配色变量和菜单色块。与建站程序共用 `formlight_palettes` 模块 |
| `theme_css.generated.cpp` | 在建站时输出有变化的数值与显式设置的字体。没有覆盖时返回空字符串 |
| `theme_reference.generated.md` | 按原始 TOML 路径列出类型、基础值、范围、单位、CSS 变量和说明 |
| `theme_example.generated.toml` | 供站点复制的配置值。字体的空默认值只表示省略，示例将字体行注释掉 |
| `theme.schema.json` | 用于站点与样式包的 `theme.toml`，提供中文悬浮说明、补全和约束检查 |

### 同步参考文档

普通构建只写入构建树。改动字段后，用下面的命令同步[站点作者使用的三个文件](../../examples/reference/README.md)，审阅差异并与源码一起提交。Linux 使用 `release-linux`。

```powershell
cmake --build --preset release-win --target sync_theme_reference
git diff -- examples/reference
cmake --build --preset release-win --target folio theme_tests --parallel 4
ctest --preset release-win -R '^(theme_schema|theme_schema_cli|theme_reference|cli_theme_reference|cli_new)$'
```

[reference.cpp](reference.cpp) 和 [generate.cpp](generate.cpp) 读取同一份类型化字段。修改说明时，`copy_if_different` 只更新发生变化的文件。`theme_reference` 逐字节核对仓库副本，`theme_schema_cli` 检查确定性、失败保护和单字段改动，`cli_theme_reference` 用实际程序构建示例。CI 的完整 CTest 包含这些检查。

新增复杂字段时，同时修改站点读取器、`manual_properties()` 和[主题指南](../../examples/reference/README.md)。手写读取器占用的顶层名称不可再作为自动生成的分组。只有整组替换的导航项和配色项在 JSON 中要求全部必填字段。允许站点只覆盖样式包按钮的文字或资料卡的简介，合并后由 `folio` 检查完整性。

### 建站时的处理

品牌、Hero（含 `button`）、`feed.title`、资料、顶层 `sidebar` 链接、页脚、静态资源与跨字段约束由[手写解析器](../../src/site/config/theme/theme_config.cpp)处理。`layout.sidebar` 和 `layout.toc` 控制侧栏与目录的位置或隐藏，显式指定同侧时报告位置。`description` 仅作为元数据保存，不插入 C++ 和 CSS。

`formlight_theme_options` 让站点配置库 `formlight_config` 和模板渲染器共用生成的类型。[渲染入口](../../src/theme/pages.cpp)用 `layout.preset` 的枚举选择编译好的首页函数。[PageStyle](../../src/site/pages/page_head.cpp) 使用 `specified` 区分省略和显式选择。例如文档布局省略 `article_list` 时采用 `cards`，显式写 `list` 则采用单列。`features` 下的六个布尔字段控制页面模型和资源发布，模板通过 `@if` 省略关闭的组件。参见[使用示例](../../examples/styles/README.md#presets)。

选择[样式包](../../examples/styles/README.md#选择样式包)后，程序先读包内的 `theme.toml`，再读站点的同名文件。两次读取共用一个 `ThemeOptions`，生成代码只写入当前文件声明的字段。站点显式写回默认值同样生效。缺失字段保留上层的值和 `specified` 状态。例如[索引](../../examples/themes/index/theme.toml)选择了 `profile_position = "intro"`，站点显式写入 `"sidebar"` 时，资料卡就回到列表旁。

`appearance.mode` 与 `appearance.show_palette_picker` 分别使用枚举和布尔类型。`appearance.default_palette` 使用 `identifier`，允许引用用户新建的 ID。生成的读取器检查格式，[配色读取器](../../src/site/config/theme/palette_toml.cpp)检查同层重复并按 ID 合并，最终由手写解析器检查默认 ID 引用和布局冲突。新配色的 CSS 和 Schema 数值覆盖共用一份带指纹的样式表。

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
| `identifier` | 字符串匹配 `[A-Za-z][A-Za-z0-9_-]*`，保留原始大小写和连字符，使用 `std::string` 持有。不允许直接绑定 CSS |
| `font` | 必填 `css_variable`，不允许 `unit`。开发者 Schema 的 `default = ""` 表示默认仅使用内置回退栈。站点省略该字段即可恢复默认，显式填写时要求非空字体族名 |

数值和字体字段能绑定 `css_variable`，格式为 `--[A-Za-z][A-Za-z0-9_-]*`，区分大小写，整个文件内唯一。数值字段省略 `unit` 表示无单位，填写时须同时声明变量，单位可选 `px`、`rem`、`em`、`%` 或 `ms`。

例如 `css_variable = "--font-body"` 对应主样式中的 `--font-body-fallback`。生成器使用 `std::optional<FontFamily>` 持有可选首选字体。[FontFamily](../../src/site/config/theme/font_family.cpp) 验证输入并在输出时转义 CSS 字符串的引号与反斜杠。字体文件路径留在站点样式表中，参见[阅读布局示例](../../examples/styles/README.md#reading)。

分组、字段和枚举项的名称均匹配 `[A-Za-z][A-Za-z0-9_-]*`。TOML 保留原名，C++ 名称转换为小写并把连字符替换为下划线。枚举项额外加 `value_` 前缀，因此 `"static"` 对应 `value_static`。转换结果不能含双下划线、使用 C++ 关键字或与同一作用域内的其他名称冲突。工具也保留 `module` 和 `import`。分组名不能是 `theme` 或其大小写变体，因为生成的嵌套类型会与外层 `ThemeOptions` 同名。

## 定位错误

如果把示例的第 3 行改为 `default = 2401`，运行 `--check schema.toml` 将得到以下诊断。

```text
schema.toml:3:11: layout.max_width.default: must be at most 2400
```

行列从 1 开始，列按 UTF-16 代码单元计数。未知属性定位到键，非法值定位到值，缺失属性定位到所属表。命名或 CSS 映射冲突会标出两处位置。TOML 语法错误使用 toml++ 报告的行列和原因，并根据出错行附近的表头和赋值补充字段上下文。
