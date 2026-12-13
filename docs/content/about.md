+++
title = "关于文档站"
description = "说明 Formlight Folio 文档站的构建方式与仓库源码位置。"
article = false
+++

# 关于文档站

这是 [Formlight Folio](https://github.com/Rukkhadevata123/formlight-folio) 仓库中可独立构建的基础文档。直接构建 `docs/` 可以查看默认主题。[线上文档站](https://yoimiyalove.top/formlight-folio/)还使用灯塔样式包，并收录主题参考和配置下载。请按[文档站构建说明](https://github.com/Rukkhadevata123/formlight-folio/tree/main/examples/docs-site)在本地复现完整站点。

同时，本页也是一个**普通页（`article = false`）**示例：

- 它不会出现在首页文章列表、年份归档或 RSS 订阅源中；
- 它依然会被纳入全文搜索索引（按 `Ctrl+K` / `Cmd+K` 可搜到），并参与跨页坏链与锚点检查；
- 普通页默认不继承站点 `[license]`，只在自身显式配置 `license` 时才显示页脚许可条。

## 源码位置

- 仓库主页：<https://github.com/Rukkhadevata123/formlight-folio>
- 文档源文件：仓库内 `docs/` 目录
- 文档部署工作流：仓库内 `.github/workflows/docs.yml`
- 发行包下载：<https://github.com/Rukkhadevata123/formlight-folio/releases/latest>
