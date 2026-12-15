# 用 CSS 定制内置主题

站点可以用 `data-folio` 选组件、用 `data-folio-page` 选页面、用文章头中的 `style` 区分文章。改 CSS、TOML 和 Markdown 后，运行同一个 `folio` 即可看到结果，无需重新编译模板。参见[主题配置和编辑器提示](../reference/README.md)。

## 选择样式包

两套示例都使用 Folio 2.1.0。点图片看原图，点包名查看启用方法。

- [![青岚首页预览，山水横幅下按日期排列随笔和引文](../themes/mist/preview.png)](../themes/mist/preview.png) [**青岚 · Mist**](../themes/mist/README.md)　用单栏和衬线标题读长文。
- [![索引首页预览，常用入口下方是手册目录、精选文章和分类](../themes/index/preview.png)](../themes/index/preview.png) [**索引 · Index**](../themes/index/README.md)　用紧凑条目查命令和指南。

把选中的目录完整复制到站点的 `themes/` 下。在 `folio.toml` 的 `[theme]` 中填写目录名。站点根目录的 `theme.toml` 只写自己的覆盖项。下面的 PowerShell 命令在仓库根目录运行，把 `mist` 换成 `index` 就能试另一套。

```powershell
$pack = 'mist'
$site = "artifacts/demo-$pack"
folio new $site
New-Item -ItemType Directory -Path "$site/themes" | Out-Null
Copy-Item -LiteralPath "examples/themes/$pack" -Destination "$site/themes" -Recurse
Add-Content -LiteralPath "$site/folio.toml" -Value "`n[theme]`nname = '$pack'"
folio build --site $site --strict-links
folio dev --site $site
```

新站只有一篇欢迎文章。预览图中的文章、导航和链接由各自的示例站提供。切换时先把另一个包复制到 `themes/`，再修改 `name`。停用时移除整个 `[theme]` 表，检查站点是否仍引用包内配色和图片，运行 `folio build --strict-links` 清理上次发布的受管资源。站点自己的样式表和文章不受影响。

## 先试一份样式表

把 [custom.css](custom.css) 放到站点的 `static/custom.css`。首页卡片会多一条强调色侧边线，顶栏按钮的圆角变小，侧栏和正文的间距也会变化。这个示例只用公开的组件属性和主题变量。

在仓库根目录用 PowerShell 运行下列命令。示例使用新目录，请保留自己的站点配置。若使用发行包，把 `$folio` 改成解压后的程序路径。

```powershell
$folio = (Resolve-Path -LiteralPath build/release-win/folio.exe).Path
& $folio new artifacts/demo-single
Copy-Item -LiteralPath examples/styles/custom.css -Destination artifacts/demo-single/static/custom.css
& $folio build --site artifacts/demo-single --strict-links
& $folio preview --site artifacts/demo-single --port 8080
```

访问 <http://127.0.0.1:8080/>，打开第一篇文章，检查正文行距。用 Ctrl+C 结束预览。

## 拆成多份样式表

[渡口手记](journal/)包含两篇文章，每页显示一篇。[site.css](journal/static/styles/site.css) 设置全站宽度、字体、卡片和导航，[journal.css](journal/static/styles/journal.css) 单独处理首页横幅、文章目录和日记正文。[theme.toml](journal/theme.toml) 按下列顺序引入它们。

```toml
[assets]
stylesheets = ["styles/site.css", "styles/journal.css"]
```

在同一个终端运行以下命令。复制操作会替换新建示例站的默认配置和欢迎文章。

```powershell
& $folio new artifacts/demo-journal
Copy-Item -Path examples/styles/journal/* -Destination artifacts/demo-journal -Recurse -Force
& $folio build --site artifacts/demo-journal --strict-links
& $folio preview --site artifacts/demo-journal --port 8081
```

打开 <http://127.0.0.1:8081/>。首页翻页再后退，两页卡片都应保留相同的侧边线。点开「渡口」标签，标签详情页的卡片使用另一种颜色。比较[最后一班渡船](journal/content/hello.md)和[从老桥走到码头](journal/content/walk.md)，只有前者采用日记排版。停止预览后可运行 `& $folio dev --site artifacts/demo-journal`，边改样式边看效果。

<a id="presets"></a>

## 选择内置布局和卡片

只想让博客首页和标签页用双列卡片时，在 `theme.toml` 中填写以下配置。

```toml
[layout]
article_list = "cards"
```

卡片按列表的实际可用宽度排成一列或两列，每页最后一张单独成行时铺满。点卡片留白即可打开文章，分类和标签各有自己的链接。用 Tab 可以分别选中这些链接，关闭 JavaScript 后仍可使用。

做文档站时，可以把 [guides.toml](guides.toml) 复制到新建站点的根目录，命名为 `theme.toml`。示例用 `folio new` 自带的 `content/hello.md` 作为入口，并把下载链接放在首页介绍旁。使用 2.0.0 时请删掉 `profile_position` 一行。已有站点请合并所需字段，并将按钮目标换成自己的入门页。

```toml
[layout]
preset = "docs"

[hero]
button = { text = "快速入门", link = "getting-started.md" }

[feed]
title = "使用指南"

[features]
related_articles = false
```

| `layout.preset` | 省略其他布局字段时的效果 |
| --- | --- |
| `blog`（默认） | 首页列表标题与归档导航横跨内容区，下面是文章列表和资料栏 |
| `docs` | 列表标题和归档导航放在指南栏内，文章使用 `cards`，资料卡第一条链接突出显示 |
| `minimal` | 首页采用窄列和分隔线，归档导航移到列表末尾，默认省略资料栏、文章侧栏和目录 |

三套布局已编译进同一个程序。显式设置的 `article_list`、`sidebar` 和 `toc` 优先于预设。例如 `docs` 加 `article_list = "list"` 可以恢复单列列表，`minimal` 加 `toc = "right"` 可只恢复文章目录。

`[hero]` 启用首页横幅，省略 `button` 时显示「向下阅读 ↓」，跳到当前页的 `#rf-articles`。自定义按钮要同时提供非空的 `text`、`link`。链接遵循主导航规则，支持站点相对路径及不含凭据的 HTTP(S) 地址。指向 Markdown 文件时，首页和各分页都使用该文章实际的输出路径，保留查询参数和片段。

`[feed]` 的 `title` 独立控制首页列表标题，默认为「最新文章」。没有横幅也能设置。按钮文字与标题均按纯文本输出，标题不可只含空白。

### 把资料卡放到首屏

从 2.1.0 起，可在 `theme.toml` 中把常用入口放到横幅右侧。没有横幅时，资料卡与站点标题和简介并排。屏宽小于 960px 时，读者依次看到介绍、资料卡和文章列表。

```toml
[layout]
profile_position = "intro"

[profile]
name = "常用入口"
links = [{ text = "第一篇文章", link = "hello.md" }]
```

`intro` 只移动资料卡。精选和分类仍随首页资料栏显示或隐藏。即使使用 `minimal` 或设置了 `sidebar = "hidden"`，首屏仍能放资料卡。想让资料卡回到列表旁，在 `[layout]` 中写入 `profile_position = "sidebar"` 即可覆盖样式包的选择。

省略 `[profile]` 且样式包未提供资料卡时，介绍区占满可用宽度。提供资料卡时，`name` 必填，头像、简介和链接可省略。首页及各分页共用这份配置。

### 按需关闭组件

三个预设都默认开启下表各项。在 `[features]` 下将任意项设为 `false` 即可关闭对应组件。省略字段或写回 `true` 即可恢复。

| 字段 | 关闭时的变化 |
| --- | --- |
| `search` | 移除搜索按钮、对话框、Ctrl/Cmd+K 快捷键和搜索专用脚本、样式。停止生成 `search-index.json` 及带指纹的副本，重新发布时清理上次生成的两份索引。原来直接指向索引的链接需要一并调整 |
| `reading_progress` | 去掉顶部阅读进度条 |
| `back_to_top` | 去掉回到顶部按钮 |
| `related_articles` | 跳过文章相关性排序，去掉相关文章 |
| `reading_time` | 去掉文章页、首页和标签页卡片的阅读时间，保留日期与标签 |
| `previous_next` | 去掉文章末尾的上一篇、下一篇。首页分页照常使用 |

<a id="reading"></a>

## 调整字体、布局和动效

把 [reading.toml](reading.toml) 合并到站点根目录的 `theme.toml`。也可以只选其中几项。例如把目录放到文章左侧，使用网格列出文章，并关闭内置动效。

```toml
[typography]
font_size = 17
line_height = 1.9

[layout]
toc = "left"
article_list = "grid"

[animation]
enabled = false
```

### 字体与回退

`[typography]` 下的 `body_font`、`heading_font`、`code_font` 各接受一个字体族名，分别优先用于正文、标题和等宽文本。名称支持中文、空格、引号和反斜杠。程序会去掉首尾空白，再以 CSS 字符串形式转义。请省略不需要的字段。空名称、控制字符、逗号、分号、花括号、圆括号和尖括号会触发配置错误。

如果字体未安装、文件加载失败或缺少某个字形，正文回退到内置系统字体，标题回退到正文。等宽文本依次回退到 `GoogleSansCode`、`Cascadia Code`、`JetBrains Mono`、`ui-monospace`、`Consolas`、`Microsoft YaHei UI`、`monospace`。在 Windows 上，微软雅黑可补齐等宽字体缺少的中文字形。字体名本身不会触发网络下载。

`font_size` 接受 12–24 的整数，单位为像素。省略时尊重浏览器基础字号。`line_height` 接受 1–3 的有限数。省略时根元素行高为 1.8 倍，文章正文为 1.88 倍。显式填写后两者使用同一个倍数。代码、表格和打印保留独立排版。

### 随站托管字体

想让[青岚](../themes/mist/README.md)的标题在不同设备上都用 Noto Serif SC，可以把字体放在自己的站点里。无需改动样式包或重新编译 Folio。

先确认字体允许随站分发，按许可保留署名和许可文件。将可变字体放到 `static/fonts/NotoSerifSC.woff2`，在 `static/styles/fonts.css` 中写入以下规则。`url()` 从样式表所在目录起算，站点部署在子路径下也能找到字体。

```css
@font-face {
    font-family: "Noto Serif SC";
    src: url("../fonts/NotoSerifSC.woff2") format("woff2");
    font-weight: 200 900;
    font-display: swap;
}
```

如果拿到的是可变字体的 TTF 文件，也可以直接使用。把 `url()` 中的文件名换成实际文件名，格式改为 `format("truetype")`。

在站点根目录的 `theme.toml` 中加载样式表，并让标题使用同名的字体族。已有 `stylesheets` 时把路径追加到原数组，已有 `[typography]` 时在原表里设置 `heading_font`。

```toml
[assets]
stylesheets = ["styles/fonts.css"]

[typography]
heading_font = "Noto Serif SC"
```

正文和代码也可以用同样的方法，分别设置 `body_font` 和 `code_font`。如果用的是单个字重的常规体，把 `font-weight` 改成 `400`。独立的粗体、斜体文件各写一条同名的 `@font-face`，用 `font-weight` 和 `font-style` 区分。

在站点根目录运行 `folio dev`。打开浏览器开发者工具，禁用缓存后刷新文章页，在「网络」中确认字体从本站加载，再检查标题实际使用的字体。

停用时一并移除配置、对应的 CSS 声明和不再使用的字体文件。如果只改字体名，`static/` 中的文件仍会随站发布。

### 布局规则

| `[layout]` 字段 | 可选值与行为 |
| --- | --- |
| `max_width` | 内容宽度上限，800–2400 像素的整数，默认 1380。没有文章侧栏时另设 1080 像素上限，同时没有目录时为 860 像素，取较小值 |
| `preset` | `blog`、`docs`、`minimal`。参见[预设与卡片](#presets) |
| `sidebar` | `left`、`right`、`hidden`。博客和文档布局默认首页资料栏在右，文章侧栏在左。指定后两种页面都采用该位置。顶层 `sidebar` 链接列表仍用于配置文章快捷导航 |
| `profile_position` | `sidebar`（默认）随首页资料栏显示或隐藏，`intro` 放在[首页介绍旁](#把资料卡放到首屏) |
| `toc` | `left`、`right`、`hidden`。博客和文档布局的文章目录默认在右，文章没有可列出的标题时自动省略 |
| `article_list` | `list` 单列，`cards` 最多两列且整卡可点，`grid` 按宽度自动分列，`compact` 缩小间距并在屏幕上隐藏摘要。首页、分页和标签详情共享此设置 |
| `header` | 默认 `sticky`。`fixed` 将导航固定在视口顶部，`static` 让导航随页面滚走 |
| `density` | 默认 `normal`。`compact` 缩小列表和面板间距，`comfortable` 增加留白 |

文章页两栏都显示且只指定一栏位置时，另一栏自动放到对侧。若明确将两栏设在同一侧，构建会标出后写的值。隐藏一栏会同时省略它的桌面和移动端标记。屏宽小于 1120px 时侧栏折叠，小于 960px 时目录折叠，首页资料栏移至文章列表下方。

从 2.1.0 起，三套布局在屏宽不超过 820px 时都使用单行顶栏。展开「导航」可以切换页面，正文位置保持不变。长目录可在面板内滚动。开启脚本时，按 Esc 会收起面板并将焦点移回开关。

### 面板与边框

从 2.1.0 起，可在 `theme.toml` 的 `[appearance]` 中设置 `frame`。例如，保留博客的文章顺序和侧栏位置，给卡片与阅读页加上描边。

```toml
[appearance]
frame = "outlined"
```

| `frame` | 外观 | 默认使用的布局 |
| --- | --- | --- |
| `flat` | 正文融入页面，列表用分隔线区分条目 | `minimal` |
| `outlined` | 正文与卡片用 2px 描边，两侧导航的边框较淡 | `docs` |
| `raised` | 面板有浅描边与短投影，连续列表减轻投影 | `blog` |

省略 `frame` 时先继承样式包的设置。站点和包都省略时，按最终选定的布局取上表默认值。更换边框不影响配色、列数和目录位置。宽度小于 720px 时正文让出外框空间，代码、表格和图表仍有独立边界。

### 圆角和动效

`[shape]` 支持 `extra_small`、`small`、`medium`、`large`、`extra_large`，依次默认为 6、8、12、16、20 像素。每项接受 0–100 的整数。头像和配色圆点保留圆形。

`[animation]` 默认开启内置动效，省略 `duration` 时沿用各组件原本的时长。显式填写 `duration` 可把过渡、弹窗和分页动画统一为 0–2000 毫秒的整数。`enabled = false` 或 `duration = 0` 都会关闭内置动效和平滑滚动。系统选择减少动态效果时始终优先。平滑滚动的具体时长由浏览器决定。

<a id="palettes"></a>

## 添加樱花粉和海蓝

新站可以把 [palettes.toml](palettes.toml) 的内容复制到 `theme.toml`。已有站点可将下列配置放在顶层字段之后。若已定义 `[appearance]`，将字段合并到原表。

```toml
[appearance]
mode = "system"
default_palette = "sakura"
show_palette_picker = true

[[palette]]
id = "sakura"
name = "樱花粉"
hue = 350
chroma = 0.15
tertiary_hue = 280
```

每增加一套配色就追加一个 `[[palette]]` 表，五个字段都要填写。完整示例还包含 `ocean`。保存后运行 `folio build --strict-links`，在顶栏打开主题色菜单。按方向键移动，Home 和 End 跳到首尾，Enter 或空格确认，Esc 关闭并回到触发按钮，Tab 离开菜单。

| 字段 | 规则 |
| --- | --- |
| `id` | 区分大小写，用英文字母开头，后面可用英文字母、数字、`_` 和 `-`。同一文件内不能重复声明 |
| `name` | 菜单显示名，去除首尾空白后必须有内容，内部不能含控制字符 |
| `hue`、`tertiary_hue` | 主色相和第三色相，取 0 到 360 度的有限数，包含端点 |
| `chroma` | 浅色主色和菜单色块使用的色度，取 0 到 0.4 的有限数，包含端点。深色主色沿用内置色度 |

内置顺序为 `atri`（晴空蓝）、`yoimiya`（绯霞红）、`forest`（松林绿）、`gentoo`（鸢尾紫）。使用内置 ID 可以替换该项并保留其位置，新 ID 按声明顺序追加。

### 首次访问和偏好恢复

- `mode` 可选 `system`、`light` 或 `dark`，默认跟随系统。`default_palette` 默认为 `atri`，也可以指定已声明的配色 ID。
- 浏览器中保存的有效选择优先于站点默认值。访客主动选择跟随系统后，刷新仍跟随系统。保存的配色已删除时回到站点默认值。若配置本身指向不存在的 ID，构建会报告错误位置。
- `show_palette_picker = false` 隐藏配色菜单，固定使用站点默认配色。旧偏好留在浏览器中，重新开放菜单后可恢复。明暗切换独立可用。
- 禁用 JavaScript 时直接使用站点默认值。浏览器存储不可用时仍可切换，刷新后恢复站点默认值。

## 选择组件和页面

下表的名称用于属性选择器，例如 `[data-folio="card"]`。模板内部类名和脚本使用的 `data-page`、`data-toc` 等属性可能随实现调整。没有渲染的可选组件不会留下占位元素。

| `data-folio` | 作用范围 |
| --- | --- |
| `header` | 全站顶栏，包含桌面和移动导航 |
| `hero` | 配置了 `[hero]` 的首页横幅 |
| `profile` | 首页及分页上的资料卡，两种位置共用 |
| `feed` | 首页文章列表和分页区。翻页时保留此区域，替换里面的内容 |
| `card` | 首页和标签详情页的单篇文章卡片 |
| `sidebar` | 首页侧栏，或文章页的桌面侧栏和移动折叠菜单 |
| `article` | Markdown 页的文章主体，含标题、元数据、正文及可选许可 |
| `prose` | 文章正文，不含文章标题和元数据 |
| `toc` | 有目录时的桌面目录和移动折叠目录 |
| `footer` | 站点页脚，文章许可单独显示 |

文章的侧栏和目录可能各有两个元素，视口宽度决定显示哪一个。自定义时保留原来的显示规则和键盘焦点提示。只想改变颜色、字体或间距时，避免覆盖 `display` 和 `outline`。

| `body` 的 `data-folio-page` | 页面 |
| --- | --- |
| `home` | 首页及后续分页 |
| `article` | 由 Markdown 渲染的文章和 `article = false` 普通页面 |
| `archive` | 年份、分类、标签索引 |
| `tag-detail` | 单个标签的文章列表 |
| `404` | 未找到页面 |

只改首页卡片时，把页面选择器放在组件前面。

```css
[data-folio-page="home"] [data-folio="card"] {
    border-inline-start: 4px solid var(--md-tertiary);
}
```

## 只改选中的文章

在 Markdown 开头的 TOML 中写入 `style`。有 `[license]` 等表时，把它放在第一个表头之前。

```markdown
+++
title = "最后一班渡船"
style = "journal"
+++

## 开船之前
```

名称区分大小写，以英文字母开头，后面可用英文字母、数字、连字符和下划线。省略字段时没有 `data-style` 属性。空字符串、空格、路径或 CSS 声明会触发带行列的构建错误。

`style` 只给当前页的 `<article>` 添加 `data-style="journal"`。同名样式表不会自动加载，首页、标签卡片和相邻文章也不会继承它。把以下规则放入已加载的 CSS 即可。

```css
[data-folio="article"][data-style="journal"] [data-folio="prose"] {
    font-size: 1.0625rem;
    line-height: 2;
}
```

## 变量与覆盖顺序

全站变量放在 `:root`，单个组件的调整可写在相应的 `[data-folio]` 选择器里。下表列出常用默认值。[变量参考](../../src/theme/default/styles/README.md)提供完整的字体回退顺序和颜色对应关系。

| 变量 | 默认值、单位和用途 |
| --- | --- |
| `--font-body`、`--font-heading` | 正文字体栈优先苹方、冬青黑体和微软雅黑 UI，标题默认跟随正文 |
| `--font-mono` | 等宽字体栈，优先使用本机 GoogleSansCode，回退到 Cascadia Code 等字体 |
| `--content-max`、`--gutter` | 内容最大宽度 `1380px`，两侧各留 `1.5rem`，可使用 CSS 长度 |
| `--shape-xs`、`--shape-sm`、`--shape-md`、`--shape-lg`、`--shape-xl`、`--shape-full` | 圆角半径依次为 `6px`、`8px`、`12px`、`16px`、`20px`、`9999px` |
| `--seed-h`、`--seed-c`、`--tert-h` | 默认配色 `atri` 的主色相、色度和第三色相分别为 `256`、`0.165`、`350`。色相以度计，色度无单位 |
| `--md-primary`、`--md-tertiary`、`--md-on-surface` | 强调色、辅助强调色和正文颜色。随配色和明暗模式变化，默认公式见[浅色](../../src/theme/default/styles/main/tokens.css.in)和[深色](../../src/theme/default/styles/main/dark.css.inc) |

内置样式先加载，接着加载合并配置生成的样式（如有），其后依次加载样式包、站点各自的 `assets.stylesheets` 列表，最后加载站点根目录的 `static/custom.css`。同一来源、层和重要性下，选择器优先级相同时后写的规则胜出。例如 `:root[data-seed="atri"]` 比单独的 `:root` 优先级高。调整色相时在根元素上覆盖，让依赖它的其他颜色一起重新计算。只在屏幕上生效的规则可放进 `@media screen`，避免影响打印。

## 字体、脚本与调试

- 在 `theme.toml` 的 `[assets]` 中按顺序填写 `stylesheets` 和 `scripts`。用 `/` 分隔路径，大小写与文件名一致，中文和空格直接写。只接受普通的 `.css` 或 `.js` 文件。避免网址、绝对路径、`..`、符号链接、重复条目或已自动加载的站点根样式 `static/custom.css`。
- `theme.toml` 中的资源路径从 `static/` 起算。CSS 的 `url()` 从样式表所在目录起算。构建生成的指纹文件仍在同一目录，路径中的中文和空格可直接写入带引号的 URL。
- 例如字体位于 `static/fonts/reading.woff2`，在 `static/styles/site.css` 中写 `url("../fonts/reading.woff2")`，在 `static/custom.css` 中写 `url("fonts/reading.woff2")`。用 `@font-face` 注册字体后再把族名放到 `--font-body` 等变量的字体栈首位。
- 只有 `[assets]` 下的 `scripts = ["scripts/custom.js"]` 等显式条目会作为站点脚本执行。它们能读取和修改页面及同源数据，只启用你信任的脚本。`defer` 脚本按内置全局、已授权的样式包、站点列表、文章专用的次序执行。首页局部翻页不会重新执行脚本，卡片交互可在 `[data-folio="feed"]` 上使用事件委托。
- 样式未生效时，先检查 `folio dev` 是否成功重建。失败时浏览器保留上一版。然后在开发者工具中核对页面和组件属性、被覆盖的规则与计算值，最后在网络面板检查带指纹的 CSS、字体和图片请求。
