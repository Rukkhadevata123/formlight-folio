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

[文档站](https://yoimiyalove.top/formlight-folio/) · [MIT 许可证](LICENSE)
