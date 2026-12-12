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

开发版支持在站点的 `theme.toml` 中直接填写下表的数值，不带单位。上下限均包含在内。使用表头写法时，例如在 `[layout]` 下面写 `max_width = 1440`。

| 配置字段 | 取值范围 | 生成的变量与默认值 |
| --- | --- | --- |
| `layout.max_width` | 整数 800–2400 | `--content-max: 1380px` |
| `shape.extra_small` | 整数 0–100 | `--shape-xs: 8px` |
| `shape.small` | 整数 0–100 | `--shape-sm: 12px` |
| `shape.medium` | 整数 0–100 | `--shape-md: 16px` |
| `shape.large` | 整数 0–100 | `--shape-lg: 24px` |
| `shape.extra_large` | 整数 0–100 | `--shape-xl: 28px` |
| `typography.font_size` | 整数 12–24 | `--font-size: 16px`，显式填写时设置根字号 |
| `typography.line_height` | 数值 1–3 | `--line-height: 1.8`，无单位 |
| `animation.duration` | 整数 0–2000 | `--duration: 180ms`，显式填写时统一组件时长 |

自定义字体、与默认值不同的数值、关闭跨页过渡的规则和 `[[palette]]` 声明的配色共用 `assets/theme.<指纹>.css`。它排在内置样式之后、站点样式之前。只选择其他内置配色或改变默认明暗模式无需额外样式表。移除所有覆盖后再次构建，旧的配置样式表会被清理。

`typography.body_font`、`heading_font`、`code_font` 只填写单个字体族名。站点的首选字体会排在内置回退栈之前。自定义字体文件可在 `static/` 下通过 `@font-face` 引入。完整示例见[阅读布局指南](../../../../examples/styles/README.md#reading)。

`[[palette]]` 的 `hue`、`chroma`、`tertiary_hue` 依次映射到 `--seed-h`、`--seed-c`、`--tert-h`。参见[配色指南和示例](../../../../examples/styles/README.md#palettes)。在 CSS 中用 `:root[data-seed="sakura"]` 覆盖同一套配色时，菜单色块仍表示 TOML 中的设置。

## 站点可覆盖的变量

| 变量 | 默认值与用途 |
| --- | --- |
| `--font-body`、`--font-heading` | 正文采用系统无衬线字体栈，标题默认跟随正文 |
| `--font-mono` | 代码、工具栏、快捷键、日期等共用。优先使用本机 Google Sans Code 或其 Nerd Font Mono 版本，随后依次尝试 Cascadia Code、JetBrains Mono、`ui-monospace`、Consolas、`monospace`。页面不下载这些字体 |
| `--content-max`、`--gutter` | 内容宽度上限 1380px，左右各留 1.5rem。单栏文章另有阅读宽度限制 |
| `--line-height` | 根元素默认 1.8 倍，文章正文默认 1.88 倍。设置 `typography.line_height` 后两者同步。单独调整正文可使用 `[data-folio="prose"]` |
| `--shape-xs`、`--shape-sm`、`--shape-md`、`--shape-lg`、`--shape-xl`、`--shape-full` | 圆角依次为 8、12、16、24、28、9999px |
| `--seed-h`、`--seed-c`、`--tert-h` | OKLCH 主色相、主色度、第三色相。默认 `atri` 为 256、0.165、350，另有 `yoimiya`、`forest`、`gentoo` |
| `--md-*`、`--elev-1` 至 `--elev-3` | 表面、文字、强调色、轮廓与阴影。系统深色和手动深色共用一组值 |

## 从 1.0.1 迁移

若自定义样式使用过下列内部别名，请同时替换变量定义和 `var()` 引用。新变量也影响主页面。只想改变单个组件时，请限定选择器范围。

| 原内部别名 | 统一后的变量 | 主要使用位置 |
| --- | --- | --- |
| `--bg` | `--md-surface` | 页面、图片视口、Mermaid 次要背景 |
| `--surface` | `--md-surface-lowest` | 卡片、图片弹窗、图表背景 |
| `--text` | `--md-on-surface` | 正文、图片弹窗、图表节点 |
| `--muted` | `--md-on-surface-variant` | 图片说明、公式和图表状态、图表连线 |
| `--border` | `--md-outline-variant` | 图片、图表和表格边框 |
| `--accent` | `--md-primary` | 焦点轮廓、链接与图表节点边框 |
| `--soft` | `--md-primary-container` | 行内代码、图表节点填充 |
| `--shadow` | `--elev-1` | 卡片与代码块阴影 |

## 主样式的构建顺序

维护内置主题时，在 `main/` 中修改对应的片段。[构建清单](../../CMakeLists.txt) 的 `main_styles` 决定合并顺序，文件名不参与排序。

| 片段 | 职责 |
| --- | --- |
| `tokens.css.in`、`base.css`、`header.css` | 字体、颜色、通用布局和元素、阅读进度、导航与配色菜单 |
| `home.css`、`cards.css`、`home-sidebar.css` | 首页头图与网格、文章卡片、个人资料和侧栏 |
| `article-layout.css`、`prose.css`、`article-navigation.css` | 文章布局与侧栏、正文排版、目录和前后篇导航 |
| `pagination.css`、`not-found.css`、`archives.css`、`shared.css` | 分页、404、归档、文内目录、脚注、草稿标识、返回顶部和页脚等规则 |
| `responsive.css`、`motion.css` | 按原顺序覆盖断点样式，再按动效偏好应用过渡与动画 |

构建时，`MergeThemeStyles.cmake` 用空行分隔片段，统一为 LF，将[配置 Schema](../schema.toml) 生成的 `theme_defaults.css.inc` 填入 `:root`，并引入由[内置配色表](../../palettes.cpp)生成的 `theme_palettes.css.inc`。`main/dark.css.inc` 填入系统和手动深色两个选择器。显式浅色优先于系统深色，无脚本时采用站点配置的明暗模式。

`EmbedThemeAssets.cmake` 在解析资源引用后，对最终字节计算 SHA-256，取前 16 个十六进制字符作为文件名指纹。片段共用 `assets/razorfolio.<指纹>.css`，其中的相对 URL 以发布后的 `assets/` 为基准。引用已登记且先处理的内置资源时使用 `url(@icons/link.svg@)` 这样的占位符。普通 `url(../paper.png)` 原样保留。构建时会拒绝同名或仅大小写不同的发布名。

页面先引入主样式，再按顺序引入 `code.css`、`search.css`、`mermaid.css`、`math.css`、`images.css` 和 `print.css` 各自的指纹文件。添加或移动片段时，同步更新 `main_styles` 和 `tests/theme/stylesheets.cpp` 的独立对照顺序。

## 内部实现与验证

- `theme_stylesheets` 对照源文件检查发布字节、指纹、链接顺序和静态文件冲突。`theme_stylesheet_pipeline` 检查换行、同名片段、相对引用以及发布名冲突的诊断。
- `--code-*` 是代码块局部配色，`--ctrl-h`、`--ease-md` 和 `--duration-*` 控制内部尺寸与动效。`theme.js` 测量固定或吸顶导航，静态导航不占用锚点偏移。移动目录高度计入 `--reading-offset`。`print.js` 在打印时测量 `--print-formula-width-em`。
- `theme_layout` 验证字体转义、字号与动效范围、侧栏和目录的隐藏及冲突。`PageStyle` 在建站时集中计算显示开关和根元素样式类，站点 CSS 优先使用公开变量及 `data-folio` 属性。`motion.css` 和 `images.css` 只在系统允许且站点未禁用动效时启用过渡。
- `mermaid.js.in` 从根元素的计算样式读取颜色，转换为 sRGB 后交给 Mermaid。修改配色时同时验证图表重绘、图片预览、数学公式和 `print.css`。打印时保持正文黑白可读，保留图表自身色彩。
- 调整调色板后运行 `theme_stylesheets` 和 `render_post`。检查四套配色下的系统浅深、手动浅深、恢复跟随和禁用脚本首次加载，并核对实际等宽字体与回退效果。
