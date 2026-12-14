# Formlight Folio

Formlight Folio 是一个用 C++23 编写的静态站点生成器，适合个人博客、技术笔记和项目文档站。用 Markdown 写正文、TOML 配置站点，内置主题提供明暗模式、全文搜索、代码高亮、KaTeX 和 Mermaid。

从[最新稳定版](https://github.com/Rukkhadevata123/formlight-folio/releases/latest)下载 Windows x64 的 ZIP 或 Linux x64 的 tar.gz。两个平台的下载、校验和解压命令见[快速入门](https://yoimiyalove.top/formlight-folio/getting-started.html)。

将解压后包含 `folio` 或 `folio.exe` 的目录加入 PATH，然后在终端运行以下命令。

```sh
folio new my-site
cd my-site
folio dev
```

打开 <http://127.0.0.1:8080/>，修改 `content/hello.md` 并保存即可看到更新。按 Ctrl+C 退出，运行 `folio build --strict-links` 生成 `public/`。

## 自定义内置主题

新站无需配置主题。想微调样式时，把 CSS 写到 `static/custom.css`，保存后 `folio dev` 会自动重建。也可以在站点根目录的 `theme.toml` 里选择布局、配色和组件。下面的配置用双列卡片展示文章，限制页面宽度并选用松林绿。

```toml
[layout]
article_list = "cards"
max_width = 1440

[appearance]
default_palette = "forest"
```

只写需要覆盖的字段。模板和默认样式已编译进程序，修改站点配置无需重新编译。

| 想做什么 | 从这里开始 |
| --- | --- |
| 查看字段和取值 | [配置参考](examples/reference/theme_reference.generated.md) · [TOML 示例](examples/reference/theme_example.generated.toml) · [用本地 JSON Schema 开启编辑器提示](examples/reference/README.md) |
| 调整字体、布局、配色和组件 | [阅读布局](examples/styles/reading.toml) · [文档卡片](examples/styles/guides.toml) · [自定义配色](examples/styles/palettes.toml) |
| 加载多份 CSS 或 JS，单独设置一篇文章 | [样式指南](examples/styles/README.md) · [可直接复制的完整小站「渡口手记」](examples/styles/journal/) |
| 查找 CSS 变量和默认值 | [默认主题的样式变量](src/theme/default/styles/README.md) |
| 复制一套 2.1.0 样式包 | [预览与启用](examples/styles/README.md#选择样式包) · [青岚 · 长文阅读](examples/themes/mist/README.md) · [索引 · 手册查阅](examples/themes/index/README.md) |
| 在本地运行官方文档站 | [组装、构建与预览](docs-site/README.md) · [灯塔 · 官方文档站](docs-site/themes/beacon/README.md) |

[文档站](https://yoimiyalove.top/formlight-folio/) · [MIT 许可证](LICENSE)
