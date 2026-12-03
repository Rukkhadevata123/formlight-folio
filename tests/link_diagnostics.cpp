import std;
import formlight.folio.article_links;
import formlight.folio.frontmatter;

namespace
{
using namespace formlight::folio;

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
    PublishedFiles published{metadata->output_path, "manual/setup.html", "notes/exists.png"};
    const auto refs = read_markdown_references(source, metadata->body_offset);
    const auto issues = check_link_targets(routes, published, page, refs);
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

    published.insert("preview/later.html");
    published.insert("notes/img 1.png");
    return check_link_targets(routes, published, page, refs).empty();
}

bool check_published_paths()
{
    constexpr std::string_view page = "start.md";
    const ArticleRoutes routes{{std::string(page), "guides/deep/start.html"}};
    const PublishedFiles files{"guides/deep/start.html", "index.html", "docs/index.html",
                                                   "guides/icon.png", "media/A&B.png"};
    const auto refs = read_markdown_references(
        "[root](/blog) [index](/blog/) [dir](docs/) [dir](docs) [image](../icon.png)\n"
        "![asset](/blog/docs/../media/A%26B.png?q=1) [not published](other.md#anchor)\n"
        "[absent](/blog/unlisted/) [other site](/blogger/out.html) [hash](#here) [query](?p=1)\n"
        "[remote](https://example.org/page) [cdn](//cdn.example/p.png) [mail](mailto:a@example.org)\n"
        "[invalid](%ZZ) [escape](..%5Cbad.md)");
    const auto issues = check_link_targets(routes, files, page, refs, "/blog/");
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
    const PublishedFiles files{"start.html", "setup.html", "Docs/index.html", "DOCS", "Logo.svg", "logo.svg",
                               "图片/Été 1.png", "straße.txt"};
    const auto refs = read_markdown_references(
        "[guide](Setup.html?q=1#install)\n"
        "[manual](/blog/docs/)\n"
        "![photo](图片/%C3%A9t%C3%A9%201.PNG)\n"
        "[icon](LOGO.svg)\n"
        "[missing](elsewhere.html) [space](图片/Été%20%201.png) [letters](strasse.txt)\n"
        "[exact](Docs) [exact](logo.svg) [exact](setup.html) [overlong](%C1%93etup.html)\n");
    const auto issues = check_link_targets(routes, files, page, refs, "/blog/");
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
bool check_deployment_boundary()
{
    constexpr std::string_view page = "start.md";
    const ArticleRoutes routes{{std::string(page), "guides/deep/start.html"}};
    const PublishedFiles files{"index.html", "docs/index.html", "shared.png"};
    const auto refs = read_markdown_references(
        "[bare](/blog) [index](/blog/) [dir](/blog/docs/) [inside](../../docs/)\n"
        "[empty segment](/blog//../docs/) [return](/other/../blog/docs) [encoded](/bl%6Fg/docs/)\n"
        "[prefix](/blogger/docs/?q=1#part)\n"
        "![image](../../../shared.png?v=2#plot)\n"
        "[parent](/blog/%2e%2E/shared.png) [case](/BLOG/docs/) [root](/)\n"
        "[slash](/blog%2Fdocs/) [external](//cdn.example/img) [skip](%2Fbad)\n");
    const auto issues = check_link_targets(routes, files, page, refs, "/blog/");
    constexpr std::string_view expected[]{"/blogger/docs/", "/shared.png", "/shared.png", "/BLOG/docs/",
                                          "/", "/blog%2Fdocs/"};
    if (issues.size() != std::size(expected) + 1 || !std::holds_alternative<InvalidLocalUrl>(issues.back().target))
    {
        std::cerr << "Expected six out-of-deployment warnings and one invalid URL, got " << issues.size() << '\n';
        return false;
    }
    for (std::size_t i = 0; i < std::size(expected); ++i)
    {
        const auto* outside = std::get_if<OutsideDeployment>(&issues[i].target);
        if (!outside || outside->host_path != expected[i] || outside->deployment_path != "/blog/")
        {
            std::cerr << issues[i].format() << '\n';
            return false;
        }
    }
    const auto image = issues[1].format();
    if (image != "start.md(4,1): warning: image target '../../../shared.png?v=2#plot' "
                 "resolves to '/shared.png' outside deployment path '/blog/'")
    {
        std::cerr << image << '\n';
        return false;
    }

    const auto root_refs = read_markdown_references("[root](/) [clamp](../../../../shared.png)");
    return check_link_targets(routes, files, page, root_refs, "/").empty();
}

bool check_invalid_local_urls()
{
    constexpr std::string_view page = "notes/start.md";
    const ArticleRoutes routes{{std::string(page), "guide/start.html"}};
    const PublishedFiles files{"guide/start.html", "notes/100%.png", "notes/guide.html"};
    const auto refs = read_markdown_references(
        "😀 ![chart](images\\cover.png)\n"
        "[one][ref] [two][ref]\n"
        "[outside](/else/%A) [nul](bad%00.md) [drive](C:\\docs\\index.md)\n"
        "[query](guide.md?q=%G0) [fragment](#bad%) [slash](%2fdocs)\n"
        "[encoded slash](img%5ccover.png) [query only](?q=%)\n"
        "[ok](100%25.png) [ok](guide.md?q=%5C#%25)\n"
        "[external](https://example.org/%ZZ) [cdn](//cdn.example/%ZZ) [mail](mailto:a%ZZ@example.org)\n\n"
        "[ref]: bad%2X.md\n");
    const auto issues = check_link_targets(routes, files, page, refs, "/blog/");
    constexpr std::string_view expected_targets[]{
        "images\\cover.png", "bad%2X.md", "bad%2X.md", "/else/%A", "bad%00.md", "C:\\docs\\index.md",
        "guide.md?q=%G0", "#bad%", "%2fdocs", "img%5ccover.png", "?q=%"};
    if (issues.size() != std::size(expected_targets))
    {
        std::cerr << "Expected " << std::size(expected_targets) << " invalid local URLs, got " << issues.size() << '\n';
        return false;
    }
    for (std::size_t i = 0; i < issues.size(); ++i)
        if (!std::holds_alternative<InvalidLocalUrl>(issues[i].target) || issues[i].reference.target != expected_targets[i])
        {
            std::cerr << issues[i].format() << '\n';
            return false;
        }
    return issues[0].format() == "notes/start.md(1,4): warning: image target 'images\\cover.png' "
                                 "contains a backslash in its path; use '/'" &&
           issues[1].reference.column == 1 && issues[2].format() ==
               "notes/start.md(2,12): warning: link target 'bad%2X.md' contains a malformed percent escape";
}
} // namespace

int main()
{
    return check_invalid_local_urls() && check_use_sites("\n") && check_use_sites("\r\n") && check_published_paths() &&
           check_published_spelling() && check_deployment_boundary()
        ? 0 : 1;
}
