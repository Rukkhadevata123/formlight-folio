+++
title = "快速入门与命令行参考"
description = "下载 Formlight Folio 原生发行包，完成建站、热重载开发预览和严格构建。"
date = 2026-12-05
category = ["入门"]
tags = ["安装", "快速入门", "CLI"]
star = true
+++

# 快速入门与命令行参考

Formlight Folio 是一个使用现代 C++23 与构建期模板编译实现的原生静态站点生成器，适合个人博客、技术笔记和项目文档站。默认主题（明暗配色、本地全文搜索、代码高亮、KaTeX 数学公式、Mermaid 图表与字体）全部内置在单个可执行文件中，运行时不需要安装 Node.js、Python 或 .NET。

## 下载与校验发行包

可以从[最新稳定版](https://github.com/Rukkhadevata123/formlight-folio/releases/latest)手动下载归档和同名的 `.sha256` 文件，也可以直接执行下方对应平台的命令。表中的 `<版本>` 对应发行标签去掉开头的 `v`。

| 平台 | 归档文件 | 解压后的可执行文件路径 |
| --- | --- | --- |
| Windows x64 | `formlight-folio-<版本>-win-x64.zip` | `formlight-folio-<版本>-win-x64\folio.exe` |
| Linux x64 | `formlight-folio-<版本>-linux-x64.tar.gz` | `formlight-folio-<版本>-linux-x64/folio` |

- **Windows x64**：静态链接 C/C++ 运行库，无需额外安装 Visual C++ Redistributable。
- **Linux x64**：静态链接 `libstdc++` 与 `libgcc`，在干净的 Ubuntu 24.04 环境中可直接运行。
- 压缩包内除 `folio` 可执行文件外，还包含 `LICENSE` 与 `licenses/` 第三方许可证目录。

## 从空目录运行最短路径

### Windows（PowerShell）

在准备存放站点的父目录打开终端。下列命令会创建工作目录并进入新站点。

```powershell
# 1. 创建工作目录并下载发行包与校验文件
mkdir folio-quickstart
Set-Location folio-quickstart

$repo = "Rukkhadevata123/formlight-folio"
$tag = (Invoke-RestMethod "https://api.github.com/repos/$repo/releases/latest").tag_name
$ver = $tag.Substring(1)
$base = "https://github.com/$repo/releases/download/$tag"
Invoke-WebRequest "$base/formlight-folio-$ver-win-x64.zip" -OutFile "formlight-folio-$ver-win-x64.zip"
Invoke-WebRequest "$base/formlight-folio-$ver-win-x64.zip.sha256" -OutFile "formlight-folio-$ver-win-x64.zip.sha256"

# 2. 校验 SHA-256 并解压
$expected = (Get-Content "formlight-folio-$ver-win-x64.zip.sha256").Split()[0]
$actual = (Get-FileHash "formlight-folio-$ver-win-x64.zip" -Algorithm SHA256).Hash
if ($actual.ToLower() -ne $expected.ToLower()) { throw "SHA-256 校验失败" }

Expand-Archive "formlight-folio-$ver-win-x64.zip" -DestinationPath .
$folio = (Resolve-Path ".\formlight-folio-$ver-win-x64\folio.exe").Path
& $folio --version

# 3. 建站并进入站点目录
& $folio new my-site
Set-Location my-site

# 4. 启动本地开发预览（默认 http://127.0.0.1:8080/）
& $folio dev
```

浏览器打开 `http://127.0.0.1:8080/` 后，在另一个终端（同样位于 `my-site` 目录）修改第一篇文章 `content/hello.md` 并保存，页面会自动热刷新：

```powershell
Add-Content -Encoding utf8 content\hello.md "`n欢迎使用 Formlight Folio。"
```

按 `Ctrl+C` 停止 `dev` 服务后，仍在 `my-site` 目录执行严格构建并预览正式产物：

```powershell
# 5. 生成正式站点到 public/
& $folio build --strict-links

# 6. 预览 public/ 目录
& $folio preview
```

### Linux（Bash）

在准备存放站点的父目录打开终端。下列命令会创建工作目录并进入新站点。

```bash
# 1. 创建工作目录并下载发行包与校验文件
mkdir -p folio-quickstart && cd folio-quickstart

REPO="https://github.com/Rukkhadevata123/formlight-folio"
LATEST=$(curl --retry 3 -fsSL -o /dev/null -w '%{url_effective}' "$REPO/releases/latest")
TAG=${LATEST##*/}
VER=${TAG#v}
BASE="$REPO/releases/download/$TAG"
curl --retry 3 -fsSLO "${BASE}/formlight-folio-${VER}-linux-x64.tar.gz"
curl --retry 3 -fsSLO "${BASE}/formlight-folio-${VER}-linux-x64.tar.gz.sha256"

# 2. 校验 SHA-256 并解压
sha256sum --check "formlight-folio-${VER}-linux-x64.tar.gz.sha256" &&
  tar -xzf "formlight-folio-${VER}-linux-x64.tar.gz"
FOLIO="$PWD/formlight-folio-${VER}-linux-x64/folio"
"$FOLIO" --version

# 3. 建站并进入站点目录
"$FOLIO" new my-site
cd my-site

# 4. 启动本地开发预览（默认 http://127.0.0.1:8080/）
"$FOLIO" dev
```

另开终端进入 `my-site` 目录修改 `content/hello.md` 观察热刷新：

```bash
printf '\n欢迎使用 Formlight Folio。\n' >> content/hello.md
```

停止 `dev` 后在 `my-site` 目录正式构建并预览：

```bash
"$FOLIO" build --strict-links
"$FOLIO" preview
```

::: tip 初始站点包含什么
`folio new <directory>` 要求目标目录不存在或为空，成功后会创建：

- `folio.toml`：基础站点配置（标题、语言、分页大小）
- `theme.toml` 保存可选的主题设置。保留初始注释就会使用内置主题
- `.gitignore`：忽略 `/public/`、`/.public.folio-manifest.json*` 和 `/.folio/`
- `content/hello.md`：示例文章
- `static/`：空静态资源目录
:::

## 试改一次外观

保持 `folio dev` 运行，在站点的 `static/` 下新建 `custom.css`，把卡片圆角调小。

```css
:root {
    --shape-lg: 6px;
}
```

保存后观察首页文章卡片。移除这条规则再保存，就会恢复默认圆角。要更换站名、加上横幅或作者资料，参见[写文章与配置主题](guides/writing-and-config.md)。

想给整个站点换布局，可以在 `theme.toml` 中加入以下配置。保存后回到首页，点击「快速入门」就能打开新站自带的第一篇文章。

```toml
[layout]
preset = "docs"

[hero]
button = { text = "快速入门", link = "hello.md" }

[feed]
title = "使用指南"
```

[主题配置指南](https://github.com/Rukkhadevata123/formlight-folio/tree/main/examples/reference)提供字段速查表、示例文件和离线编辑器提示。

## 命令行参考

运行 `folio --help` 可查看全部子命令和选项：

| 命令 | 说明 |
| --- | --- |
| `folio new <directory>` | 在新建或空目录中初始化站点骨架 |
| `folio build [--site DIR] [--url URL] [--strict-links]` | 正式构建并发布到 `DIR/public/`（默认为当前目录） |
| `folio preview [--site DIR] [--directory DIR] [--port PORT] [--url URL]` | 在 `127.0.0.1` 提供已有静态目录（默认为站点下的 `public/`） |
| `folio dev [--site DIR] [--port PORT]` | 包含草稿构建到 `.folio/dev/`，监听变更并自动刷新浏览器 |
| `folio --help` / `folio -h` | 显示帮助信息 |
| `folio --version` | 显示当前可执行文件的版本 |

退出码约定：`0` 表示成功，`2` 表示命令或参数错误，`1` 表示配置错误、坏链严格模式失败或 I/O 异常。

## 下一步阅读

- 了解目录组织、`folio.toml`、`theme.toml` 和文章头字段：阅读 [写文章与配置主题](guides/writing-and-config.md)
- 查看表格、代码高亮、Mermaid、KaTeX、容器、脚注与坏链排错示例：阅读 [写富文本与排错](guides/rich-text-and-troubleshooting.md)
- 了解 `dev` / `build` / `preview` 差异与 GitHub Pages 部署：阅读 [构建、预览与部署](guides/build-and-deploy.md)
- 源码构建与发版流程：阅读 [给贡献者的维护说明](contributing/maintaining.md)
