+++
title = "构建、预览与部署"
description = "理解 folio dev、folio build 与 folio preview 的职责差异，并掌握自定义域名和 GitHub Pages 子路径部署方法。"
date = 2026-12-02
category = ["使用指南"]
tags = ["构建", "预览", "部署", "GitHub Pages"]
star = true
+++

# 构建、预览与部署

Formlight Folio 把写作预览、正式构建和成品检查拆成三个边界清晰的命令：`dev`、`build` 和 `preview`。

## 三个命令的行为对比

| 维度 | `folio dev` | `folio build` | `folio preview` |
| --- | --- | --- | --- |
| 默认输出 / 服务目录 | `.folio/dev/`（与 `public/` 隔离） | `public/` | 读取已存在的 `public/`（可用 `--directory` 指定） |
| 草稿（`draft = true`） | **包含**，并显示草稿徽章 | **排除** | 取决于该目录构建时的内容 |
| RSS / sitemap | 开发目录中省略 | 配置 `site.url` 或 `--url` 后生成 | 提供目录中已有文件 |
| canonical / Open Graph | 配置了站点 URL 时，已发布文章保留正式地址，草稿省略 | 有站点 URL 的可索引页面生成 | 提供构建时的页面元数据 |
| 文件监听与热重载 | 监听变更、约 200 ms 轮询、SSE 热刷新 | 单次构建后退出 | 仅静态文件服务，不重新构建 |
| 坏链行为 | 打印诊断，重建失败时保留上次正常页面 | 默认警告；开启 `--strict-links` 或 `build.strict_links = true` 时在发布前中止 | 不执行构建检查 |

## 开发模式：`folio dev`

```bash
folio dev [--site DIR] [--port PORT]
```

- **隔离产物**：开发预览写入 `.folio/dev/` 与 `.folio/.dev.folio-manifest.json`，不会覆盖或弄脏正式发布的 `public/`。
- **文件监听与去抖动**：后台每 200ms 检查 `folio.toml`、`theme.toml`、`content/` 和 `static/` 的变更；检测到变化后，下一次扫描结果稳定时再执行串行重建，避免编辑器多次写盘引发抖动。
- **实时热刷新**：`dev` 将生成的 HTML 写入开发目录，在 HTTP 响应中向 `</body>` 前注入热重载脚本，并通过 `GET /__folio/events`（SSE）推送构建版本号。只有重建与发布全部成功后才会推进版本号，构建失败时浏览器继续停留在当前页面。多标签页预览时利用浏览器 Web Locks 与 BroadcastChannel 共享单条 SSE 连接，不会占满 HTTP/1.1 连接池。

## 正式构建：`folio build`

```bash
folio build [--site DIR] [--url URL] [--strict-links]
```

- **事务型安全发布**：发布 `public/` 时先获取清单锁，将新文件写入同目录的临时暂存目录 `.folio-build-*`，完成校验与安装后再原子更新 `.public.folio-manifest.json`。只会清理旧清单记录的过期文件，不会误删清单外的用户文件，且支持失败回滚与中断重启恢复。
- **`--url URL`**：仅在本次构建覆盖 `folio.toml` 中的 `[site].url`（自动规范化末尾 `/`），非常适合在 CI 里动态传入部署地址而不改动仓库中的配置文件。
- **`--strict-links`**：将所有站内坏链、缺失锚点、路径大小写差异、越出部署子路径及非法本地 URL 升级为错误；只要存在任意一条问题，就会在改动 `public/` 之前中止并返回退出码 `1`。

## 预览已生成的产物：`folio preview`

```bash
folio preview [--site DIR] [--directory DIR] [--port PORT] [--url URL]
```

`preview` 不会触发重新构建，只负责在 `127.0.0.1` 上把已经生成好的目录按真实静态托管的方式提供出来，用于上线前验收：

- 端口优先级：`--port PORT` > `folio.toml` 中的 `server.port` > 默认 `8080`。
- 浏览器打开下例的 `http://127.0.0.1:8080/my-docs/` 即可检查子路径。当传入 `--url` 或 `folio.toml` 配置了带子路径的 `[site].url`（例如 `https://example.github.io/my-docs/`）时，`preview` 会同时挂载子路径入口 `/my-docs/` 与根入口 `/`，自动把裸路径 `/my-docs` 302 跳转到 `/my-docs/`，并在缺失任意路径时返回站点自己的 `404.html` 与状态码 `404`。

```bash
# 本地按项目子路径构建并验收
folio build --url https://example.github.io/my-docs/ --strict-links
folio preview --url https://example.github.io/my-docs/ --port 8080
```

## 部署方式一：自定义域名（根路径）

如果你把站点部署到自定义域名根路径（例如 `https://example.com/`）：

1. 在 `folio.toml` 中设置站点地址：

```toml
[site]
title = "我的站点"
url = "https://example.com/"

[build]
strict_links = true
```

2. 在 `static/CNAME` 中写入域名（如使用 GitHub Pages 根域名托管）：

```text
example.com
```

3. 构建并部署 `public/` 目录：

```bash
folio build --strict-links
```

构建完成后，`public/` 中的 `feed.xml`、`sitemap.xml`、各页面的 `<link rel="canonical">` 和 Open Graph 标签都会指向 `https://example.com/...`，`404.html` 中的资源与导航链接也会以 `/` 为根路径。

::: warning 关于内置页脚署名与部署期后处理
Formlight Folio v1.0.0 内置主题的页脚生成器署名固定为纯文本：

```html
<span>由 Formlight Folio 生成</span>
```

你可以在 `theme.toml` 通过顶层 `footer = "..."` 添加自己的页脚文字（自动 HTML 转义）。如果你在外部参考博客站点看到页脚中的 “Formlight Folio” 是指向 GitHub 的超链接，那是该博客仓库在 `folio build` 之后通过自己的 `scripts/prepare_pages.py` 对 `public/*.html` 执行部署期后处理（顺带写入 `public/CNAME`）补上的，并非 v1.0.0 内置主题的默认行为。
:::

## 部署方式二：GitHub Pages 项目子路径（Pages Artifact）

使用 GitHub 官方 Pages Actions 部署项目仓库文档或站点时，**不需要硬编码子路径**，直接从 `actions/configure-pages` 读取实际的 `base_url` 传给 `folio build --url` 即可。无论你的 GitHub 账号使用默认 `*.github.io/<repo>/` 还是配置了账号级自定义域名（例如 `https://yoimiyalove.top/formlight-folio/`），`base_url` 都会自动匹配真实线上地址。

本项目的[完整 Pages workflow](https://github.com/Rukkhadevata123/formlight-folio/blob/main/.github/workflows/docs.yml) 可以作为模板。它从正式发行页下载并校验 Linux 包，再将 `docs/content/`、`docs/static/` 和两个 TOML 配置复制到临时站点目录，用同一个可执行文件执行严格构建。上传的目录是临时站点的 `public/`。

- 首次发布，在**项目仓库**的 **Settings → Pages → Build and deployment → Source** 选择 **GitHub Actions**。
- PR 和手动选择的开发分支用项目子路径进行构建验证；推送文档到 `main` 或手动选择 `main` 运行 **Deploy Docs** 时，工作流读取 Pages 的实际地址并部署。
- 操作本项目时，从仓库根目录可执行 `folio build --site docs --url https://example.org/formlight-folio/ --strict-links`，然后执行 `folio preview --site docs --url https://example.org/formlight-folio/`，在浏览器打开 `http://127.0.0.1:8080/formlight-folio/`。这里的 `folio` 指已加入 PATH 的发行程序。
- 首次上线后打开工作流的 `github-pages` 环境给出的地址，检查首页、嵌套指南、深层 404 的返回首页链接、RSS 和站点地图。
