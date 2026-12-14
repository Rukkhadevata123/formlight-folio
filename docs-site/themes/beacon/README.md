# 灯塔 · Beacon

![白天有帆船和远岛，夜间灯光掠过海面](static/images/coast.svg)

灯塔用于 [Formlight Folio 官方文档站](../../README.md)。本站使用 2.0.0 的内置 `docs` 布局，首页显示快速入门按钮、双列指南和下载卡。切换明暗模式，海岸插画随之切换。窄屏上插画移到横幅文字下方。

## 配置与资源

- [站点配置](../../folio.toml)选择 `name = "beacon"`。[组装脚本](../../prepare.py)把此目录复制到临时站点的 `themes/beacon/`，发布资源位于 `assets/themes/beacon/`。
- [包内配置](theme.toml)设置布局、最大宽度和样式表。按钮和项目卡的链接由[站点主题配置](../../theme.toml)提供。
- [样式表](static/styles/beacon.css)用相对路径引用海岸插画。仅在 `hero.background.mode = "none"` 时显示插画。样式与插画采用 [MIT 许可](LICENSE)。

需要给自己的站点选择起点时，可以[对照青岚和索引](../../../examples/styles/README.md#选择样式包)。
