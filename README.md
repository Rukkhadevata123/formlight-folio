# Formlight Folio

Formlight Folio 是一个用 C++23 编写的静态站点生成器，适合个人博客、技术笔记和项目文档站。用 Markdown 写正文、TOML 配置站点，内置主题提供明暗模式、全文搜索、代码高亮、KaTeX 和 Mermaid。

从[最新稳定版](https://github.com/Rukkhadevata123/formlight-folio/releases/latest)下载 Windows x64 的 ZIP 或 Linux x64 的 tar.gz。两个平台的下载、校验和解压命令见[快速入门](https://yoimiyalove.top/formlight-folio/getting-started.html)。

将解压后包含 `folio` 或 `folio.exe` 的目录加入 PATH，然后在终端运行：

```sh
folio new my-site
cd my-site
folio dev
```

打开 <http://127.0.0.1:8080/>，修改 `content/hello.md` 并保存即可看到更新。按 Ctrl+C 退出，运行 `folio build --strict-links` 生成 `public/`。

## 自定义样式和脚本

只改样式时，新建 `static/custom.css` 即可。使用当前开发版（计划随 2.0.0 发布）时，可以通过 `data-folio` 选择组件、`data-folio-page` 限定页面，或用文章头的 `style = "journal"` 单独调整一篇文章。参见[样式指南和两套可运行示例](examples/styles/README.md)。

开发版也可以在站点根目录的 `theme.toml` 中调整内置样式。例如把内容区上限设为 1440 像素，取消中号圆角，并把页面基础行高调到 1.95 倍。

```toml
[layout]
max_width = 1440

[shape]
medium = 0

[typography]
line_height = 1.95
```

保存后运行 `folio build`，或让 `folio dev` 自动重建。只填写需要调整的字段，省略时使用[内置默认值](src/theme/default/styles/README.md)。改站点配置无需编译程序。

想用整张可点击的双列卡片，在 `[layout]` 下写 `article_list = "cards"`。文档站可以直接写 `preset = "docs"`，同时启用卡片和项目介绍样式。[布局与组件指南](examples/styles/README.md#presets)还有极简布局、首页按钮、列表标题和六个开关的示例。

要在多个站点复用同一套外观，可以把[青岚样式包](examples/themes/mist/README.md)复制到站点的 `themes/mist/`，再在 `folio.toml` 中选择它。包提供配色、布局和随明暗模式切换的山水插画。站点自己的 `theme.toml` 可以逐项覆盖包配置。移除 `[theme]` 表即可停用。

```toml
[theme]
name = "mist"
```

要把文章目录移到左边、切换首页网格和调整字体，可参考[阅读布局示例](examples/styles/reading.toml)及[字体、布局和动效指南](examples/styles/README.md#reading)。正文行高未配置时保留 1.88 倍，显式设置 `line_height` 后与页面基础行高同步。

想调整主题色，可以把[樱花粉和海蓝示例](examples/styles/palettes.toml)合并到 `theme.toml`。示例保留四套内置配色，首次访问默认使用樱花粉。访客可以在顶栏切换配色，刷新后保留选择。[配色指南](examples/styles/README.md#palettes)介绍取值范围、默认偏好和键盘操作。

多个本地文件放在 `static/` 下，在同一份 `theme.toml` 中列出加载顺序。

```toml
[assets]
stylesheets = ["styles/fonts.css", "styles/colors.css"]
scripts = ["scripts/custom.js"]
```

- 路径相对于 `static/`，用 `/` 分隔，大小写与文件名一致。中文和空格直接写。仅接受普通的 `.css` 或 `.js` 文件。请勿填写网址、绝对路径、`..`、符号链接、重复条目或已自动加载的根目录 `custom.css`。
- 页面依次引入内置样式、配置生成的样式、样式包列表、站点列表和 `static/custom.css`。相同优先级下，后面的规则可以覆盖前面的规则。原文件和带内容指纹的副本放在同一目录，样式表里的图片和字体仍可用相对路径引用。
- 只列出可信的脚本。样式包脚本默认关闭，需由站点在 `folio.toml` 的 `[theme]` 下明确开启 `allow_scripts = true`。`defer` 脚本按内置全局、已授权的包、站点列表、文章专用的顺序执行。首页局部分页时不会重新执行。

[文档站](https://yoimiyalove.top/formlight-folio/) · [MIT 许可证](LICENSE)
