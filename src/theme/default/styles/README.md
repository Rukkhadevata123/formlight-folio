# 默认主题的样式变量

站点作者可在 `static/custom.css` 中覆盖下列变量。全站设置写在 `:root` 上，让依赖它们的颜色、阴影和组件从同一处计算。只改某套配色时，使用与内置规则相同的选择器。

```css
:root {
    --font-heading: Georgia, "Songti SC", serif;
    --content-max: 1200px;
}

:root[data-seed="atri"] {
    --seed-h: 248;
    --seed-c: 0.14;
    --tert-h: 325;
}
```

## 用站点配置调整数值

在站点的 `theme.toml` 里直接写数字，单位由程序添加。例如在 `[layout]` 下写 `max_width = 1440`，生成的样式为 `--content-max: 1440px`。参见[由内置 Schema 生成的默认值、范围和 CSS 变量表](../../../../examples/reference/theme_reference.generated.md)。

自定义字体、与默认值不同的数值、关闭跨页过渡的规则和 `[[palette]]` 声明的配色共用 `assets/theme.<指纹>.css`。只选择其他内置配色或改变默认明暗模式无需额外样式表。移除所有覆盖后再次构建，旧的配置样式表会被清理。

页面先加载内置样式和配置生成的样式，再按声明顺序加载样式包和站点各自的 `assets.stylesheets`，最后加载站点的 `static/custom.css`。可对照[青岚的标题字体回退](../../../../examples/themes/mist/static/styles/mist.css)、[索引的等宽标签](../../../../examples/themes/index/static/styles/index.css)和[官方文档站的灯塔样式](../../../../docs-site/themes/beacon/README.md)。站点的覆盖规则写入自己的 `custom.css`，方便更新包内文件。选择器的优先级仍然有效。

`typography.body_font`、`heading_font`、`code_font` 只填写单个字体族名。站点的首选字体会排在内置回退栈之前。自定义字体文件可在 `static/` 下通过 `@font-face` 引入。完整示例见[阅读布局指南](../../../../examples/styles/README.md#reading)。

`[[palette]]` 的 `hue`、`chroma`、`tertiary_hue` 依次映射到 `--seed-h`、`--seed-c`、`--tert-h`。参见[配色指南和示例](../../../../examples/styles/README.md#palettes)。在 CSS 中用 `:root[data-seed="sakura"]` 覆盖同一套配色时，菜单色块仍表示 TOML 中的设置。

## 站点可覆盖的变量

| 变量 | 默认值与用途 |
| --- | --- |
| `--font-body`、`--font-heading` | 正文采用系统无衬线字体栈，标题默认跟随正文 |
| `--font-mono` | 代码、工具栏、快捷键和日期共用。默认顺序为 `"GoogleSansCode", "Cascadia Code", "JetBrains Mono", ui-monospace, Consolas, "Microsoft YaHei UI", monospace`。首项匹配本机 Google Sans Code 或 GoogleSansCode NFM，页面不下载这些字体 |
| `--content-max`、`--gutter` | 内容宽度上限 1380px，左右各留 1.5rem。单栏文章另有阅读宽度限制 |
| `--line-height` | 根元素默认 1.8 倍，文章正文默认 1.88 倍。设置 `typography.line_height` 后两者同步。单独调整正文可使用 `[data-folio="prose"]` |
| `--shape-xs`、`--shape-sm`、`--shape-md`、`--shape-lg`、`--shape-xl`、`--shape-full` | 圆角依次为 6、8、12、16、20、9999px |
| `--seed-h`、`--seed-c`、`--tert-h` | OKLCH 主色相、主色度、第三色相。默认 `atri` 为 256、0.165、350，另有 `yoimiya`、`forest`、`gentoo` |
| `--md-*`、`--elev-1` 至 `--elev-3` | 表面、文字、强调色、轮廓与阴影。系统深色和手动深色共用一组值 |

## 按用途选择颜色和阴影

在 `:root` 上调整变量会影响所有引用它的页面。只想改变单个组件时，请限定选择器范围。

| 变量 | 主要使用位置 |
| --- | --- |
| `--md-surface` | 页面、图片视口、Mermaid 次要背景 |
| `--md-surface-lowest` | 卡片、图片弹窗、图表背景 |
| `--md-on-surface` | 正文、图片弹窗、图表节点 |
| `--md-on-surface-variant` | 图片说明、公式和图表状态、图表连线 |
| `--md-outline-variant` | 次级面板轮廓，也是计算主边框与内线的基础色 |
| `--panel-edge` | 正文与卡片的主描边、图表与表格外框、弹窗边界 |
| `--inner-edge` | 表格网格、阅读栏标题分隔线和辅助面板的内描边 |
| `--control-surface` | 资料卡次按钮、侧栏分类、文章工具和前后篇导航的底色。浅色取 `--md-surface-container`，深色取 `--md-surface-high` |
| `--surface-edge` | 深色下的归档与分页按钮、搜索结果边线和轻投影主面板的内描边。浅色下默认未设置，按钮沿用 `--md-outline-variant`，搜索结果与主面板沿用 `--inner-edge` |
| `--control-highlight` | 归档索引链接上缘的 1px 内侧高光。浅色透明，深色为 4% 不透明度的白色 |
| `--side-surface` | 阅读侧栏、目录和首页辅助面板的底色 |
| `--md-primary` | 焦点轮廓、链接与图表节点边框 |
| `--md-primary-container` | 行内代码、图表节点填充 |
| `--elev-1` | 轻投影风格下主要面板的阴影 |

`appearance.frame` 可选 `flat`、`outlined` 或 `raised`。详见[面板与边框](../../../../examples/styles/README.md#面板与边框)。面板和内线颜色从根元素的配色变量派生。若只想加深主描边，可以在 `static/custom.css` 里覆盖它。

```css
:root {
    --panel-edge: color-mix(in oklab, var(--md-outline-variant), var(--md-primary) 35%);
}
```

## 主样式的构建顺序

维护内置主题时，在 `main/` 中修改对应的片段。[构建清单](../../CMakeLists.txt) 的 `main_styles` 决定合并顺序，文件名不参与排序。

| 片段 | 职责 |
| --- | --- |
| `tokens.css.in`、`base.css`、`header.css` | 字体、颜色、通用布局和元素、阅读进度、导航与配色菜单 |
| `home.css`、`cards.css`、`home-sidebar.css` | 首页头图与网格、卡片和归档分组的共同外观、个人资料和侧栏 |
| `article-layout.css`、`prose.css`、`article-navigation.css` | 文章布局与侧栏、正文排版、目录和前后篇导航 |
| `pagination.css`、`not-found.css`、`archives.css` | 分页、404 和归档页面布局 |
| `shared.css` | 导航与配色的选中态、分页和归档按钮、文内目录、脚注、草稿标识、返回顶部与页脚 |
| `responsive.css`、`presets.css`、`motion.css` | 依次应用断点样式、布局预设和动效偏好 |

构建时，`MergeThemeStyles.cmake` 用空行分隔片段，统一为 LF，将[配置 Schema](../schema.toml) 生成的 `theme_defaults.css.inc` 填入 `:root`，并引入由[内置配色表](../../palettes.cpp)生成的 `theme_palettes.css.inc`。`main/dark.css.inc` 填入系统和手动深色两个选择器。显式浅色优先于系统深色，无脚本时采用站点配置的明暗模式。

`EmbedThemeAssets.cmake` 在解析资源引用后，对最终字节计算 SHA-256，取前 16 个十六进制字符作为文件名指纹。片段共用 `assets/razorfolio.<指纹>.css`，其中的相对 URL 以发布后的 `assets/` 为基准。引用已登记且先处理的内置资源时使用 `url(@icons/link.svg@)` 这样的占位符。普通 `url(../paper.png)` 原样保留。构建时会拒绝同名或仅大小写不同的发布名。

页面先引入主样式，再按顺序引入 `code.css`、`search.css`、`mermaid.css`、`math.css`、`images.css` 和 `print.css` 各自的指纹文件。添加或移动片段时，同步更新 `main_styles` 和 `tests/theme/stylesheets.cpp` 的独立对照顺序。

## 内部实现与验证

- `theme_stylesheets` 对照源文件检查发布字节、指纹、链接顺序和静态文件冲突。`theme_stylesheet_pipeline` 检查换行、同名片段、相对引用以及发布名冲突的诊断。
- `--code-*` 是代码块局部配色，`--ctrl-h`、`--ease-md` 和 `--duration-*` 控制内部尺寸与动效。`print.js` 在打印时测量 `--print-formula-width-em`。
- 顶栏按实际启用的功能输出控件。加载时，`inert` 让尚未就绪的控件保留尺寸并跳过键盘焦点。`theme.js` 和 `search.js` 各自启用控件。禁用脚本时或 `DOMContentLoaded` 后仍未就绪的控件会隐藏。
- [布局模板](../templates/shared/layout.html.tmpl)在外部样式表之前声明跨页过渡，避免目标页首次显示时浏览器尚未读到 `@view-transition`。关闭动效或将时长设为零时省略该声明，系统偏好减少动效时也不会启用。`motion.css` 单独处理顶栏，避免新旧导航叠在一起。
- `--header-min-size` 同时决定顶栏最小高度和测量前的占位。`theme.js` 通过 `ResizeObserver` 更新吸顶或固定导航的 `--header-size` 和移动目录的 `--toc-height`。正文顶部留白和两侧栏的吸顶位置共用 `--page-gap`，静态导航不占用锚点偏移。
- 阅读进度、回顶按钮与当前章节共用一次滚动更新。章节判定读取标题的 `scroll-margin-top`。桌面目录重新出现或高度变化时会把当前项滚回可见范围，鼠标悬停或键盘焦点在目录内时保留读者的位置。
- `theme_layout` 验证字体转义、字号与动效范围、侧栏和目录的隐藏及冲突。`PageStyle` 在建站时集中计算显示开关和根元素样式类，站点 CSS 优先使用公开变量及 `data-folio` 属性。`motion.css` 和 `images.css` 只在系统允许且站点未禁用动效时启用过渡。
- `layout.profile_position` 决定资料卡在首页介绍区还是列表旁的侧栏中渲染。两处共用 `[data-folio="profile"]`。调整网格时用 `home_pages` 核对首页和分页的元素顺序，并在 960px 断点两侧检查资料卡与下方列表。
- `mermaid.js.in` 从根元素的计算样式读取颜色，转换为 sRGB 后交给 Mermaid。视口宽度达到 960px 时，图表会适当缩小以适应正文，最多缩至原宽的 62.5%。超宽图和窄屏上的图表可以在框内滚动。修改配色时同时验证图表重绘、图片预览、数学公式和 `print.css`。打印时保持正文黑白可读，保留图表自身色彩。
- 调整调色板后运行 `theme_stylesheets` 和 `render_post`。检查四套配色下的系统浅深、手动浅深、恢复跟随和禁用脚本首次加载，并核对实际等宽字体与回退效果。
