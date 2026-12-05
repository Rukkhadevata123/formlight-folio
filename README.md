# Formlight Folio

Formlight Folio 是一个用 C++23 编写的静态站点生成器，适合搭建个人博客、技术笔记和项目文档站。它以单个原生可执行文件发行，内置完整明暗主题、本地全文搜索、代码高亮、KaTeX 数学公式、Mermaid 图表与严格坏链检查，无需安装 Node.js、Python 或 .NET 运行时。

- 在线文档站：[https://yoimiyalove.top/formlight-folio/](https://yoimiyalove.top/formlight-folio/)
- 正式发行页：[GitHub Releases (v1.0.0)](https://github.com/Rukkhadevata123/formlight-folio/releases/tag/v1.0.0)

## 下载发行包（v1.0.0）

| 平台 | 发行包 | SHA-256 校验文件 | 运行依赖 |
| --- | --- | --- | --- |
| Windows x64 | [`formlight-folio-1.0.0-win-x64.zip`](https://github.com/Rukkhadevata123/formlight-folio/releases/download/v1.0.0/formlight-folio-1.0.0-win-x64.zip) | [`formlight-folio-1.0.0-win-x64.zip.sha256`](https://github.com/Rukkhadevata123/formlight-folio/releases/download/v1.0.0/formlight-folio-1.0.0-win-x64.zip.sha256) | Windows x64，C/C++ 运行库静态链接 |
| Linux x64 | [`formlight-folio-1.0.0-linux-x64.tar.gz`](https://github.com/Rukkhadevata123/formlight-folio/releases/download/v1.0.0/formlight-folio-1.0.0-linux-x64.tar.gz) | [`formlight-folio-1.0.0-linux-x64.tar.gz.sha256`](https://github.com/Rukkhadevata123/formlight-folio/releases/download/v1.0.0/formlight-folio-1.0.0-linux-x64.tar.gz.sha256) | glibc（已在 Ubuntu 24.04 验证，静态链接 `libstdc++` 与 `libgcc`） |

## 快速入门

下面从新建一个空工作目录开始，依次完成：**下载并校验发行包 → 解压 → 建站 → 启动开发预览 → 修改第一篇文章 → 严格构建生成 `public/`**。

解压后，压缩包会自动展开一层带版本号的根目录，可执行文件位于：

- Windows：`formlight-folio-1.0.0-win-x64\folio.exe`
- Linux：`formlight-folio-1.0.0-linux-x64/folio`

### Windows（PowerShell）

从准备存放站点的父目录开始。命令会创建工作目录、记录程序的绝对路径，并在进入 `my-site` 后启动开发预览。

```powershell
# 1. 创建工作目录并下载 v1.0.0 发行包与校验文件
mkdir folio-quickstart
Set-Location folio-quickstart

$ver = "1.0.0"
$base = "https://github.com/Rukkhadevata123/formlight-folio/releases/download/v$ver"
Invoke-WebRequest "$base/formlight-folio-$ver-win-x64.zip" -OutFile "formlight-folio-$ver-win-x64.zip"
Invoke-WebRequest "$base/formlight-folio-$ver-win-x64.zip.sha256" -OutFile "formlight-folio-$ver-win-x64.zip.sha256"

# 2. 校验 SHA-256 并解压（解压后可执行文件为 .\formlight-folio-1.0.0-win-x64\folio.exe）
$expected = (Get-Content "formlight-folio-$ver-win-x64.zip.sha256").Split()[0]
$actual = (Get-FileHash "formlight-folio-$ver-win-x64.zip" -Algorithm SHA256).Hash
if ($actual.ToLower() -ne $expected.ToLower()) { throw "SHA-256 校验失败" }

Expand-Archive "formlight-folio-$ver-win-x64.zip" -DestinationPath .
$folio = (Resolve-Path ".\formlight-folio-$ver-win-x64\folio.exe").Path
& $folio --version

# 3. 初始化新站点并进入站点目录
& $folio new my-site
Set-Location my-site

# 4. 启动本地开发预览（默认 http://127.0.0.1:8080/）
& $folio dev
```

打开浏览器访问 `http://127.0.0.1:8080/`，然后**另开一个终端（或编辑器）修改 `my-site\content\hello.md`** 并保存，页面会自动热刷新：

```powershell
# 在 my-site 目录中追加一行内容，观察浏览器自动刷新
Add-Content -Encoding utf8 content\hello.md "`n欢迎使用 Formlight Folio。"
```

确认效果后，回到运行 `dev` 的终端按 `Ctrl+C` 停止开发服务，在 **`my-site` 目录**执行严格构建生成正式站点到 `public/`：

```powershell
# 5. 正式构建（开启严格坏链检查）
& $folio build --strict-links

# 6. 可选：预览已生成的 public/ 目录
& $folio preview
```

### Linux（Bash）

从准备存放站点的父目录开始。命令会创建工作目录、记录程序的绝对路径，并在进入 `my-site` 后启动开发预览。

```bash
# 1. 创建工作目录并下载 v1.0.0 发行包与校验文件
mkdir -p folio-quickstart && cd folio-quickstart

VER=1.0.0
BASE="https://github.com/Rukkhadevata123/formlight-folio/releases/download/v${VER}"
curl --retry 3 -fsSLO "${BASE}/formlight-folio-${VER}-linux-x64.tar.gz"
curl --retry 3 -fsSLO "${BASE}/formlight-folio-${VER}-linux-x64.tar.gz.sha256"

# 2. 校验 SHA-256 并解压（解压后可执行文件为 ./formlight-folio-1.0.0-linux-x64/folio）
sha256sum --check "formlight-folio-${VER}-linux-x64.tar.gz.sha256" &&
  tar -xzf "formlight-folio-${VER}-linux-x64.tar.gz"
FOLIO="$PWD/formlight-folio-${VER}-linux-x64/folio"
"$FOLIO" --version

# 3. 初始化新站点并进入站点目录
"$FOLIO" new my-site
cd my-site

# 4. 启动本地开发预览（默认 http://127.0.0.1:8080/）
"$FOLIO" dev
```

打开浏览器访问 `http://127.0.0.1:8080/`，另开一个终端在 **`my-site` 目录**修改 `content/hello.md` 并保存，浏览器会自动刷新：

```bash
printf '\n欢迎使用 Formlight Folio。\n' >> content/hello.md
```

按 `Ctrl+C` 停止开发服务后，在 **`my-site` 目录**执行严格构建生成 `public/`：

```bash
# 5. 正式构建（开启严格坏链检查）
"$FOLIO" build --strict-links

# 6. 可选：预览已生成的 public/ 目录
"$FOLIO" preview
```

## 文档导航

完整的用户指南与维护说明由 Formlight Folio 自身构建（源码位于 [`docs/`](docs/)）：

- [快速入门与命令行参考](https://yoimiyalove.top/formlight-folio/getting-started.html)（本地：[`docs/content/getting-started.md`](docs/content/getting-started.md)）
- [写文章与配置主题](https://yoimiyalove.top/formlight-folio/guides/writing-and-config.html)（本地：[`docs/content/guides/writing-and-config.md`](docs/content/guides/writing-and-config.md)）
- [写富文本与坏链排错](https://yoimiyalove.top/formlight-folio/guides/rich-text-and-troubleshooting.html)（本地：[`docs/content/guides/rich-text-and-troubleshooting.md`](docs/content/guides/rich-text-and-troubleshooting.md)）
- [构建、预览与部署](https://yoimiyalove.top/formlight-folio/guides/build-and-deploy.html)（本地：[`docs/content/guides/build-and-deploy.md`](docs/content/guides/build-and-deploy.md)）
- [给贡献者的维护说明](https://yoimiyalove.top/formlight-folio/contributing/maintaining.html)（本地：[`docs/content/contributing/maintaining.md`](docs/content/contributing/maintaining.md)）

## 许可证

本项目采用 [MIT License](LICENSE)。随仓内置的第三方库与主题前端资源许可证清单见 [`third_party/README.md`](third_party/README.md)，发行包内的 `licenses/` 目录包含全部对应许可文本。
