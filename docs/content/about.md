+++
title = "关于文档站"
description = "说明 Formlight Folio 文档站的构建方式与仓库源码位置。"
article = false
+++

# 关于文档站

本站是 [Formlight Folio](https://github.com/Rukkhadevata123/formlight-folio) 的官方用户文档站，本身由 Formlight Folio v1.0.0 使用默认内置主题构建，并通过本仓库独立的 GitHub Pages 工作流自动验证与部署。

同时，本页也是一个**普通页（`article = false`）**示例：

- 它不会出现在首页文章列表、年份归档或 RSS 订阅源中；
- 它依然会被纳入全文搜索索引（按 `Ctrl+K` / `Cmd+K` 可搜到），并参与跨页坏链与锚点检查；
- 普通页默认不继承站点 `[license]`，只在自身显式配置 `license` 时才显示页脚许可条。

## 源码位置

- 仓库主页：<https://github.com/Rukkhadevata123/formlight-folio>
- 文档源文件：仓库内 `docs/` 目录
- 文档部署工作流：仓库内 `.github/workflows/docs.yml`
- 发行包下载：<https://github.com/Rukkhadevata123/formlight-folio/releases/tag/v1.0.0>
