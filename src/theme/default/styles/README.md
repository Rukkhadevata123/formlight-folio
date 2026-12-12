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

## 站点可覆盖的变量

| 变量 | 默认值与用途 |
| --- | --- |
| `--font-body`、`--font-heading` | 正文采用系统无衬线字体栈，标题默认跟随正文 |
| `--font-mono` | 代码、工具栏、快捷键、日期等共用。优先使用本机 Google Sans Code 或其 Nerd Font Mono 版本，随后依次尝试 Cascadia Code、JetBrains Mono、`ui-monospace`、Consolas、`monospace`。页面不下载这些字体 |
| `--content-max`、`--gutter` | 内容宽度上限 1380px，左右各留 1.5rem。单栏文章另有阅读宽度限制 |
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

## 内部实现与验证

- `razorfolio.css.in` 定义基础配色、浅色值及组件规则。CMake 将 `dark.css.inc` 的声明填入系统偏好和手动深色两个选择器。显式浅色会覆盖系统深色，无脚本时跟随系统。主样式仍以 `razorfolio.<指纹>.css` 发布。
- `--code-*` 是代码块局部配色，`--ctrl-h`、`--ease-md` 和 `--duration-*` 控制内部尺寸与动效。`theme.js` 实测顶栏高度并写入 `--header-height`、`--reading-offset`。`print.js` 在打印时测量 `--print-formula-width-em`。
- `mermaid.js.in` 从根元素的计算样式读取颜色，转换为 sRGB 后交给 Mermaid。修改配色时同时验证图表重绘、图片预览、数学公式和 `print.css`。打印时保持正文黑白可读，保留图表自身色彩。
- 调整调色板后运行 `theme_stylesheets` 和 `render_post`。检查四套配色下的系统浅深、手动浅深、恢复跟随和禁用脚本首次加载，并核对实际等宽字体与回退效果。
