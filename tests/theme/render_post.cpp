import std;
import formlight.folio.theme_pages;

namespace
{
bool matches_page(const formlight::folio::Post& post, const std::filesystem::path& expected_path)
{
    std::ifstream expected(expected_path, std::ios::binary);
    std::ifstream start(expected_path.parent_path() / "layout-start.html", std::ios::binary);
    std::ifstream end(expected_path.parent_path() / "layout-end.html", std::ios::binary);
    if (!expected || !start || !end)
    {
        std::cerr << "Cannot read " << expected_path.string() << '\n';
        return false;
    }

    std::ostringstream contents;
    contents << start.rdbuf() << expected.rdbuf() << end.rdbuf();
    formlight::folio::HtmlWriter out;
    formlight::folio::render_post(out, post);
    if (out.view() != contents.view())
    {
        std::cerr << "Unexpected render for " << expected_path.string() << ":\n" << out.view();
        return false;
    }
    return true;
}
}

int main(int argc, char* argv[])
{
    using namespace formlight::folio;
    if (argc != 2)
        return 1;
    const std::filesystem::path directory(argv[1]);
    Post post{"<em>A & B</em> \"'", HtmlFragment{"<p><em>A &amp; B</em></p>"}};
    if (!matches_page(post, directory / "without-sidebar.html"))
        return 1;

    post.sidebar.shortcuts.links.push_back({"正文", "#article-body"});
    if (!matches_page(post, directory / "with-sidebar.html"))
        return 1;

    post.sidebar = {};
    post.terms.tags = {{"C++", "./cpp.html"}, {"<em>A & B</em>", "./tags.html?q=1&b=2"}, {"C++", "./cpp.html"}};
    if (!matches_page(post, directory / "with-tags.html"))
        return 1;

    // Direct render callers can bypass frontmatter validation. Attribute values must still be escaped.
    post.style = R"(ink" data-extra="<&>)";
    HtmlWriter out;
    render_post(out, post);
    if (!out.view().contains(R"(<article data-folio="article" data-style="ink&quot; data-extra=&quot;&lt;&amp;&gt;">)"))
    {
        std::cerr << "The article style was not escaped as one attribute\n";
        return 1;
    }
    return 0;
}
