# theme.toml 配置参考

只需填写要调整的字段。下表列出内置基础值，省略字段时还会继承样式包和布局预设。范围包含两端，数值直接写数字，单位由程序添加。

## [animation]

| 字段 | 类型 | 基础值 | 取值 | 单位 | CSS 变量 | 用途 |
| --- | --- | --- | --- | --- | --- | --- |
| `animation.duration` | 整数 | `180` | 0–2000 | ms | `--duration` | 统一的动效时长，省略时沿用各组件的时长 |
| `animation.enabled` | 布尔值 | `true` | true / false | — | — | 启用内置动效，仍尊重系统的减少动态效果设置 |

## [appearance]

| 字段 | 类型 | 基础值 | 取值 | 单位 | CSS 变量 | 用途 |
| --- | --- | --- | --- | --- | --- | --- |
| `appearance.default_palette` | 字符串 | `"atri"` | 英文字母开头的 ID | — | — | 默认配色 ID |
| `appearance.frame` | 枚举 | `"raised"` | flat / outlined / raised | — | — | 面板风格。省略时 blog 使用轻投影，docs 使用描边，minimal 使用平面分隔 |
| `appearance.mode` | 枚举 | `"system"` | system / light / dark | — | — | 没有访客偏好时的明暗模式 |
| `appearance.show_palette_picker` | 布尔值 | `true` | true / false | — | — | 允许访客选择并恢复主题色 |

## [features]

| 字段 | 类型 | 基础值 | 取值 | 单位 | CSS 变量 | 用途 |
| --- | --- | --- | --- | --- | --- | --- |
| `features.back_to_top` | 布尔值 | `true` | true / false | — | — | 显示回到顶部按钮 |
| `features.previous_next` | 布尔值 | `true` | true / false | — | — | 在文章末尾显示上一篇和下一篇链接 |
| `features.reading_progress` | 布尔值 | `true` | true / false | — | — | 显示阅读进度条 |
| `features.reading_time` | 布尔值 | `true` | true / false | — | — | 在文章和卡片上显示预计阅读时间 |
| `features.related_articles` | 布尔值 | `true` | true / false | — | — | 推荐相关文章 |
| `features.search` | 布尔值 | `true` | true / false | — | — | 显示站内搜索并发布搜索索引 |

## [layout]

| 字段 | 类型 | 基础值 | 取值 | 单位 | CSS 变量 | 用途 |
| --- | --- | --- | --- | --- | --- | --- |
| `layout.article_list` | 枚举 | `"list"` | list / grid / compact / cards | — | — | 首页和标签页的文章排布，文档布局省略时使用双列卡片 |
| `layout.density` | 枚举 | `"normal"` | compact / normal / comfortable | — | — | 列表和面板的间距 |
| `layout.header` | 枚举 | `"sticky"` | fixed / sticky / static | — | — | 顶栏固定在视口、吸顶或随页面滚动 |
| `layout.max_width` | 整数 | `1380` | 800–2400 | px | `--content-max` | 内容区最大宽度 |
| `layout.preset` | 枚举 | `"blog"` | blog / docs / minimal | — | — | 选择内置的预编译布局，显式指定的布局参数优先 |
| `layout.profile_position` | 枚举 | `"sidebar"` | sidebar / intro | — | — | 首页资料卡默认随资料栏显示或隐藏。选择 intro 时放在首页介绍旁，窄屏上放在介绍下方 |
| `layout.sidebar` | 枚举 | `"left"` | left / right / hidden | — | — | 资料栏和文章侧栏的位置，省略时由页面和预设决定 |
| `layout.toc` | 枚举 | `"right"` | left / right / hidden | — | — | 文章目录的位置，极简布局默认隐藏 |

## [shape]

| 字段 | 类型 | 基础值 | 取值 | 单位 | CSS 变量 | 用途 |
| --- | --- | --- | --- | --- | --- | --- |
| `shape.extra_large` | 整数 | `20` | 0–100 | px | `--shape-xl` | 首页横幅的圆角 |
| `shape.extra_small` | 整数 | `6` | 0–100 | px | `--shape-xs` | 图片和图表的小圆角 |
| `shape.large` | 整数 | `16` | 0–100 | px | `--shape-lg` | 文章卡片和归档面板的圆角 |
| `shape.medium` | 整数 | `12` | 0–100 | px | `--shape-md` | 正文提示框等容器的圆角 |
| `shape.small` | 整数 | `8` | 0–100 | px | `--shape-sm` | 导航项等小组件的圆角 |

## [typography]

| 字段 | 类型 | 基础值 | 取值 | 单位 | CSS 变量 | 用途 |
| --- | --- | --- | --- | --- | --- | --- |
| `typography.body_font` | 字符串 | `内置字体栈` | 单个字体族名 | — | `--font-body` | 正文首选字体 |
| `typography.code_font` | 字符串 | `内置字体栈` | 单个字体族名 | — | `--font-mono` | 等宽文本首选字体，内置回退优先使用 GoogleSansCode |
| `typography.font_size` | 整数 | `16` | 12–24 | px | `--font-size` | 基础字号，省略时尊重浏览器设置 |
| `typography.heading_font` | 字符串 | `内置字体栈` | 单个字体族名 | — | `--font-heading` | 标题首选字体，省略时跟随正文 |
| `typography.line_height` | 数值 | `1.8` | 1–3 | — | `--line-height` | 基础行高倍数，显式填写后也用于正文，省略时正文为 1.88 倍 |
