#include "diagnostic_cases.hpp"
import formlight.folio.frontmatter;

namespace
{
using namespace formlight::folio;
using diagnostic_test::published_files;

bool check_use_sites(std::string_view newline)
{
    constexpr std::string_view page = "notes/start.md";
    std::string source = "\xef\xbb\xbf";
    for (std::string_view line : {"+++", "url = 'journal/deep/start.html'", "title = '[skip](ignored.md)'", "+++",
                                  "\U0001f600 [one][ref] [two][ref]", "[![plot](img%201.png?v=2#p)](guide.md#ok)",
                                  "![outer ![alt](hidden.png)](exists.png)", "`[code](literal.md)`",
                                  "", "[ref]: draft.md?print=1#section"})
        source.append(line).append(newline);
    const auto metadata = read_frontmatter(page, source);
    if (!metadata)
        return false;
    const ArticleRoutes routes{{std::string(page), metadata->output_path}, {"notes/guide.md", "manual/setup.html"},
                               {"notes/draft.md", "preview/later.html"}};
    auto published = published_files({metadata->output_path, "manual/setup.html", "notes/exists.png"});
    const auto refs = read_markdown_references(source, metadata->body_offset);
    const auto issues = published.check_links(routes, page, refs);
    if (issues.size() != 3)
    {
        std::cerr << "Expected two draft references and one missing image, got " << issues.size() << '\n';
        return false;
    }

    const auto matches = [&](const LinkTargetDiagnostic& issue, ReferenceKind kind, std::string_view marker,
                             std::string_view target, std::string_view output, std::size_t line, std::size_t column) {
        const auto& ref = issue.reference;
        const auto* file = std::get_if<UnpublishedTarget>(&issue.target);
        if (file && file->published_spellings.empty() && file->output_path == output && issue.source_path == page &&
            ref.kind == kind && ref.target == target &&
            ref.byte_offset == source.find(marker) && ref.line == line && ref.column == column)
            return true;
        std::cerr << issue.format() << '\n';
        return false;
    };
    if (!matches(issues[0], ReferenceKind::link, "[one]", "draft.md?print=1#section", "preview/later.html", 5, 4) ||
        !matches(issues[1], ReferenceKind::link, "[two]", "draft.md?print=1#section", "preview/later.html", 5, 15) ||
        !matches(issues[2], ReferenceKind::image, "![plot]", "img%201.png?v=2#p", "notes/img 1.png", 6, 2))
        return false;

    if (issues[2].format() != "notes/start.md(6,2): warning: image target 'img%201.png?v=2#p' is not published (output 'notes/img 1.png')")
    {
        std::cerr << issues[2].format() << '\n';
        return false;
    }

    published.add_file("preview/later.html");
    published.add_file("notes/img 1.png");
    return published.check_links(routes, page, refs).empty();
}

bool check_published_paths()
{
    constexpr std::string_view page = "start.md";
    const ArticleRoutes routes{{std::string(page), "guides/deep/start.html"}};
    const auto files = published_files({"guides/deep/start.html", "index.html", "docs/index.html",
                                                   "guides/icon.png", "media/A&B.png"});
    const auto refs = read_markdown_references(
        "[root](/blog) [index](/blog/) [dir](docs/) [dir](docs) [image](../icon.png)\n"
        "![asset](/blog/docs/../media/A%26B.png?q=1) [not published](other.md#anchor)\n"
        "[absent](/blog/unlisted/) [other site](/blogger/out.html) [hash](#here) [query](?p=1)\n"
        "[remote](https://example.org/page) [cdn](//cdn.example/p.png) [mail](mailto:a@example.org)\n"
        "[invalid](%ZZ) [escape](..%5Cbad.md)");
    const auto issues = files.check_links(routes, page, refs, "/blog/");
    if (issues.size() == 5)
    {
        const auto* article = std::get_if<UnpublishedTarget>(&issues[0].target);
        const auto* directory = std::get_if<UnpublishedTarget>(&issues[1].target);
        const auto* outside = std::get_if<OutsideDeployment>(&issues[2].target);
        if (article && article->output_path == "other.html" && directory && directory->output_path == "unlisted/" &&
            outside && outside->host_path == "/blogger/out.html" &&
            std::holds_alternative<InvalidLocalUrl>(issues[3].target) &&
            std::holds_alternative<InvalidLocalUrl>(issues[4].target))
            return true;
    }
    for (const auto& issue : issues)
        std::cerr << issue.format() << '\n';
    return false;
}

bool check_published_spelling()
{
    constexpr std::string_view page = "start.md";
    const ArticleRoutes routes{{std::string(page), "start.html"}};
    const auto files = published_files({"start.html", "setup.html", "Docs/index.html", "DOCS", "Logo.svg", "logo.svg",
                               "图片/Été 1.png", "straße.txt"});
    const auto refs = read_markdown_references(
        "[guide](Setup.html?q=1#install)\n"
        "[manual](/blog/docs/)\n"
        "![photo](图片/%C3%A9t%C3%A9%201.PNG)\n"
        "[icon](LOGO.svg)\n"
        "[missing](elsewhere.html) [space](图片/Été%20%201.png) [letters](strasse.txt)\n"
        "[exact](Docs) [exact](logo.svg) [exact](setup.html) [overlong](%C1%93etup.html)\n");
    const auto issues = files.check_links(routes, page, refs, "/blog/");
    if (issues.size() != 8)
    {
        std::cerr << "Expected four case mismatches and four missing paths, got " << issues.size() << '\n';
        return false;
    }

    const std::vector<std::vector<std::string>> expected{
        {"setup.html"}, {"Docs/index.html"}, {"图片/Été 1.png"}, {"Logo.svg", "logo.svg"}, {}, {}, {}, {}};
    for (std::size_t i = 0; i < issues.size(); ++i)
    {
        const auto* file = std::get_if<UnpublishedTarget>(&issues[i].target);
        if (!file || file->published_spellings != expected[i])
        {
            std::cerr << "Unexpected published spellings: " << issues[i].format() << '\n';
            return false;
        }
    }

    const auto guide = issues[0].format();
    const auto icon = issues[3].format();
    if (guide == "start.md(1,1): warning: link target 'Setup.html?q=1#install' differs in case from published path 'setup.html'" &&
        icon == "start.md(4,1): warning: link target 'LOGO.svg' differs in case from published paths 'Logo.svg', 'logo.svg'")
        return true;
    std::cerr << guide << '\n' << icon << '\n';
    return false;
}
} // namespace

int main()
{
    using namespace diagnostic_test;
    return check_invalid_local_urls() && check_use_sites("\n") && check_use_sites("\r\n") && check_published_paths() &&
           check_published_spelling() && check_deployment_boundary() && check_heading_anchors()
        ? 0 : 1;
}
