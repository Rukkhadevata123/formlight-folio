import std;
import formlight.folio.post;

int main(int argc, char* argv[])
{
    using namespace formlight::folio;
    if (argc != 2)
        return 1;
    std::ifstream input(argv[1], std::ios::binary);
    std::ostringstream source;
    source << input.rdbuf();
    std::string expected = std::move(source).str();
    constexpr std::string_view title_field = "@(post.title)";
    constexpr std::string_view body_field = "@raw(post.html_content)";
    const auto title = expected.find(title_field);
    const auto body = expected.find(body_field);
    if (title == std::string::npos || body == std::string::npos || title >= body)
    {
        std::cerr << "Expected a title followed by a body in " << argv[1] << '\n';
        return 1;
    }
    constexpr std::string_view markup = "<p><em>A &amp; B</em></p>";
    expected.replace(body, body_field.size(), markup);
    expected.replace(title, title_field.size(), "&lt;em&gt;A &amp; B&lt;/em&gt; &quot;&#39;");

    const Post post{"<em>A & B</em> \"'", HtmlFragment{std::string(markup)}};
    HtmlWriter out;
    render_post(out, post);
    if (out.view() != expected)
    {
        std::cerr << "Unexpected rendered article:\n" << out.view();
        return 1;
    }
}
