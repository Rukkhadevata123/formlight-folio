import std;
import formlight.folio.site_pages;

namespace
{
using namespace formlight::folio;

bool check_order_and_drafts()
{
    std::array sources{
        ArticleSource{"a.md", "+++\nurl = 'posts/a.html'\n+++\n# A\n\n"
                              "[note](b.md#fn:1) [wrong note](b.md#fn:2) ![plot](img/chart.png)\n"
                              "[draft](draft.md#draft)\n"},
        ArticleSource{"b.md", "+++\nurl = 'manual/b.html'\n+++\n# B\n\nA note[^x].\n\n"
                              "[back](a.md#a) [typo](a.md#wrong)\n\n[^x]: End.\n"},
        ArticleSource{"draft.md", "+++\ndraft = true\nurl = 'preview/draft.html'\n+++\n"
                                  "# Draft\n\n[broken](missing.md)\n"}};
    SiteBuildOptions options{.deployment_path = "/blog/"};
    const SiteFileInputs files{.additional_files = {"img/chart.png"}};
    const auto forward = build_site_pages(sources, options, {}, files);
    std::ranges::reverse(sources);
    const auto reverse = build_site_pages(sources, options, {}, files);
    if (!forward || !reverse || forward->html_by_path != reverse->html_by_path || forward->html_by_path.size() != 5)
    {
        std::cerr << "The published HTML should be identical in either render order\n";
        return false;
    }
    if (!forward->html_by_path.at("posts/a.html").contains("href=\"../manual/b.html#fn:1\"") ||
        !forward->html_by_path.at("manual/b.html").contains("id=\"fn:1\""))
    {
        std::cerr << "Expected the routed link in A and its footnote target in B\n";
        return false;
    }

    const auto& issues = forward->diagnostics;
    if (issues.size() != 3 || !std::ranges::equal(issues, reverse->diagnostics,
            [](const auto& a, const auto& b) { return a.format() == b.format(); }))
    {
        std::cerr << "Expected the same three warnings in source order for both builds\n";
        for (const auto& issue : issues)
            std::cerr << issue.format() << '\n';
        return false;
    }
    const auto* note = std::get_if<MissingAnchor>(&issues[0].target);
    const auto* draft = std::get_if<UnpublishedTarget>(&issues[1].target);
    const auto* typo = std::get_if<MissingAnchor>(&issues[2].target);
    if (!note || note->output_path != "manual/b.html" || note->id != "fn:2" ||
        issues[0].source_path != "a.md" || issues[0].reference.line != 6 ||
        !draft || draft->output_path != "preview/draft.html" ||
        !typo || typo->output_path != "posts/a.html" || typo->id != "wrong" || issues[2].source_path != "b.md")
        return false;

    options.include_drafts = true;
    const auto preview = build_site_pages(sources, options, {}, files);
    if (!preview || !preview->html_by_path.contains("preview/draft.html") || preview->diagnostics.size() != 3)
        return false;
    return preview->diagnostics[0].format() == issues[0].format() &&
           preview->diagnostics[1].format() == issues[2].format() &&
           preview->diagnostics[2].source_path == "draft.md" && preview->diagnostics[2].reference.target == "missing.md";
}

std::string published_on(std::string_view date)
{
    return std::format(R"(<span class="article-date">)"
        R"(<svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">)"
        R"(<rect width="18" height="18" x="3" y="4" rx="2"/><path d="M16 2v4M8 2v4M3 10h18"/></svg>)"
        R"(<time datetime="{0}">{0}</time></span>)", date);
}

std::string updated_on(std::string_view date)
{
    return std::format(R"(<span class="article-date article-updated">更新于 <time datetime="{0}">{0}</time></span>)", date);
}

std::string reading_time(int minutes)
{
    return std::format(R"(<span class="article-date article-reading-time">)"
        R"(<svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">)"
        R"(<circle cx="12" cy="12" r="10"/><polyline points="12 6 12 12 16 14"/></svg>)"
        "预计阅读 {} 分钟</span>", minutes);
}

// Ignore template indentation while keeping text and attributes intact.
std::string header_after_title(std::string_view html)
{
    constexpr std::string_view title_end = "</h1>";
    const auto title = html.find(title_end);
    const auto body = html.find("</header>", title);
    if (title == html.npos || body == html.npos || title >= body)
        throw std::runtime_error("Expected an H1 followed by the article body");
    const auto end = std::min(body, html.find(R"(<ul class="article-tags")", title));
    const auto start = title + title_end.size();
    std::string header;
    for (auto line : html.substr(start, end - start) | std::views::split('\n'))
    {
        const std::string_view text(line);
        if (const auto first = text.find_first_not_of(" \t\r"); first != text.npos)
            header += text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
    }
    return header;
}

bool check_page_headers()
{
    std::string long_body;
    for (int i = 0; i < 301; ++i)
        long_body += "字";
    const std::string draft = R"(<span class="draft-label tonal-badge draft-badge">草稿 · 仅供开发预览</span>)";

    struct Example
    {
        ArticleSource source;
        std::string_view escaped_description;
        std::string metadata;
        std::size_t published_pages = 4; // Article, home, year archive and 404.
    };
    const Example examples[]{
        {{"note.md", "+++\ndescription = '　笔记 & <em>示例</em>　'\ndate = 2000-02-29\nupdated = 2001-03-01\n"
                     "tags = ['Notes']\n+++\n# A *note*\n\n" + long_body}, "笔记 &amp; &lt;em&gt;示例&lt;/em&gt;",
         published_on("2000-02-29") + updated_on("2001-03-01") + reading_time(2), 6},
        {{"early.md", "+++\ndate = 0001-01-02\ndescription = '　 '\n+++"}, "", published_on("0001-01-02") + reading_time(1)},
        {{"empty.md", ""}, "", reading_time(1)},
        {{"updated.md", "+++\nupdated = 2025-03-01\n+++"}, "", updated_on("2025-03-01") + reading_time(1)},
        {{"same.md", "+++\ndate = 2024-02-29\nupdated = 2024-02-29\n+++"}, "",
         published_on("2024-02-29") + updated_on("2024-02-29") + reading_time(1)},
        {{"page.md", "+++\narticle = false\ndescription = 'About this site'\ndate = 2025-03-01\n+++\nBody."}, "About this site", "", 3},
        {{"updated-page.md", "+++\narticle = false\nupdated = 0001-01-02\n+++\n" + long_body}, "", updated_on("0001-01-02"), 3},
        {{"draft.md", "+++\ndraft = true\ndate = 2025-06-01\n+++"}, "", draft + published_on("2025-06-01") + reading_time(1)},
        {{"draft-page.md", "+++\ndraft = true\narticle = false\n+++"}, "", draft, 3}
    };
    SiteConfig config;
    config.description = "Site summary";
    for (const auto& [source, description, metadata, published_pages] : examples)
    {
        const auto pages = build_site_pages(std::span(&source, 1), {.include_drafts = true}, config);
        if (!pages || pages->html_by_path.size() != published_pages)
        {
            std::cerr << "Unexpected output page count for " << source.path << '\n';
            return false;
        }
        std::string expected;
        if (!description.empty())
            expected = std::format(R"(<p class="article-lead">{}</p>)", description);
        if (!metadata.empty())
            expected += std::format(R"(<div class="article-meta-bar">{}</div>)", metadata);

        const auto actual = header_after_title(pages->html_by_path.at(std::filesystem::path(source.path).replace_extension(".html").string()));
        if (actual != expected)
        {
            std::cerr << source.path << "\nExpected: " << expected << "\nActual: " << actual << '\n';
            return false;
        }
    }
    return true;
}

bool check_article_styles()
{
    const ArticleSource sources[]{
        {"entry.md", "+++\nstyle = 'journal'\ntags = ['Field']\n+++\n# Entry\n\n## Notes"},
        {"plain.md", "# Plain"},
        {"about.md", "+++\narticle = false\nstyle = 'About_2'\n+++"}
    };
    const auto site = build_site_pages(sources);
    if (!site)
        return false;
    for (const auto& [path, html] : site->html_by_path)
    {
        const auto first = html.find("data-style=");
        if (path == "entry.html" || path == "about.html")
        {
            const auto name = path == "entry.html" ? "journal" : "About_2";
            const auto tag = std::format(R"(<article data-folio="article" data-style="{}">)", name);
            if (!html.contains(tag) || first != html.rfind("data-style="))
                return false;
        }
        else if (first != html.npos)
        {
            std::cerr << "Unexpected article style on " << path << '\n';
            return false;
        }
    }
    const auto& pages = site->html_by_path;
    const auto& plain = pages.at("plain.html");
    return plain.contains(R"(<article data-folio="article">)") && plain.contains(R"(data-folio="prose")") &&
           !plain.contains(R"(data-folio="toc")") && pages.at("about.html").contains(R"(<body data-folio-page="article">)") &&
           pages.at("404.html").contains(R"(<body data-folio-page="404">)");
}

bool check_input_errors()
{
    std::array sources{ArticleSource{"one.md", ""}, ArticleSource{"two.md", "+++\nurl = 'one.html'\n+++\n"}};
    const auto conflict = build_site_pages(sources);
    if (conflict || !std::holds_alternative<std::string>(conflict.error()))
        return false;
    sources[1] = sources[0];
    const auto duplicate = build_site_pages(sources);
    if (duplicate || !std::holds_alternative<std::string>(duplicate.error()))
        return false;
    sources[1] = {"bad.md", "+++\ndraft = 1\n+++\n"};
    const auto invalid = build_site_pages(sources);
    if (invalid)
        return false;
    const auto* error = std::get_if<FrontmatterError>(&invalid.error());
    return error && error->source_path == "bad.md" && error->line == 2;
}
}

int main()
{
    return check_order_and_drafts() && check_page_headers() && check_article_styles() && check_input_errors() ? 0 : 1;
}
