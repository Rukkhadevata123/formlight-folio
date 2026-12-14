# 青岚 · 可复制的样式包

适用于 Formlight Folio 2.0.0。青岚使用内置的 `docs` 布局、双列卡片和一幅随明暗模式切换的山水插画。标题和简介来自站点配置。包内没有脚本、外部字体或网络依赖。

![青岚示例站，浅色首页](preview.png)

## 启用

将整个 `mist/` 目录复制到站点的 `themes/mist/`。在站点根目录的 `folio.toml` 添加下面的表，已有 `[theme]` 时直接修改其中的字段。

```toml
[theme]
name = "mist"
```

运行 `folio dev`。要从本仓库快速试用，可以在仓库根目录用 PowerShell 执行以下命令。示例使用新的 `artifacts/demo-mist/` 目录。

```powershell
$folio = (Resolve-Path -LiteralPath build/release-win/folio.exe).Path
$site = 'artifacts/demo-mist'
& $folio new $site
New-Item -ItemType Directory -Path "$site/themes" | Out-Null
Copy-Item -LiteralPath examples/themes/mist -Destination "$site/themes" -Recurse
Add-Content -LiteralPath "$site/folio.toml" -Value "`n[theme]`nname = 'mist'"
& $folio build --site $site --strict-links
& $folio dev --site $site
```

打开 <http://127.0.0.1:8080/>。新站初始只有一篇文章，添加更多文章后卡片会自动分列。预览图中使用了示例文章和导航，复制包时不会改动站点内容。

## 覆盖、切换和更新

站点自己的修改保存在根目录的 `theme.toml`。例如希望保留青岚的插画和配色，改用单列文章并将卡片圆角放大到 24 像素，可以写入以下内容。

```toml
[layout]
article_list = "list"

[shape]
large = 24

[hero]
button = { text = "读第一篇", link = "hello.md" }
```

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
