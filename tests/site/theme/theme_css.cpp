#include <sha256.h>
#include "../site_fixture.hpp"
import formlight.folio.publication;

namespace
{
using namespace formlight::folio;
using namespace site_test;

std::string stylesheet_path(const std::string& bytes)
{
    return "assets/theme." + SHA256{}(bytes).substr(0, 16) + ".css";
}

void check_number_format()
{
    struct CommaDecimal final : std::numpunct<char>
    {
        char do_decimal_point() const override { return ','; }
    };
    ThemeOptions options;
    options.typography.line_height = {2.125, true};
    const auto previous = std::locale::global(std::locale(std::locale::classic(), new CommaDecimal));
    const auto css = theme_css(options);
    std::locale::global(previous);
    require(css == ":root {\n    --line-height: 2.125;\n}\n", "locale changed CSS numbers or default declarations");
}

void check_overrides(const fs::path& root)
{
    const auto output = root / "public";
    const auto theme = root / "theme.toml";
    const auto manifest = root / ".public.folio-manifest.json";
    fs::create_directory(root / "content");
    fs::create_directories(root / "static/assets");
    write_file(root / "content/post.md", "+++\nurl = 'docs/deep/post.html'\n+++\n");
    write_file(root / "folio.toml", "[site]\nurl = 'https://example.org/blog/'");
    write_file(root / "static/site.css", "body{}");
    write_file(root / "static/custom.css", "html{}");
    constexpr auto config = "assets.stylesheets = ['site.css']\n";
    const auto publish = [&] {
        const auto result = publish_site(root, output);
        require(result && result->empty(), "could not publish configured CSS");
    };
    write_file(theme, config);
    publish();
    const auto original = read_bytes(output / "index.html");
    require(!original.contains("rel=\"stylesheet\" href=\"./assets/theme."), "unexpected extra stylesheet");

    const std::string css = ":root {\n    --content-max: 1440px;\n    --shape-md: 0px;\n    --line-height: 1.95;\n}\n";
    const auto first = stylesheet_path(css);
    write_file(theme, std::string(config) + "typography.line_height = 1.95\nshape.medium = 0\n[layout]\nmax_width = 1440");
    publish();
    const auto published = read_bytes(manifest);
    require(read_bytes(output / first) == css && published.contains(first) && !fs::exists(output / "assets/theme.css"),
            "the stylesheet should only be published at its content fingerprint");
    for (const auto& [page, prefix] : {std::pair{"index.html", "./"}, {"docs/deep/post.html", "../../"}, {"404.html", "/blog/"}})
    {
        const auto html = read_bytes(output / page);
        const auto link = std::format(R"(<link rel="stylesheet" href="{}{}">)", prefix, first);
        const auto pos = html.find(link);
        const auto site = html.find(std::format("href=\"{}site.", prefix));
        const auto custom = html.find(std::format("href=\"{}custom.", prefix));
        require(html.find("assets/print.") < pos && pos == html.rfind(link) && pos < site && site < custom && custom != html.npos,
                std::format("wrong CSS URL or order in {}", page));
    }
    publish();
    require(read_bytes(manifest) == published && read_bytes(output / first) == css, "unstable repeated build");

    const std::string changed = ":root {\n    --content-max: 1441px;\n}\n";
    const auto second = stylesheet_path(changed);
    write_file(theme, std::string(config) + "layout.max_width = 1441");
    write_file(root / "static" / second, "occupied");
    const auto conflict = publish_site(root, output);
    require(!conflict && std::get<std::string>(conflict.error()).contains(second) &&
            read_bytes(manifest) == published && !fs::exists(output / second), "collision changed the published site");
    fs::remove(root / "static" / second);
    publish();
    require(!fs::exists(output / first) && read_bytes(output / second) == changed &&
            read_bytes(output / "index.html").contains(second), "stale CSS after an override change");
    write_file(theme, "layout.max_width = 2401");
    require(!publish_site(root, output) && read_bytes(output / second) == changed, "invalid input replaced good CSS");

    write_file(output / "assets/theme.mine.css", "mine");
    write_file(theme, std::string(config) + "layout.max_width = 1380");
    publish();
    require(read_bytes(output / "index.html") == original && !fs::exists(output / second) &&
            !read_bytes(manifest).contains(second) && read_bytes(output / "assets/theme.mine.css") == "mine",
            "explicit defaults must restore the original page and remove only managed CSS");
    write_file(theme, config);
    publish();
    require(read_bytes(output / "index.html") == original, "removing overrides did not restore the default page");
}
}

int main()
{
    try
    {
        check_number_format();
        check_overrides(site_test::TemporarySite{}.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
