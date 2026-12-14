+++
title = "给贡献者的维护说明"
description = "面向源码贡献者与维护者，介绍 C++23 模块架构、双平台工具链与 CMake 预设、CTest、内置依赖、模板编译器、CPack 打包与 Publish Release 发版流程。"
date = 2026-12-01
category = ["开发与维护"]
tags = ["C++23", "CMake", "维护", "发版"]
+++

# 给贡献者的维护说明

如果你只需要使用 Formlight Folio 建站，直接下载发行包即可，见 [快速入门](../getting-started.md)。本页只面向从源码编译、修改核心逻辑、运行测试或发布新版本的贡献者。

## C++23 模块与工程分层

核心代码使用 **C++23 命名模块** 和 **`import std;`**。`.cppm` 声明模块接口，较长的实现放在同模块的 `.cpp` 文件中。需要第三方头文件时，在 `module;` 开始的全局模块片段中引入。

核心源码按职责划分为 10 个静态库与 1 个 CLI 可执行目标。下图省略静态库名的 `formlight_` 前缀，箭头从依赖库指向使用方。两个编译器只在构建时运行。

```mermaid
flowchart TB
    HTML["html"]
    IO["file_io"]
    TEXT["source_text"]
    INPUTS["inputs"]
    MD["markdown"]
    CONFIG["config"]
    DATA["palettes + theme_options"]
    THEME["theme"]
    SITE["site"]
    CLI["folio"]

    HTML --> THEME
    HTML --> MD
    IO --> CONFIG
    IO --> MD
    IO --> SITE
    IO --> CLI
    TEXT --> DATA
    TEXT --> INPUTS
    DATA --> THEME
    DATA --> CONFIG
    INPUTS --> CONFIG
    INPUTS --> MD
    THEME --> SITE
    MD --> SITE
    CONFIG --> SITE
    SITE --> CLI
```

| 构建目标 | 职责 |
| --- | --- |
| `formlight_html` | 用 `HtmlWriter` 和 `HtmlFragment` 输出 HTML |
| `formlight_file_io` | 读取文件字节，在 UTF-8 和系统路径之间转换。调用方负责文件类型检查和报错 |
| `formlight_source_text` | 处理文本和源位置 |
| `formlight_inputs` | 读取 Frontmatter，提供 URL 和 TOML 基础操作 |
| `formlight_markdown` | 调用 MD4C，处理标题、路由和坏链诊断 |
| `formlight_config` | 从 `src/site/config/` 读取站点配置，其中 `theme/` 负责主题配置、配色和字体 |
| `formlight_palettes` | 提供内置配色和 CSS 输出 |
| `formlight_theme_options` | 提供生成的主题选项类型和 CSS 输出函数 |
| `formlight_theme` | 编译内置模板，嵌入样式与脚本 |
| `formlight_site` | 组装页面，生成索引、RSS 和 Sitemap，执行事务发布 |
| `folio` | 提供 `new`、`build`、`preview` 和 `dev` 命令 |

`src/site/pages/` 组装页面模型，`src/site/assets/` 处理文件指纹和搜索索引，`src/site/publication/` 负责事务发布。修改主题读取器时，Markdown 与链接测试可以复用已有的构建结果。

## 工具链与 CMake 预设

工程要求 **CMake ≥ 4.5** 与 **Ninja**。`CMakePresets.json` 定义平台预设，`.github/workflows/ci.yml` 集中指定 CI 使用的 Python、CMake、Ninja 和 LLVM 版本。Linux 安装对应主版本的 Clang，Windows 使用指定补丁版本的 MSI。更新 Windows LLVM 时同步核对 `.github/scripts/setup-llvm-windows.ps1` 中的 SHA-256。

| 预设名 | 平台 | 编译器与运行时 | 说明 |
| --- | --- | --- | --- |
| `release-win` | Windows x64 | `clang-cl.exe`（CI 使用 LLVM 23.1.7 含 `clang-scan-deps`）+ Visual Studio C++ 工具集 | 开启 `CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded` 静态链接 CRT |
| `release-linux` | Linux x64 | `clang-23` / `clang++-23`、`clang-scan-deps-23`（CI 运行在 `ubuntu-26.04`） | 静态链接 `libstdc++` 与 `libgcc` |

### 复用 CI 的构建入口

安装上表对应的工具链、CMake、Ninja 与 Python 3.9+ 后，可从仓库根目录用 PowerShell 7.3+ 运行完整回归。脚本按平台选择预设，Windows 上会自动加载 Visual Studio x64 开发环境。运行本地脚本不会安装工具、打包或发布。

```powershell
pwsh -NoProfile -File .github/scripts/build.ps1
```

用 `-Python` 指定解释器路径，`-Parallel` 调整并行数（默认 4），`-Version` 指定本次 CMake 配置使用的版本。脚本要求找到 Python 并运行 HTTP 测试。日常迭代可用下方原生命令，配合 `--target` 和 `ctest -R` 缩小验证范围。

### Windows 本地构建与测试

需在已加载 VS x64 开发环境且 `clang-cl.exe`、`clang-scan-deps.exe`、`cmake`、`ninja` 在 `PATH` 中的 PowerShell 终端运行：

```powershell
cmake --preset release-win -DBUILD_TESTING=ON
cmake --build --preset release-win --parallel 4
ctest --preset release-win --parallel 4 --output-on-failure
```

### Linux 本地构建与测试

Linux 预设使用 Clang 23。请准备相同版本的 `clang-tools-23`，以及提供 `libstdc++.modules.json` 和标准库模块源码的 libstdc++ 开发包。可以用 `clang++-23 -print-file-name=libstdc++.modules.json` 核对文件位置。切换编译器时请使用新的构建目录。

```bash
cmake --preset release-linux -DBUILD_TESTING=ON
cmake --build --preset release-linux --parallel 4
ctest --preset release-linux --parallel 4 --output-on-failure
```

配置时可传入 `"-DFOLIO_VERSION=<版本>"`，将占位符替换为实际版本，PowerShell 中保留双引号。CLI 和 CPack 共用此值；默认值见仓库根目录的 `CMakeLists.txt`。

## 测试体系（CTest）

`tests/` 下的测试通过 `ctest --preset <preset> --output-on-failure` 统一执行。只改主题时，可以先构建 `theme_tests`，再按 `theme` 标签运行对应测试。Linux 下把预设名换成 `release-linux`。

```powershell
cmake --build --preset release-win --target theme_tests --parallel 4
ctest --preset release-win -L '^theme$' --parallel 4 --output-on-failure --no-tests=error
```

单独调试一个用例时可以继续用 `--target theme_layout_test` 和 `ctest --preset release-win -R '^theme_layout$'`。执行全量回归前请先构建全部目标。

- **主题测试**覆盖 `tests/theme_schema_compiler/` 的 Schema 校验和代码生成、`tests/site/theme/` 的配置读取与建站表现，以及 `tests/theme/` 的模板快照和样式合并。
- **模板编译器测试（`tests/template_compiler/`）**：验证错误模板字段通过 `#line` 精准报错在原始 `.html.tmpl` 行号、验证 `@raw` 与控制指令禁止出现在 HTML 属性/脚本文本上下文。
- **Markdown 与链接测试（`tests/markdown/`、`tests/links/`）**：验证标题、TOC、阅读时间、表格、任务列表、公式、提示容器、脚注、锚点提取与 4 类坏链诊断。
- **站点与事务发布测试**在 `tests/site/` 下验证站点配置、Frontmatter、搜索索引和 RSS/Sitemap。`pages/` 覆盖首页分页、文章与归档，`publication/` 覆盖清单校验、失败回滚与崩溃重启恢复。
- **CLI 与热重载测试（`tests/cli/`）**：CMake 脚本验证 `new` 和 `build`，Python 3.9+ 脚本验证 `preview`、`dev` 与 SSE 热重载。完整回归需提供 Python，可在 configure 命令中加入 `-DCMAKE_REQUIRE_FIND_PACKAGE_Python3=ON`。
- **原生发行包验收（`tests/package/`，由 CI 在 CTest 成功且打包完成后另行执行）**：
  - Windows：`tests/package/windows.py` 校验 `.sha256`、用 `llvm-readobj` 确认零动态 CRT 依赖并跑通 CLI 套件；
  - Linux：`tests/package/ubuntu.sh` 在干净的 `ubuntu:24.04` 无网容器里校验 `.sha256`、用 `ldd` 确认不依赖 `libstdc++`/`libgcc_s` 并实测 `preview` 与 `dev` 热重载。

## 内置第三方依赖

项目不依赖外部 C++ 包管理器，全部第三方源码固定版本与 SHA-256 随仓库存放在 `third_party/`（清单与补丁说明见仓库 `third_party/README.md`）：

| 依赖 | 固定版本 | 用途与本地改动 |
| --- | --- | --- |
| MD4C | v0.6.0 | Markdown 解析与 HTML 渲染；含本地小补丁暴露链接/图片偏移、标题首行偏移、`md_html_with_callbacks` 钩子、数学/容器/脚注扩展 |
| toml++ | v3.5.1 | `folio.toml`、`theme.toml` 与 `+++` Frontmatter 解析 |
| nlohmann/json | v3.12.0 | 生成编辑器 JSON Schema、搜索索引和读写发布清单 |
| hash-library | 固定源码快照 | SHA-256（资源指纹与标签页路径），已做 `memcpy` 对齐适配 |
| cpp-httplib | v0.69.0 | `preview` 与 `dev` 的本地 HTTP/SSE 服务器（未修改上游源码） |

内置主题前端资产（`highlight.js`、`mermaid.tiny.js`、KaTeX 及 WOFF2/WOFF/TTF 字体）存放在 `src/theme/default/scripts/vendor/`，其许可证随发行包一并安装到 `licenses/`。

## 两个构建期编译器和内置资源

- **主题配置编译器** `tools/theme_schema_compiler/` 读取 `src/theme/default/schema.toml`，生成选项类型、站点配置读取器、CSS 输出函数及内置样式默认值。选项类型和 CSS 输出函数编入 `formlight_theme_options`，配置读取器编入 `formlight_config`，默认值随主样式内嵌。站点作者修改 `theme.toml` 后重新建站即可。
- **配色表** `src/theme/palettes.cpp` 维护内置配色的顺序、显示名、颜色和色块。构建时生成内置配色样式，建站时根据同一份表和用户配置生成菜单与首屏可恢复的 ID。运行 `theme_palettes`、`theme_stylesheets` 和 `render_post` 可检查配置、样式与渲染结果。
- **模板编译器** `tools/template_compiler/` 把 `src/theme/default/templates/` 下的 `.html.tmpl` 转译成 `*.generated.cpp`，直接编入 `formlight_theme`。`#line` 将字段错误映射回原模板。普通插值默认转义 HTML。`cmake/GenerateTemplate.cmake` 用 `copy_if_different` 保留内容未变的生成文件。
- **主题资产内嵌（`cmake/EmbedThemeAssets.cmake`）**：在构建期把 `src/theme/default/styles/`、`scripts/` 和 `vendor/` 资源计算指纹并打包为 `theme_assets.generated.cpp`，静态编入 `folio` 可执行文件。

### 修改内置模板

`shared/` 放置外层布局、顶栏和搜索，`home/` 放置首页布局和组件，`article/` 放置文章、侧栏和目录，`browse/` 放置归档、标签页及复用的文章卡片。模板的文件名决定生成文件名和局部模板的 `@include` 名称，在各目录间保持唯一。

在 `src/theme/CMakeLists.txt` 中用 `add_theme_partial(home/home_hero HomePage)` 这样的声明登记局部模板。移动模板时保留文件名，更新登记路径，运行 `render_post` 和对应页面测试。模板编译器的负向用例单独使用 `tests/template_compiler/fixtures/` 下的输入。

### 修改内置主题字段

先改 `src/theme/default/schema.toml`。构建 `theme_schema_sources` 时，编译器先验证类型、默认值、命名冲突和 CSS 映射，再把结果写到 `build/<预设>/src/theme_schema/`。CMake 跟踪编译器和输入文件，用 `copy_if_different` 更新内容改变的文件。只改字段说明时，生成的 C++ 与 CSS 保持原样。

`theme_reference.generated.md`、`theme_example.generated.toml` 和 `theme.schema.json` 的仓库副本放在 `examples/reference/`。实际改动字段后，执行下列命令并审阅差异。

```powershell
cmake --build --preset release-win --target sync_theme_reference
git diff -- examples/reference
cmake --build --preset release-win --target folio theme_tests --parallel 4
ctest --preset release-win -R '^(theme_schema|theme_schema_cli|theme_reference|cli_theme_reference|cli_new)$'
```

`theme_reference` 核对三份文件的字节。`cli_theme_reference` 用真实程序严格构建示例。表数组、按钮和资源等手写字段要同步维护 `tools/theme_schema_compiler/reference.cpp`。编辑器允许局部覆盖，建站时再检查合并结果与资源。完整的 CI 在两个平台运行全部 CTest，随后各自打包、验包。

等宽字体优先使用本机 GoogleSansCode，发行包只随 KaTeX 提供数学字体及许可。新增内嵌脚本或字体时，核对来源、许可证和 `cmake/Packaging.cmake` 中的安装项。样式包随源码示例分发，各自在包目录保留许可。两个构建工具、指南和示例都不进入原生包。

## CPack 原生打包

`cmake/Packaging.cmake` 定义了 `folio` 可执行文件、`LICENSE` 和全部 `licenses/*` 的安装规则与 CPack 配置：

```bash
cpack --config build/release-linux/CPackConfig.cmake -B dist
```

```powershell
cpack --config build/release-win/CPackConfig.cmake -B dist
```

- Windows 生成 `formlight-folio-<version>-win-x64.zip` 及 `.sha256`；
- Linux 生成 `formlight-folio-<version>-linux-x64.tar.gz` 及 `.sha256`。

## 日常 CI 与文档站

GitHub Actions 的 Linux 作业统一使用 `ubuntu-26.04`。发行包还会在隔离的 `ubuntu:24.04` 容器中验证兼容性。日常推送和拉取请求中，仅修改根目录 README、文档内容或文档构建流程时会跳过原生 CI。`examples/` 是测试输入，仍会触发双平台构建。同一拉取请求的新一轮 CI 会取消上一轮仍在执行的 CI。手动运行和发布调用始终执行完整验证。

文档站由 [Deploy Docs](https://github.com/Rukkhadevata123/formlight-folio/blob/main/.github/workflows/docs.yml) 单独部署。`.github/scripts/build-docs.sh` 下载指定版本的公开发行包，核验 SHA-256 和程序版本，再运行 `docs-site/prepare.py` 组装站点。脚本从 `docs/` 读取正文和资源，从 `docs-site/` 读取站点配置和灯塔样式包，从 `examples/` 读取主题参考、青岚与索引的说明和预览图，还会收录 `src/theme/default/styles/README.md` 和 `tools/theme_schema_compiler/README.md`。参考页参与搜索，首页和订阅保留五篇指南。

在 Linux 仓库根目录运行下列命令，可以复验子路径部署、首页入口、灯塔资源、两套样式包预览和配置文件下载。

```bash
FOLIO_VERSION=2.0.0 SITE_URL=https://example.org/blog/ bash .github/scripts/build-docs.sh
```

## 通过 GitHub Actions 发布新版本（`Publish Release`）

在 GitHub Actions 中手动触发 `.github/workflows/release.yml`，发布作业直接使用本次 CI 验证过的归档和校验文件。

1. 将目标提交合并并推送到目标分支（通常是 `main`）。
2. 打开仓库的 **Actions → Publish Release → Run workflow**。
3. 选择目标分支，在 **`version`** 输入框填写**不带 `v` 前缀**的版本号（格式为 `主版本.次版本.修订号`，预发行可追加 `-rc.1`），点击运行。
4. 工作流会自动完成以下步骤：
   - 调用 `.github/workflows/ci.yml`，在 `windows-2025`（`release-win`）与 `ubuntu-26.04`（`release-linux`）上注入 `-DFOLIO_VERSION=<version>` 完整构建并跑全部 CTest；
   - 两端各自运行 CPack 生成归档与 `.sha256`，分别通过 `tests/package/windows.py` 与 `ubuntu:24.04` 容器验收；
   - 汇总 4 个制品文件，在发布作业中用 `sha256sum --check` 二次复核，校验 tag `v<version>` 未指向其他提交，然后自动调用 `gh release create` 创建 GitHub Release 并生成发布说明（含 `-` 后缀的版本自动标记 `--prerelease --latest=false`）。
