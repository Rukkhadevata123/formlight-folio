import std;
import formlight.folio.article_pages;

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
    ArticlePageOptions options{.deployment_path = "/blog/", .additional_files = {"img/chart.png"}};
    const auto forward = build_article_pages(sources, options);
    std::ranges::reverse(sources);
    const auto reverse = build_article_pages(sources, options);
    if (!forward || !reverse || forward->html_by_path != reverse->html_by_path || forward->html_by_path.size() != 2)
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
    if (issues.size() != 3 || !std::ranges::equal(issues, reverse->diagnostics, {},
                                                   &LinkTargetDiagnostic::format, &LinkTargetDiagnostic::format))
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
    const auto preview = build_article_pages(sources, options);
    if (!preview || !preview->html_by_path.contains("preview/draft.html") || preview->diagnostics.size() != 3)
        return false;
    return preview->diagnostics[0].format() == issues[0].format() &&
           preview->diagnostics[1].format() == issues[2].format() &&
           preview->diagnostics[2].source_path == "draft.md" && preview->diagnostics[2].reference.target == "missing.md";
}

bool check_descriptions()
{
    const std::array sources{
        ArticleSource{"note.md", "+++\ndescription = '　笔记 & <em>示例</em>　'\n+++\n# A *note*"},
        ArticleSource{"page.md", "+++\narticle = false\ndescription = 'About this site'\n+++\nBody."},
        ArticleSource{"missing.md", "# No description"},
        ArticleSource{"blank.md", "+++\ndescription = '　 '\n+++\nBody."}
    };
    SiteConfig config;
    config.description = "Site summary";
    const auto pages = build_article_pages(sources, {}, config);
    if (!pages)
        return false;

    for (const auto& [path, text] : {std::pair{"note.html", "笔记 &amp; &lt;em&gt;示例&lt;/em&gt;"},
                                     std::pair{"page.html", "About this site"}})
    {
        const auto& html = pages->html_by_path.at(path);
        const auto title_end = html.find("</h1>");
        if (title_end == html.npos)
            return false;
        const auto next = html.find_first_not_of(" \t\r\n", title_end + 5);
        const auto lead = std::format("<p class=\"article-lead\">{}</p>", text);
        if (next == html.npos || !std::string_view(html).substr(next).starts_with(lead))
        {
            std::cerr << "Expected escaped description immediately after the title in " << path << '\n';
            return false;
        }
    }
    for (const auto path : {"missing.html", "blank.html"})
        if (pages->html_by_path.at(path).contains("class=\"article-lead\""))
        {
            std::cerr << "Unexpected description in " << path << '\n';
            return false;
        }
    return true;
}

bool check_article_dates()
{
    const std::array sources{
        ArticleSource{"leap.md", "+++\ndate = 2000-02-29\nupdated = 2001-03-01\ntags = ['Notes']\n+++\n# Leap day"},
        ArticleSource{"early.md", "+++\ndate = 0001-01-02\n+++\n# Early date"},
        ArticleSource{"undated.md", "# Undated"},
        ArticleSource{"updated.md", "+++\nupdated = 2025-03-01\n+++\n# Updated only"},
        ArticleSource{"page.md", "+++\narticle = false\ndate = 2025-03-01\n+++\n# Page"},
        ArticleSource{"page-updated.md", "+++\narticle = false\nupdated = 0001-01-02\n+++\n# Updated page"},
        ArticleSource{"same-day.md", "+++\ndate = 2024-02-29\nupdated = 2024-02-29\n+++\n# Same day"}
    };
    const auto pages = build_article_pages(sources);
    if (!pages)
        return false;

    constexpr std::string_view badge = "<span class=\"article-date\">";
    for (const auto& [path, date] : {std::pair{"leap.html", "2000-02-29"}, std::pair{"early.html", "0001-01-02"}})
    {
        const auto& html = pages->html_by_path.at(path);
        const auto start = html.find(badge);
        const auto end = html.find("</span>", start);
        const auto time = std::format("<time datetime=\"{0}\">{0}</time>", date);
        const auto markup = start == html.npos ? std::string_view{} : std::string_view(html).substr(start, end - start);
        if (end == html.npos || !markup.contains(time) || !markup.contains("<svg width=\"14\" height=\"14\"") ||
            !markup.contains("aria-hidden=\"true\""))
        {
            std::cerr << "Expected publication date " << date << " in " << path << '\n';
            return false;
        }
    }
    for (const auto path : {"undated.html", "updated.html", "page.html", "page-updated.html"})
        if (pages->html_by_path.at(path).contains(badge))
        {
            std::cerr << "Unexpected publication date in " << path << '\n';
            return false;
        }

    for (const auto& [path, date] : {std::pair{"leap.html", "2001-03-01"}, std::pair{"updated.html", "2025-03-01"},
                                     std::pair{"page-updated.html", "0001-01-02"}, std::pair{"same-day.html", "2024-02-29"}})
    {
        const auto& html = pages->html_by_path.at(path);
        const auto update = std::format("<span class=\"article-date article-updated\">更新于 <time datetime=\"{0}\">{0}</time></span>", date);
        const auto bar = html.find("<div class=\"article-meta-bar\">");
        const auto label = html.find(update);
        if (!(bar < label && label < html.find("</div>", bar)))
        {
            std::cerr << "Expected update date " << date << " inside the metadata bar in " << path << '\n';
            return false;
        }
    }
    for (const auto path : {"early.html", "undated.html", "page.html"})
        if (pages->html_by_path.at(path).contains("article-updated"))
        {
            std::cerr << "Unexpected update date in " << path << '\n';
            return false;
        }
    for (const auto path : {"leap.html", "same-day.html"})
    {
        const auto& html = pages->html_by_path.at(path);
        if (html.find(badge) >= html.find("article-updated"))
        {
            std::cerr << "Expected publication date before update date in " << path << '\n';
            return false;
        }
    }
    return true;
}

bool check_reading_time()
{
    std::string body;
    for (int i = 0; i < 301; ++i)
        body += "字";

    const std::array sources{
        ArticleSource{"empty.md", ""},
        ArticleSource{"dated.md", "+++\ndate = 2025-01-01\nupdated = 2025-01-02\n+++\n" + body},
        ArticleSource{"page.md", "+++\narticle = false\nupdated = 2025-01-02\n+++\n" + body}
    };
    const auto pages = build_article_pages(sources);
    if (!pages)
        return false;

    constexpr std::string_view badge = "<span class=\"article-date article-reading-time\">";
    for (const auto& [path, minutes] : {std::pair{"empty.html", 1}, std::pair{"dated.html", 2}})
    {
        const auto& html = pages->html_by_path.at(path);
        const auto bar = html.find("<div class=\"article-meta-bar\">");
        const auto clock = html.find(badge, bar);
        const auto label = html.find(std::format("预计阅读 {} 分钟", minutes), clock);
        const auto end = html.find("</span>", clock);
        if (label == html.npos || !(clock < label && label < end && end < html.find("</div>", bar)))
        {
            std::cerr << "Expected " << minutes << " reading minutes inside the metadata bar in " << path << '\n';
            return false;
        }
    }
    const auto& dated = pages->html_by_path.at("dated.html");
    if (dated.find("article-updated") >= dated.find(badge) || pages->html_by_path.at("page.html").contains(badge))
    {
        std::cerr << "Reading time must follow the dates and appear on articles only\n";
        return false;
    }
    return true;
}

bool check_input_errors()
{
    std::array sources{ArticleSource{"one.md", ""}, ArticleSource{"two.md", "+++\nurl = 'one.html'\n+++\n"}};
    const auto conflict = build_article_pages(sources);
    if (conflict || !std::holds_alternative<std::string>(conflict.error()))
        return false;
    sources[1] = sources[0];
    const auto duplicate = build_article_pages(sources);
    if (duplicate || !std::holds_alternative<std::string>(duplicate.error()))
        return false;
    sources[1] = {"bad.md", "+++\ndraft = 1\n+++\n"};
    const auto invalid = build_article_pages(sources);
    if (invalid)
        return false;
    const auto* error = std::get_if<FrontmatterError>(&invalid.error());
    return error && error->source_path == "bad.md" && error->line == 2;
}
}

int main()
{
    return check_order_and_drafts() && check_descriptions() && check_article_dates() &&
           check_reading_time() && check_input_errors() ? 0 : 1;
}
