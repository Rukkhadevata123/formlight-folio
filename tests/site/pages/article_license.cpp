#include "../site_fixture.hpp"
import formlight.folio.publication;

namespace
{
using namespace site_test;
using namespace formlight::folio;

void check_footer(const fs::path& path, std::string_view markup)
{
    const auto html = read_bytes(path);
    const auto start = html.find("<footer class=\"article-license\"");
    if (markup.empty())
    {
        require(start == html.npos, std::format("unexpected license on {}", path.string()));
        return;
    }

    const auto body = html.find("class=\"article-body\"");
    const auto end = html.find("</footer>", start);
    const auto article_end = html.find("</article>");
    require(start != html.npos, std::format("missing license on {}", path.string()));
    require(body < start && end < article_end && article_end != html.npos, "license must follow the body inside the article");
    const auto footer = std::string_view(html).substr(start, end - start);
    require(footer.starts_with("<footer class=\"article-license\" aria-label=\"文章许可\">") &&
            footer.contains("<span>本文许可：</span>") && footer.contains(markup),
            std::format("incorrect license on {}", path.string()));
}

void check_licenses(const fs::path& root)
{
    const auto content = root / "content";
    const auto output = root / "public";
    fs::create_directory(content);
    write_file(root / "folio.toml", "[license]\nname = 'Site license'\nurl = 'https://example.org/site'\n");
    write_file(content / "inherit.md", "# Inherited");
    write_file(content / "page.md", "+++\narticle = false\n+++\n# Plain page");
    write_file(content / "hide.md", "+++\nlicense = { enabled = false }\n+++\n# Hidden");
    write_file(content / "plain.md", "+++\nlicense = { name = 'MIT' }\n+++\n# Text");
    write_file(content / "custom.md", "+++\n[license]\nname = 'Custom'\nurl = 'https://example.org/legal?q=1#terms'\n+++");
    write_file(content / "terms.md", "+++\narticle = false\n[license]\nname = '<A & B>'\n"
               "url = 'https://example.org/terms?a=1&b=2'\n+++");

    require(publish_site(root, output).has_value(), "could not publish license examples");
    check_footer(output / "inherit.html", R"(<a href="https://example.org/site" rel="license">Site license</a>)");
    check_footer(output / "page.html", {});
    check_footer(output / "hide.html", {});
    check_footer(output / "plain.html", "<span>MIT</span>");
    check_footer(output / "custom.html", R"(<a href="https://example.org/legal?q=1#terms" rel="license">Custom</a>)");
    check_footer(output / "terms.html", R"(<a href="https://example.org/terms?a=1&amp;b=2" rel="license">&lt;A &amp; B&gt;</a>)");

    write_file(root / "folio.toml", "[license]\nenabled = false\n");
    require(publish_site(root, output).has_value(), "could not republish with the site license disabled");
    check_footer(output / "inherit.html", {});
    check_footer(output / "plain.html", "<span>MIT</span>");

    const auto previous = read_bytes(output / "plain.html");
    write_file(content / "plain.md", "# Revised text");
    write_file(root / "folio.toml", "[license]\nname = 42\n");
    const auto invalid = publish_site(root, output);
    require(!invalid, "expected invalid site license to prevent publication");
    const auto* error = std::get_if<SiteConfigError>(&invalid.error());
    require(error && error->source_path == root / "folio.toml" && error->line == 2 && error->column == 8,
            "invalid license should identify the configuration value");
    require(read_bytes(output / "plain.html") == previous, "failed configuration changed published HTML");
}
}

int main()
{
    try
    {
        const TemporarySite site;
        check_licenses(site.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
