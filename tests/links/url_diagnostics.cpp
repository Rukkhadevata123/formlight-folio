#include "diagnostic_cases.hpp"

namespace diagnostic_test
{
using namespace formlight::folio;

bool check_deployment_boundary()
{
    constexpr std::string_view page = "start.md";
    const ArticleRoutes routes{{std::string(page), "guides/deep/start.html"}};
    const auto files = published_files({"index.html", "docs/index.html", "shared.png"});
    const auto refs = read_markdown_references(
        "[bare](/blog) [index](/blog/) [dir](/blog/docs/) [inside](../../docs/)\n"
        "[empty segment](/blog//../docs/) [return](/other/../blog/docs) [encoded](/bl%6Fg/docs/)\n"
        "[prefix](/blogger/docs/?q=1#part)\n"
        "![image](../../../shared.png?v=2#plot)\n"
        "[parent](/blog/%2e%2E/shared.png) [case](/BLOG/docs/) [root](/)\n"
        "[slash](/blog%2Fdocs/) [external](//cdn.example/img) [skip](%2Fbad)\n");
    const auto issues = files.check_links(routes, page, refs, "/blog/");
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
    return files.check_links(routes, page, root_refs, "/").empty();
}

bool check_invalid_local_urls()
{
    constexpr std::string_view page = "notes/start.md";
    const ArticleRoutes routes{{std::string(page), "guide/start.html"}};
    const auto files = published_files({"guide/start.html", "notes/100%.png", "notes/guide.html"});
    const auto refs = read_markdown_references(
        "😀 ![chart](images\\cover.png)\n"
        "[one][ref] [two][ref]\n"
        "[outside](/else/%A) [nul](bad%00.md) [drive](C:\\docs\\index.md)\n"
        "[query](guide.md?q=%G0) [fragment](#bad%) [slash](%2fdocs)\n"
        "[encoded slash](img%5ccover.png) [query only](?q=%)\n"
        "[ok](100%25.png) [ok](guide.md?q=%5C#%25)\n"
        "[external](https://example.org/%ZZ) [cdn](//cdn.example/%ZZ) [mail](mailto:a%ZZ@example.org)\n\n"
        "[ref]: bad%2X.md\n");
    const auto issues = files.check_links(routes, page, refs, "/blog/");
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
} // namespace diagnostic_test
