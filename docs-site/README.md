# 构建官方文档站

[官方文档站](https://yoimiyalove.top/formlight-folio/)使用 Formlight Folio 2.0.0 和灯塔样式包。要在本地预览，请下载[发行包](https://github.com/Rukkhadevata123/formlight-folio/releases/latest)，把 `folio` 所在目录加入 PATH，或在命令中写出本地程序的路径。在仓库根目录运行以下命令。Python 3.9 或更高版本负责收集文档源码，准备好的站点可直接交给 `folio`。

**Windows PowerShell**

```powershell
$site = 'artifacts/docs-preview'

folio --version
python -B docs-site/prepare.py $site
folio build --site $site --strict-links
folio preview --site $site --port 8212
```

**Linux Bash**

```bash
site=artifacts/docs-preview
folio --version
python3 -B docs-site/prepare.py "$site"
folio build --site "$site" --strict-links
folio preview --site "$site" --port 8212
```

打开 <http://127.0.0.1:8212/formlight-folio/>。用 Ctrl+C 停止预览。要边改边看，可以运行 `folio dev --site artifacts/docs-preview`，编辑刚准备好的站点副本。再次运行准备脚本时请换一个尚不存在的输出目录，放在 `docs/`、`docs-site/` 和 `examples/` 之外。

## 站点由哪些文件组成

| 输入 | 用途 |
| --- | --- |
| [folio.toml](folio.toml) 和 [theme.toml](theme.toml) | 指定子路径、选择灯塔样式包，配置品牌、页头导航、快速入门按钮、项目卡和阅读页快捷链接 |
| [灯塔样式包](themes/beacon/README.md) | 使用内置文档布局，提供海岸插图与样式。包内只含配置、静态资源、说明和许可证 |
| [现有文档](../docs/content/) 和 [站点资源](../docs/static/) | 复用四篇用户指南、贡献指南、圆形 F 图标与正文配图，另用[本站说明](about.md)介绍构建方式 |
| [主题参考](../examples/reference/README.md) | 将配置指南和生成的字段表放进 `content/guides/`，作为可搜索的普通页。示例 TOML 与 JSON Schema 放进 `static/guides/`，供读者直接下载 |
| [样式指南](../examples/styles/README.md)、[变量参考](../src/theme/default/styles/README.md)、[青岚](../examples/themes/mist/README.md)和[索引](../examples/themes/index/README.md) | 收录各目录的 README。样式指南与两个包的说明共用两张 2.1.0 首页预览，原图放在 `static/guides/` |
| [主题配置编译器](../tools/theme_schema_compiler/README.md)和本文 | 供维护者查询如何生成主题字段、构建本站 |

[部署工作流](../.github/workflows/docs.yml)和本地预览共用 [prepare.py](prepare.py)。添加参考页时，在脚本的 `PAGES` 中登记源文件、目标文件名和标题，并更新工作流触发路径。`FILES` 只列出要随站点发布的下载文件和配图。

若要在域名根目录查看效果，构建和预览两条命令都加上 `--url https://example.org/`，然后打开 <http://127.0.0.1:8212/>。
