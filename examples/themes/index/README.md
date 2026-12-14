# 索引 · Index

适用于 Formlight Folio 2.1.0。索引用 `docs` 布局和 `outlined` 描边展示工具手册。桌面上可以横向扫读分类、标题和等宽标签。窄屏上常用入口移到介绍下方，标签排在标题下一行。明暗模式都跟随站点配色。

[![Git 协作手册的首页，右栏依次是三个常用入口、四篇精选和分类计数](preview.png)](preview.png)

## 启用

将 [index 目录](./) 复制到站点的 `themes/index/`。在站点根目录的 `folio.toml` 中选择它。已有 `[theme]` 时只改 `name`。

```toml
[theme]
name = "index"
```

运行 `folio dev`。包内[配置](theme.toml)指定了资料卡的位置，站点提供文字和链接。没有 `[profile]` 时标题和简介占满首行。新站可以先把下面的配置写入站点的 `theme.toml`，使用欢迎文章、年份归档和项目仓库。

```toml
[feed]
title = "手册目录"

[profile]
name = "常用入口"
links = [
    { text = "快速入门", link = "hello.md" },
    { text = "文章归档", link = "archives.html" },
    { text = "GitHub", link = "https://github.com/Rukkhadevata123/formlight-folio" },
]
```

## 用自己的内容排版

- 图中的 Git 手册用五条一页的列表。将 `folio.toml` 的 `[site]` 下的 `page_size` 设为 `5`，填写 `title` 和 `description`。常用入口换成读者最常查的三篇文章。也可以从[建站手册](../../styles/guides.toml)起步，省略 `[hero]` 表即可使用图中的短介绍。
- 在几篇常查文章的开头添加 `star = true`，让它们出现在精选栏。预览选了首页列表之外的四篇。`category = ["分支"]` 和 `tags = ["switch"]` 分别链接到分类和标签页。只有文章中实际使用了分类或标签，才会生成对应的索引页。点一行的空白处可直接打开文章。
- 在站点的 `theme.toml` 中写入以下设置，可让资料卡回到列表旁，并用双列卡片展示摘要。横排样式只用于 `compact` 列表。

```toml
[layout]
profile_position = "sidebar"
article_list = "cards"
```

[样式表](static/styles/index.css)直接使用内置配色变量和等宽字体栈，无脚本、插画和外部字体，采用 [MIT 许可](LICENSE)。[样式指南](../../styles/README.md#选择样式包)包含新站试用命令、覆盖顺序、切换与停用方法。
