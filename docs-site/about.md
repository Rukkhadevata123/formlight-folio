+++
title = "关于文档站"
description = "查看本站使用的文档布局、灯塔样式包和配置文件。"
article = false
+++

# 关于文档站

本站用 Formlight Folio 2.0.0 构建。首页采用内置的 `docs` 布局，横幅和项目卡使用[灯塔样式包](guides/beacon.md)。切换顶栏的明暗模式，可以看到同一座灯塔的白天和夜晚。

## 从本站的配置开始

- [站点与主题配置](https://github.com/Rukkhadevata123/formlight-folio/tree/main/docs-site)决定顶部导航、首页入口和项目卡上的链接。
- [配置主题与编辑器提示](guides/theme.md)介绍如何给自己的站点选择布局和样式包。[字段速查表](guides/theme_reference.generated.md)列出了内置字段的取值。
- [用 CSS 定制内置主题](guides/styles.md)介绍组件选择器和单篇文章样式。[变量参考](guides/css-variables.md)列出默认字体、颜色和间距。在[样式包预览](guides/styles.md#选择样式包)里可以对照 2.1.0 的[青岚](guides/mist.md)和[索引](guides/index-pack.md)。
- [在本地构建本站](guides/docs-site.md)可以复现线上布局。要了解配置如何生成 C++ 和 CSS，请阅读[主题配置编译器说明](guides/theme-compiler.md)。

本站的[指南原文](https://github.com/Rukkhadevata123/formlight-folio/tree/main/docs/content)使用 Markdown 编写。本文和参考页设置了 `article = false`。它们可通过全文搜索找到，首页卡片、归档与订阅只收录文章。

## 项目

[下载稳定版](https://github.com/Rukkhadevata123/formlight-folio/releases/latest) · [GitHub 仓库](https://github.com/Rukkhadevata123/formlight-folio) · [参与开发](contributing/maintaining.md)
