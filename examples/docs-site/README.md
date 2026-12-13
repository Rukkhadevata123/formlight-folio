# 用 Folio 构建文档站示例

在仓库根目录准备一个独立站点。下面的命令使用本地构建的 Folio 和 Python 3.9 以上版本。Python 仅负责从仓库收集文档源码，准备好的站点可以直接交给 `folio`。

**Windows PowerShell**

```powershell
$site = 'artifacts/docs-preview'
$folio = './build/release-win/folio.exe'
python -B examples/docs-site/prepare.py $site
& $folio build --site $site --strict-links
& $folio preview --site $site --port 8212
```

**Linux Bash**

```bash
site=artifacts/docs-preview
folio=./build/release-linux/folio
python3 -B examples/docs-site/prepare.py "$site"
"$folio" build --site "$site" --strict-links
"$folio" preview --site "$site" --port 8212
```

打开 <http://127.0.0.1:8212/formlight-folio/>。用 Ctrl+C 停止预览。要边改边看，可以运行 `folio dev --site artifacts/docs-preview`，编辑刚准备好的站点副本。再次运行准备脚本时请换一个尚不存在的输出目录，放在 `docs/` 和 `examples/` 之外。

## 站点由哪些文件组成

| 输入 | 用途 |
| --- | --- |
| [folio.toml](folio.toml) 和 [theme.toml](theme.toml) | 指定子路径、选择灯塔样式包，配置品牌、页头导航、快速入门按钮、项目卡和阅读页快捷链接 |
| [灯塔样式包](../themes/beacon/README.md) | 使用内置文档布局，提供海岸插图与样式。包内只含配置、静态资源、说明和许可证 |
| [现有文档](../../docs/content/) 和 [站点资源](../../docs/static/) | 复用四篇用户指南、贡献指南、圆形 F 图标与正文配图，另用[本站说明](about.md)介绍示例 |
| [主题参考](../reference/README.md) | 将配置指南和生成的字段表放进 `content/guides/`，作为可搜索的普通页。示例 TOML 与 JSON Schema 放进 `static/guides/`，供读者直接下载 |

若要在域名根目录查看效果，构建和预览两条命令都加上 `--url https://example.org/`，然后打开 <http://127.0.0.1:8212/>。
