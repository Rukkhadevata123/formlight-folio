# 灯塔 · Beacon

![白天有帆船和远岛，夜间灯光掠过海面](static/images/coast.svg)

灯塔是适用于 Formlight Folio 2.0.0 的本地文档样式包。它使用内置的 `docs` 布局，保留卡片、目录和窄屏导航。海岸插图随页面的明暗模式切换，小屏幕上移到文字下方。

把整个目录复制到站点的 `themes/beacon/`，然后在站点根目录的 `folio.toml` 中选择它。

```toml
[theme]
name = "beacon"
```

运行 `folio dev` 即可预览。横幅默认使用站点标题和简介。若需要自定义按钮，可在 `theme.toml` 中写入下面的配置。示例使用新建站点自带的 `content/hello.md`，请按实际文章路径调整。

```toml
[hero]
title = "项目手册"
button = { text = "快速入门", link = "hello.md" }

[feed]
title = "使用指南"
```

站点写入的字段会覆盖[包内配置](theme.toml)。例如在 `[layout]` 下写 `article_list = "list"` 可换成单列。灯塔只在 `hero.background.mode` 为 `"none"` 时显示，改用自选背景图时会让出横幅。样式表通过相对路径引用 SVG，请保留 `static/` 的目录结构。

[文档站示例](../../docs-site/README.md)展示了站点自己的圆形图标、导航和下载卡片。包内没有脚本和外部字体，样式与插画采用 [MIT 许可](LICENSE)。
