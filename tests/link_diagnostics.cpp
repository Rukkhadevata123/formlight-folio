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
    const auto issues = find_missing_link_targets(routes, published, page, refs);
    if (issues.size() != 3)
    {
        std::cerr << "Expected two draft references and one missing image, got " << issues.size() << '\n';
        return false;
    }

    const auto matches = [&](const MissingLinkTarget& issue, ReferenceKind kind, std::string_view marker,
                             std::string_view target, std::string_view output, std::size_t line, std::size_t column) {
        const auto& ref = issue.reference;
        if (issue.source_path == page && issue.output_path == output && ref.kind == kind && ref.target == target &&
            ref.byte_offset == source.find(marker) && ref.line == line && ref.column == column)
            return true;
        std::cerr << "Unexpected target " << issue.output_path << " at " << issue.source_path
                  << '(' << ref.line << ',' << ref.column << "): " << ref.target << '\n';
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
    return find_missing_link_targets(routes, published, page, refs).empty();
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
    const auto issues = find_missing_link_targets(routes, files, page, refs, "/blog/");
    if (issues.size() == 2 && issues[0].output_path == "other.html" && issues[1].output_path == "unlisted/")
        return true;
    for (const auto& issue : issues)
        std::cerr << issue.reference.target << " -> " << issue.output_path << '\n';
    return false;
}
} // namespace

int main()
{
    return check_use_sites("\n") && check_use_sites("\r\n") && check_published_paths() ? 0 : 1;
}
