# 配置主题与编辑器提示

用 `folio new my-site` 创建站点后，直接运行 `folio dev --site my-site` 就能预览内置主题。要试试文档布局，在 `my-site/theme.toml` 写入下面几行。保存后回到首页，点击「快速入门」就能打开第一篇文章。

```toml
[layout]
preset = "docs"
max_width = 1440

[hero]
button = { text = "快速入门", link = "hello.md" }

[feed]
title = "使用指南"
```

[字段速查表](theme_reference.generated.md)列出了配色、布局、字体、圆角、动效和组件开关。也可以打开[完整的基础值示例](theme_example.generated.toml)，只复制需要覆盖的字段。例如，文档布局默认使用卡片，复制 `article_list = "list"` 会把它改成单列。

## 给 theme.toml 加上离线提示

1. 运行 `folio --version`，在[源码仓库](https://github.com/Rukkhadevata123/formlight-folio)选择同版本的标签，取出 `examples/reference/` 下的 [theme.schema.json](theme.schema.json)。使用本地构建时，直接取同一份源码生成的文件。
2. 把 JSON 文件与站点的 `theme.toml` 放在同一目录，在 `theme.toml` 第一行写入 `#:schema ./theme.schema.json`。文件放在站点根目录即可，`static/` 里的文件会被公开发布。
3. 使用 [Tombi](https://tombi-toml.github.io/tombi/docs/json-schema/) 编辑时，在 `[layout]` 下请求补全，或将鼠标悬停在 `max_width` 上查看说明。安装了命令行工具也可在站点目录运行 `tombi lint --offline theme.toml`。

```toml
#:schema ./theme.schema.json
[layout]
max_width = 1440
sidebar = "right"
```

上述宽度用整数表示。改成 `2401` 会超出范围，写成 `"1440"` 会被当作字符串。`sidebar` 可选 `"left"`、`"right"`、`"hidden"`。

提示文件只适用于站点和样式包的 `theme.toml`。`folio.toml` 管理站点信息和样式包选择，`src/theme/default/schema.toml` 供开发者定义内置字段。两者都无需关联这份 JSON。Folio 建站时无需编辑器或提示文件。

## 配置首页和导航

`footer` 和 `sidebar` 是顶层字段，要写在第一个表头之前。图片路径从对应的 `static/` 起算，文章链接从站点的 `content/` 起算。也可以使用不含凭据的 HTTP(S) 地址。

| 配置位置 | 用法 |
| --- | --- |
| `footer`、`sidebar` | 页脚文字和文章导航。每条导航都要有非空的 `text` 和 `link`，例如 `sidebar = [{ text = "第一篇", link = "hello.md" }]` |
| `[brand]` | `text` 设置顶栏站名，省略时使用站点标题。`image` 设置图标 |
| `[hero]` | 启用首页横幅。`title` 和 `description` 默认取站点标题和简介。`image` 放置插图，`full_screen = true` 启用全屏。省略 `button` 时显示「向下阅读」，自定义按钮需有文字和链接 |
| `[hero.background]` | `mode` 默认为 `"none"`。选 `"image"` 时需要 `image`，选 `"bing"` 时可用它作为备用图 |
| `[feed]` | `title` 设置非空列表标题，默认「最新文章」 |
| `[profile]` | 资料卡需要 `name`，可加 `avatar`、`description`、`bio` 和 `links`。链接项与顶层导航格式相同。默认随首页资料栏显示或隐藏。从 2.1.0 起，在 `[layout]` 下设置 `profile_position = "intro"` 可将它放到首页介绍旁 |
| `[[palette]]` | 每套配色都要填 `id`、`name`、`hue`、`chroma` 和 `tertiary_hue`。两个色相为 0–360，色度为 0–0.4。同一文件内 ID 唯一 |

## 覆盖样式和复用样式包

只改一处样式时，新建 `static/custom.css` 即可。例如给首页卡片加一条强调色边线。

```css
[data-folio-page="home"] [data-folio="card"] {
    border-inline-start: 4px solid var(--md-tertiary);
}
```

多个文件按加载顺序写在 `[assets]` 中。下面的路径要求站点已提供相应文件。只加载可信的脚本。

```toml
[assets]
stylesheets = ["styles/site.css", "styles/journal.css"]
scripts = ["scripts/custom.js"]
```

2.1.0 的[样式包示例](https://github.com/Rukkhadevata123/formlight-folio/tree/main/examples/themes)包括适合长文的青岚和适合手册的索引。试用青岚时，把 `examples/themes/mist/` 复制到站点的 `themes/mist/`，在 **folio.toml** 中选择它。试用索引时，把目录名和 `name` 一起改成 `index`。

```toml
[theme]
name = "mist"
```

- 站点逐项覆盖包内配置。`sidebar` 和 `profile.links` 整组替换，可用 `[]` 清空。配色按 ID 替换或追加。只改按钮文字时可以继承包里的链接。
- 浏览器依次加载内置样式、配置生成的样式、包内列表、站点列表和站点 `static/custom.css`。包内脚本默认关闭，确认来源可信后才能在 `[theme]` 下设置 `allow_scripts = true`。
- `folio dev` 会监听当前样式包。若重建失败，浏览器保留上一次成功的页面。检查终端中的文件名和行列，修改后再保存即可。

发布前运行 `folio build --strict-links`。程序会检查合并后的必填项、配色 ID 引用、侧栏和目录是否被明确设在同一侧，以及文件和站内链接是否可用。
