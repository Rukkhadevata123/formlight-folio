# 灯塔 · Beacon

![白天有帆船和远岛，夜间灯光掠过海面](static/images/coast.svg)

灯塔用于 [Formlight Folio 官方文档站](../../README.md)。本站使用 2.1.1 的内置 `docs` 布局和 `outlined` 描边。首页的「快速入门」带你创建第一个站点。下载卡放在双列指南旁，提供安装校验和样式包预览入口。窄屏上插画移到横幅文字下方，下载卡排在指南之后。

## 配置与资源

- [站点配置](../../folio.toml)选择 `name = "beacon"`。[组装脚本](../../prepare.py)把此目录复制到临时站点的 `themes/beacon/`，发布资源位于 `assets/themes/beacon/`。
- [包内配置](theme.toml)设置布局、最大宽度和样式表。`profile_position = "sidebar"` 给海岸插画留出整行宽度。按钮和下载卡的链接由[站点主题配置](../../theme.toml)提供。
- 首页指南按阅读顺序编号。横向滚动[字段速查表](../../../examples/reference/theme_reference.generated.md)时，第一列的字段名保持可见。
- [样式表](static/styles/beacon.css)用相对路径引用海岸插画。仅在 `hero.background.mode = "none"` 时显示插画。样式与插画采用 [MIT 许可](LICENSE)。

需要给自己的站点选择起点时，可以[对照青岚和索引](../../../examples/styles/README.md#选择样式包)。
