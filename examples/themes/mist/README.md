# 青岚 · Mist

适用于 Formlight Folio 2.1.0。青岚用 `minimal` 单栏布局和 `flat` 分隔线呈现随笔。标题采用本机衬线字体，正文行距为字号的 1.95 倍。浅色时山间有落日，深色时切换成月色。窄屏上插图移到介绍下方，日期和分类回到标题上方。

[![渡口手记的首页，左侧列出日期和分类，右侧是标题与引文](preview.png)](preview.png)

## 启用

将 [mist 目录](./) 复制到站点的 `themes/mist/`，在站点根目录的 `folio.toml` 中选择它。已有 `[theme]` 时只改 `name`。

```toml
[theme]
name = "mist"
```

运行 `folio dev`。横幅默认显示站点标题、简介和阅读入口。试读时可以复制[渡口手记的文章](../../styles/journal/content/)到新站的 `content/` 下。图中另加了几篇随笔和导航，包内没有预置文章。

## 覆盖、切换和更新

在站点的 `theme.toml` 中可以换掉标题字体，选择其他边框，或让读者从横幅直接进入一篇文章。下面的 `hello.md` 来自 `folio new`，已有站点请改成自己的文章路径。

```toml
[typography]
heading_font = "Songti SC"

[appearance]
frame = "outlined"

[hero]
button = { text = "读第一篇", link = "hello.md" }
```

[山水插画](static/images/ridge.svg)仅在 `hero.background.mode = "none"` 时出现，改用本地背景图或 Bing 后自动让位。包内无脚本和外部字体，样式与插画采用 [MIT 许可](LICENSE)。[样式指南](../../styles/README.md#选择样式包)提供新站试用命令和切包步骤。

| 配置 | 规则 |
| --- | --- |
| 字段与子表 | 先读取内置默认值，再读取包内的 `theme.toml`，最后读取站点的 `theme.toml`。逐字段覆盖，`false`、`0` 和显式写回的默认值同样生效。仅在字段允许时可用空字符串清除可选文本或图片 |
| `sidebar` 和 `profile.links` | 站点显式给出的数组整体替换包内数组，`[]` 可清空 |
| `[[palette]]` | 同一文件内 ID 必须唯一。站点的同 ID 完整配色替换包内配色并保留位置，其他配色按声明顺序追加。合并完成后检查默认配色引用 |
| `assets.stylesheets` | 依次加载内置样式、合并配置生成的样式、包列表、站点列表和站点 `static/custom.css`。各列表内部保持声明顺序。CSS 选择器优先级仍然生效 |
| `assets.scripts` | 包脚本默认关闭。只对可信包在站点 `folio.toml` 的 `[theme]` 下写 `allow_scripts = true`。启用后加载顺序为内置全局脚本、包列表、站点列表、文章专用脚本。更换包时先移除授权再检查新包 |

切换时把另一个包放到并列目录，再修改 `name`。移除整个 `[theme]` 表即可停用，站点自己的配置和 `static/custom.css` 仍然有效。若站点引用了包专属的配色或资源，切换时也要调整这些引用。更新同名包时用新版本完整替换包目录，保留站点根目录的配置。

`folio dev` 监听当前包的配置和静态目录。配置无效或包缺失时，已经运行的预览会保留上一次成功的页面，修复后自动重建。正式发布前运行 `folio build --strict-links`，由发布清单清理旧包的受管文件。

## 制作自己的包

```text
themes/mist/
├── theme.toml
├── static/
│   ├── styles/mist.css
│   └── images/ridge.svg
├── preview.png
├── LICENSE
└── README.md
```

- 包名为一个目录名，以英文字母开头，后续允许英文字母、数字、下划线和连字符。避开 Windows 保留设备名。目录拼写与 `name` 保持一致。
- 必须提供 [theme.toml](theme.toml)，可只包含需要覆盖的字段。仅站点的 `folio.toml` 可以选择包，包内不能继续引用包。建站程序始终使用预编译模板。
- `static/` 可选。包内的 CSS、脚本和本地图片路径以包自己的 `static/` 为根，导航和按钮仍按站点链接解析。文件发布到 `assets/themes/mist/`，保留子目录。声明的样式表与已启用的脚本同时保留原名和带指纹的副本。[mist.css](static/styles/mist.css) 中的 `../images/ridge.svg` 在两种文件名下都能找到插画。
- 请用可移植的普通文件和目录，避免符号链接、目录联接及越界路径。只把准备公开的资源放入 `static/`。脚本授权关闭时，包内 `.js`、`.mjs`、`.cjs` 文件不发布。其他静态文件按原内容发布，来源不明的 HTML、SVG 和 CSS 也需要审查。
- `preview.png`、[LICENSE](LICENSE) 和说明放在包根目录供分发时查看，不会自动发布。分发修改版时注明适用的 Folio 版本，并保留原有许可及第三方资源的许可。
