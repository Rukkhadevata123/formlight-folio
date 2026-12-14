+++
title = "写文章与配置主题"
description = "通过一个完整小站掌握 content/、static/、+++ TOML Frontmatter、folio.toml、theme.toml，以及 custom.css 和 favicon.svg。"
date = 2026-12-04
category = ["使用指南"]
tags = ["配置", "Frontmatter", "主题"]
star = true
+++

# 写文章与配置主题

Formlight Folio 统一采用 **TOML** 编写配置文件和文章头（Frontmatter）：站点级配置放 `folio.toml`，视觉与侧栏放 `theme.toml`，每篇 Markdown 顶部用 `+++` 包裹文章元数据。站点与主题配置会检查未知字段。Frontmatter 会校验已支持字段的类型和日期关系，并报告行列位置。

## 一个完整小站的目录结构

```text
my-site/
├── folio.toml                  # 站点配置（标题、URL、分页、导航、许可、构建与端口）
├── theme.toml                  # 主题配置（布局、组件、配色、字体和资源）
├── themes/                     # 可选的本地样式包，在 folio.toml 中选择
├── content/
│   ├── about.md                # 普通页（article = false）
│   └── notes/
│       ├── hello.md            # 文章（默认输出为 public/notes/hello.html）
│       └── draft-post.md       # 草稿（draft = true，仅 dev 可见）
├── static/
│   ├── favicon.svg             # 在下方主题示例中也用作品牌图与头像
│   ├── custom.css              # 自动加指纹并追加在内置样式表之后
│   └── images/
│       └── diagram.svg         # 原样复制到 public/images/diagram.svg
├── public/                     # folio build 输出目录（不建议提交到源码仓库）
├── .public.folio-manifest.json # 安全清理过期产物用的发布清单
└── .folio/dev/                 # folio dev 隔离输出目录
```

::: tip 自动生成的页面与文件
除 `content/` 中的 Markdown 和 `static/` 中的资源外，构建时会自动生成：

- 首页与分页：`index.html`、`page/2.html`、`page/3.html` …
- 有文章时生成年份归档，有分类或标签时生成对应索引：`archives.html`（年份归档）、`categories.html`（分类归档）、`tags.html`（标签归档）与 `tags/<sha256>.html`（各标签详情页）
- 404 页面：`404.html`（内部链接自动基于部署根路径，在任意深层缺失路径下都可正常返回首页与加载样式）
- 全文搜索索引：`search-index.<16位哈希>.json` 与 `search-index.json`（按 `Ctrl+K` / `Cmd+K` 打开搜索框）
- 正式构建且配置了站点 URL 时：`feed.xml`（RSS 2.0，最多包含最新 20 篇文章）与 `sitemap.xml`
:::

## 文章与普通页：`+++` TOML Frontmatter

Markdown 文件开头第一行是 `+++` 时，直到下一个独立行 `+++` 之间的内容作为 TOML Frontmatter 解析。省略 Frontmatter 也完全合法，此时自动采用下表中的默认值。

### Frontmatter 字段一览

| 字段 | 类型 | 默认行为 | 说明与约束 |
| --- | --- | --- | --- |
| `title` | 字符串 | 文件名（不含 `.md`） | 去掉首尾空白；若为空则回退文件名。正文开头若是顶层 `# H1`，其带格式 HTML 会显示在文章标题位，`<title>` 与列表仍使用 `title` |
| `url` | 字符串 | 相对 `content/` 的路径改后缀为 `.html` | 站点相对路径，可带前导 `/`（自动去掉），**必须以 `.html` 结尾**，禁止非法文件名字符与 Windows 保留设备名 |
| `date` | TOML Local Date | 无（排序时排在有日期文章之后） | 格式 `YYYY-MM-DD`（年份 `0001`–`9999`），不要加引号 |
| `updated` | TOML Local Date | 无 | 格式 `YYYY-MM-DD`，若同时存在 `date`，则**不能早于 `date`** |
| `category` | 字符串数组 | `[]` | 注意字段名为**单数 `category`**；空白项被忽略并自动去重 |
| `tags` | 字符串数组 | `[]` | 空白项被忽略并自动去重，每个标签会生成独立详情页 |
| `article` | 布尔值 | `true` | `true` 为文章（进入首页、归档、RSS、上下篇与相关推荐）；`false` 为普通页（如“关于”） |
| `draft` | 布尔值 | `false` | `true` 时在 `folio build` 中排除，在 `folio dev` 中显示并附带草稿徽章 |
| `star` | 布尔值 | `false` | `true` 时在首页侧栏与文章页侧栏的“精选文章”中展示，文章卡片附带精选样式 |
| `style` | 字符串 | 省略时无 `data-style` | 例如 `style = "journal"` 给当前页的 `<article>` 添加 `data-style="journal"`，可用 CSS 单独设置这篇文章的外观 |
| `description` | 字符串 | 无（分享描述回退到 `site.description`） | 显示在标题下方摘要区，同时用于 `<meta name="description">`、Open Graph 与 RSS |
| `share_image` | 字符串 | 无（回退 `site.share_image`） | Open Graph 分享图，支持站点相对路径或绝对 HTTP(S) URL（不含凭据和 `#` 片段） |
| `license` | Table | 文章继承站点 `[license]`；普通页不显示 | `{ enabled = false }` 关闭；`{ name = "...", url = "https://..." }` 覆盖（`url` 可选） |

### 分类和归档

从 2.1.0 起，点击首页侧栏的分类名或篇数，可以直接跳到该分类的文章列表。篇数统计所有分页中的文章。列表上方的「分类」仍打开完整索引。

未填写 `category` 的文章只在侧栏汇总为「未分类」，这项计数没有链接。如果显式填写 `category = ["未分类"]`，它会作为独立分类生成归档和链接。

没有 `date` 的文章在年份归档中归入「未注明日期」。分类或标签下的文章都没有日期时，列表省去日期列。两种文章混排时，有日期的排在前面。

### 最小有效示例：文章与普通页

一篇带完整常用字段的文章（`content/notes/hello.md`）：

```markdown
+++
title = "第一篇笔记"
description = "记录站点搭建过程。"
date = 2026-12-05
updated = 2026-12-05
category = ["随笔"]
tags = ["Formlight Folio", "C++"]
star = true
+++

# 第一篇 *笔记*

正文内容……
```

一篇普通页（`content/about.md`，不进入首页列表与归档，也不自动继承站点许可）：

```markdown
+++
title = "关于"
article = false
+++

# 关于本站

这里写站点与作者介绍。
```

## 站点配置：`folio.toml`

`folio.toml` 位于站点根目录，缺失时全部字段使用默认值。`folio.toml` **严格检查字段名**，拼写错误会直接报错并指出行列位置。

### `folio.toml` 字段归属与默认值

| 所属表 / 字段 | 类型 | 默认值 | 说明 |
| --- | --- | --- | --- |
| `[site].title` | 非空字符串 | `"Formlight Folio"` | 站点标题 |
| `[site].language` | 非空字符串 | `"zh-CN"` | HTML `<html lang="...">` 与 RSS 语言标记 |
| `[site].url` | HTTP(S) URL 字符串 | 无 | 站点公开地址（不含凭据、`?`、`#`，自动补末尾 `/`）。配置后正式构建才会生成 `feed.xml`、`sitemap.xml`、canonical 与 Open Graph |
| `[site].description` | 字符串 | 无 | 站点简介，也作为首页描述与文章分享描述回退值 |
| `[site].share_image` | 字符串 | 无 | 全站默认分享图（站点相对路径或绝对 HTTP(S) URL，不含 `#`） |
| `[site].page_size` | 正整数（`1..2147483647`） | `20` | 首页每页文章数 |
| `[author].name` | 字符串 | 无 | 站点作者名称 |
| `[license].enabled` | 布尔值 | `true` | 设为 `false` 时关闭全站默认许可 |
| `[license].name` | 非空字符串 | 无 | 站点默认许可名称（`enabled` 不为 `false` 时必填） |
| `[license].url` | 绝对 HTTP(S) URL | 无 | 可选，许可协议链接（允许 `#` 片段，不含凭据） |
| `[build].strict_links` | 布尔值 | `false` | 设为 `true` 时，`folio build` 默认启用严格坏链检查 |
| `[server].port` | 整数（`1..65535`） | `8080` | `folio dev` 与 `folio preview` 的默认监听端口 |
| `[theme].name` | 字符串 | 不选用样式包 | 填写 `themes/` 下的目录名，例如 `"mist"` |
| `[theme].allow_scripts` | 布尔值 | `false` | 只对可信的样式包开启脚本 |
| `navigation` | Table 数组 | `[]` | 顶栏导航项，每项必填 `text` 与 `link`（支持相对 `.md`/`.html` 路径或绝对 HTTP(S) URL） |

### `folio.toml` 最小有效示例

```toml
navigation = [
    { text = "首页", link = "index.html" },
    { text = "分类", link = "categories.html" },
    { text = "标签", link = "tags.html" },
    { text = "归档", link = "archives.html" },
    { text = "关于", link = "about.md" },
]

[site]
title = "我的技术笔记"
description = "记录编程、工具与阅读。"
language = "zh-CN"
page_size = 10
url = "https://example.com/"

[author]
name = "作者名"

[build]
strict_links = true

[server]
port = 8080

[license]
name = "CC BY 4.0"
url = "https://creativecommons.org/licenses/by/4.0/deed.zh-hans"
```

::: warning `navigation` 里的 `.md` 路径会自动重写
在 `navigation`、`theme.toml` 的 `sidebar` 和 `profile.links` 中，可以直接写相对于 `content/` 的 Markdown 路径（如 `about.md` 或 `guides/intro.md`），Formlight Folio 会根据文章实际 `url` 自动解析并转换为相对链接。
:::

## 主题配置：`theme.toml`

`theme.toml` 位于站点根目录。可以从一个空文件开始，只写需要调整的字段。运行 `folio dev`，保存下面两行就能看到顶栏站名发生变化。

```toml
[brand]
text = "我的笔记"
```

程序会检查未知字段。如果保存后页面没有刷新，先查看终端里标出的文件、行和列。修正后再次保存即可。

### 复用样式包

从 2.1.0 起，可按[样式包预览与试用说明](https://github.com/Rukkhadevata123/formlight-folio/blob/main/examples/styles/README.md#选择样式包)选择青岚或索引。青岚让日期和标题并排，适合按时间阅读随笔。索引把常用链接放在首页介绍旁，适合查找手册条目。

例如把 `examples/themes/index/` 复制到站点的 `themes/index/`，在 **folio.toml** 中设置 `[theme]` 下的 `name = "index"`。再在 **theme.toml** 里写 `[profile]`，提供站点自己的入口。运行 `folio build --strict-links` 检查链接目标。直接使用内置布局时可省略整个 `[theme]` 表。

### 品牌、横幅和资料卡

下表列出常用内容字段。布局、配色、字体和组件的默认值见[字段速查表](https://github.com/Rukkhadevata123/formlight-folio/blob/main/examples/reference/theme_reference.generated.md)。

| 所属表 / 字段 | 类型 | 默认值 | 说明 |
| --- | --- | --- | --- |
| `footer` | 字符串 | 无 | 顶层字段，显示在页脚左侧的自定义说明文字（纯文本，自动转义） |
| `[brand].text` | 字符串 | 回退 `site.title` | 顶部导航栏品牌文字 |
| `[brand].image` | 字符串 | 无 | 顶部导航栏品牌图标（相对 `static/` 路径或 HTTP(S) URL） |
| `[hero].title` | 字符串 | 回退 `site.title` | 仅在定义了 `[hero]` 表时渲染首页 Hero 区域 |
| `[hero].description` | 字符串 | 回退 `site.description` | Hero 副标题 |
| `[hero].image` | 字符串 | 无 | Hero 徽标/配图 |
| `[hero].full_screen` | 布尔值 | `false` | `true` 时使用全屏 Hero，否则为紧凑 Hero |
| `[hero].button` | Table | 向下阅读 | 例如 `{ text = "快速入门", link = "notes/hello.md" }` |
| `[feed].title` | 非空字符串 | 最新文章 | 自定义首页列表标题，例如「使用指南」 |
| `[hero.background].mode` | `"none"` / `"image"` / `"bing"` | `"none"` | `none` 使用内置主题色调背景；`image` 使用自定义背景图；`bing` 使用必应每日背景模式 |
| `[hero.background].image` | 字符串 | 无 | `mode = "image"` 时**必填**；`mode = "bing"` 时可作为备选图 |
| `[layout].profile_position` | `"sidebar"` / `"intro"` | `"sidebar"` | 从 2.1.0 起可选。默认随首页资料栏显示或隐藏。`intro` 将资料卡放在介绍右侧，窄屏上移到介绍下方 |
| `[profile].name` | 非空字符串 | 定义 `[profile]` 时**必填** | 首页资料卡名称 |
| `[profile].avatar` | 字符串 | 无 | 作者头像路径或 URL |
| `[profile].description` | 字符串 | 无 | 作者简介短句 |
| `[profile].bio` | 字符串 | 无 | 作者签名 / 详细介绍 |
| `[profile].links` | Table 数组 | `[]` | 作者社交或站内链接，每项含必填 `text` 与 `link` |
| `sidebar` | Table 数组 | `[]` | 文章页左侧栏底部的快捷导航，每项含必填 `text` 与 `link` |

### 组合品牌、横幅和作者资料

下面的品牌图和头像使用 `static/favicon.svg`。可从仓库的 `docs/static/favicon.svg` 复制这个示例文件，或省略图片字段。

::: warning 顶层字段顺序
在 TOML 语法中，顶层键（`theme.toml` 中的 `footer` 与 `sidebar`，以及 `folio.toml` 中的 `navigation`）必须写在第一个 `[表头]` **之前**，否则会被归入上一个表而触发未知字段错误。
:::

```toml
footer = "用简洁的工具记录长期思考。"

sidebar = [
    { text = "关于本站", link = "about.md" },
]

[brand]
text = "我的笔记"
image = "favicon.svg"

[hero]
title = "我的技术笔记"
description = "编程、图形学与系统工具。"
image = "favicon.svg"
full_screen = false

[hero.background]
mode = "none"

[profile]
name = "作者名"
avatar = "favicon.svg"
description = "C++ / 工具开发"
bio = "保持好奇，持续输出。"
links = [
    { text = "关于", link = "about.md" },
    { text = "GitHub", link = "https://github.com/example" },
]
```

## 自定义样式与图标：`custom.css` 和 `favicon.svg`

这两个文件放在 `static/` 根目录即可被自动识别，**无需在 TOML 中额外声明**：

1. **`static/custom.css`**：
   - 构建时自动计算内容 SHA-256，生成带指纹文件名（如 `custom.a1b2c3d4e5f60718.css`）并保留 `custom.css` 别名；
   - 加载顺序为内置样式、主题配置生成的样式、样式包和站点各自的 `assets.stylesheets`，最后是站点的 `static/custom.css`。选择器优先级仍然生效。
2. **`static/favicon.svg`**：
   - 存在时自动在每个页面的 `<head>` 中注入 `<link rel="icon" type="image/svg+xml" href="...">`，且按页面层级自动计算相对路径（`404.html` 按部署根路径输出）。

::: details `static/custom.css` 覆盖内置主题变量示例
内置主题用 `--shape-md` 控制提示容器的圆角。在正文容器上覆盖它，可以单独调整圆角并保留明暗配色：

```css
/* static/custom.css */
.article-body .custom-container {
  --shape-md: 10px;
}
```
:::

## 静态资源路径规则

`static/` 目录中的所有文件都会按原有目录结构复制到 `public/`：

- 例如 `static/images/diagram.svg` 会发布到 `public/images/diagram.svg`。
- 在 Markdown 中引用静态资源时，**按当前文章在 `content/` 下的目录位置写相对路径**：
  - `content/hello.md` 引用 `static/images/diagram.svg` → 写 `images/diagram.svg`；
  - `content/guides/intro.md` 引用 `static/images/diagram.svg` → 写 `../images/diagram.svg`。
- 即使文章设置了自定义 `url`（改变了输出目录深度），构建时也会自动按实际输出路径重写为正确的相对路径，并兼容子路径部署。详见 [写富文本与排错](rich-text-and-troubleshooting.md#图片与点击预览)。
