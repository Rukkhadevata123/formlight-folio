+++
title = "写富文本与排错"
description = "通过实时渲染示例掌握目录、表格、代码高亮、Mermaid、KaTeX、提示容器、脚注、图片以及坏链严格模式排错。"
date = 2026-12-03
category = ["使用指南"]
tags = ["Markdown", "富文本", "坏链检查"]
star = true
+++

# 写富文本与排错

本页由 Formlight Folio 渲染生成，下面每个功能示例都可以直接在本页看到真实效果。

## 目录与标题锚点

- 正文开头如果是顶层一级标题（`# 标题`），其带行内格式的 HTML 会被提取到文章头部显示，不会在正文中重复出现。
- 所有 `H2`–`H6` 标题会自动生成右侧目录（窄屏下自动折叠为顶部“此页内容”抽屉），并在标题末尾附上 `#` 自链接。
- **自动锚点 ID 规则**：保留 ASCII 字母（转小写）、数字与中日韩文字，连续标点或空白折成一个 `-`，重复标题自动顺延 `-2`、`-3`。例如本节标题 `## 目录与标题锚点` 的锚点是 `#目录与标题锚点`。

## 表格与任务列表

支持 GFM 表格与任务列表，表格单元格内同样支持行内公式与代码：

| 功能 | 依赖方式 | 离线可用 |
| --- | --- | --- |
| 代码高亮与一键复制 | 内置 `highlight.js` | 是 |
| 数学公式渲染 | 内置 KaTeX 与本地字体 | 是 |
| Mermaid 图表 | 内置 Mermaid Tiny（随主题切换明暗配色） | 是 |
| 坏链与锚点检查 | 原生 C++ 静态分析 | 是 |

发布前清单示例：

- [x] 核对文章日期与分类标签
- [x] 本地启动 `folio dev` 检查明暗主题
- [ ] 使用 `folio build --strict-links` 确认零坏链

## 代码高亮与一键复制

使用围栏代码块并标注语言名称即可自动高亮，右上角自带语言标签与复制按钮：

```cpp
#include <print>
#include <string_view>

int main()
{
    constexpr std::string_view name = "Formlight Folio";
    std::println("Hello, {}!", name);
}
```

```toml
[site]
title = "Formlight Folio 文档"
language = "zh-CN"
```

## Mermaid 图表

使用 `mermaid` 代码围栏即可由内置 Mermaid 渲染为 SVG，且会跟随右上角明暗主题与配色种子自动重绘，下方默认折叠保留源码以便排查：

```mermaid
flowchart LR
    A["Markdown 与 TOML"] --> B["folio build"]
    B --> C["渲染 HTML 与索引"]
    C --> D{"严格坏链检查"}
    D -- "通过" --> E["原子提交到 public/"]
    D -- "发现错误" --> F["输出源码行列诊断并中止"]
```

## KaTeX 数学公式

内置 KaTeX 与全套本地字体文件，不依赖外部 CDN。

- **行内公式**：使用 `$...$`，例如阅读时间按中文字数 $C$ 与英文词数 $W$ 估算为 $\lceil C / 300 + W / 200 \rceil$ 分钟；普通价格 `$5` 和 `$10` 不会被误判，反斜杠 `\$x\$` 与行内代码 `` `$x$` `` 也会保持字面文本。
- **块级展示公式**：在独立行使用 `$$` 包裹多行 TeX：

$$
\text{reading\_minutes} = \max\left(1,\ \left\lceil \frac{2C + 3W}{600} \right\rceil\right)
$$

## 自定义提示容器

支持 `tip`、`warning` 和 `details` 三种冒号围栏容器。省略标题时分别默认显示“提示”“注意”“详情”。标题中的反引号可以标记行内代码。外层增加冒号数量（如 `::::`）即可嵌套，内层以圆角边框标出：

::: tip
这是使用默认标题的提示容器，内部支持 **加粗**、`行内代码` 和列表等标准 Markdown 块。
:::

::: warning 注意路径大小写
在 Windows 上本地文件名通常不区分大小写，但 Linux 服务器和 GitHub Pages 严格区分大小写。`folio build --strict-links` 会主动检测路径大小写差异。
:::

:::: details 展开查看嵌套容器写法
你可以用 4 个冒号包裹 3 个冒号来嵌套容器：

::: tip 嵌套提示
外层是 `:::: details`，内层是 `::: tip`，代码围栏内部的 `:::` 会保持原文不提前闭合。
:::
::::

## 脚注

正文中使用 `[^名称]` 添加脚注引用，文末使用 `[^名称]: 内容` 定义脚注，渲染后自动生成编号上标与返回箭头[^folio-footnote]。同一脚注被多次引用时，每个引用都会分配独立锚点并在脚注末尾附上对应的返回链接[^folio-footnote]。

[^folio-footnote]: 脚注支持普通行内格式与链接，例如返回 [快速入门](../getting-started.md)。

## 图片与点击预览

本地图片放在 `static/` 目录中，按当前文章在 `content/` 下的目录层级写相对路径。本页位于 `content/guides/rich-text-and-troubleshooting.md`，引用 `static/images/pipeline.svg` 时写作 `../images/pipeline.svg`。点击下方图片可打开内置预览浮层：

![Formlight Folio 站点构建流程示意图](../images/pipeline.svg)

## 坏链诊断与严格模式

Formlight Folio 在构建时会扫描所有 Markdown 链接与图片，检查 4 类站内问题：

1. **目标未发布**：指向不存在的文件、未发布的草稿文章或缺失的静态资源；
2. **路径大小写不一致**：目标文件存在，但大小写与实际发布路径不同；
3. **锚点不存在**：目标页面存在，但 `#fragment` 在目标页最终渲染的 HTML 中找不到对应 `id`；
4. **越出部署子路径或非法本地 URL**：如错误写死 `/other-site/page.html` 或残缺百分号转义 `%ZZ`。

### 完整排错演练

本例使用本文档站自带的配置指南和图片。复制仓库的 `docs/` 到临时目录，进入该副本的根目录，将下例保存为 `content/guides/demo.md`。后续命令假定 `folio` 已加入 PATH。

```markdown
+++
title = "排错演示"
+++

查看 [配置指南](writing-and-config.md#不存在的锚点) 与 ![缺失图片](../images/missing.png)。
```

**第 1 步：运行严格构建触发诊断**

```bash
folio build --strict-links
```

构建会在**修改 `public/` 之前中止**，返回退出码 `1`，并按 `源文件(行,列)` 格式输出精确位置（行号包含 Frontmatter，列号与编辑器一致）：

```text
guides/demo.md(5,4): error: link target 'writing-and-config.md#不存在的锚点' has no matching anchor in 'guides/writing-and-config.html'
guides/demo.md(5,43): error: image target '../images/missing.png' is not published (output 'images/missing.png')
folio: strict link checking failed
```

**第 2 步：根据诊断定位并修复**

1. 打开 `content/guides/demo.md` 第 5 行第 4 列，将锚点改为目标页真实标题生成的锚点 `#站点配置-folio-toml`（或核对目标页标题右侧 `#` 链接的锚点）；
2. 打开第 5 行第 43 列，将 `../images/missing.png` 改为已放入 `static/images/` 的真实文件名 `../images/pipeline.svg`。

修复后的第 5 行：

```markdown
查看 [配置指南](writing-and-config.md#站点配置-folio-toml) 与 ![构建示意图](../images/pipeline.svg)。
```

**第 3 步：重新运行严格构建验证通过**

```bash
folio build --strict-links
```

输出类似如下即表示全部站内链接、图片与跨页锚点检查通过，并已安全发布到 `public/`：

```text
Built 29 page(s) in public/
```

::: tip 默认构建 vs 严格模式
未加 `--strict-links` 且 `folio.toml` 中 `build.strict_links = false` 时，坏链会作为 `warning` 打印到标准错误，但不会阻止输出；建议在 `folio.toml` 开启 `strict_links = true`，或在 CI 中始终传入 `--strict-links`。
:::
