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
    constexpr std::string_view field = "@(post.title)";
    const auto position = expected.find(field);
    if (position == std::string::npos)
    {
        std::cerr << "Missing title interpolation in " << argv[1] << '\n';
        return 1;
    }
    expected.replace(position, field.size(), "A &amp; B &lt;&quot;&#39;C&#39;&gt;");

    HtmlWriter out;
    render_post(out, Post{"A & B <\"'C'>"});
    if (out.view() != expected)
    {
        std::cerr << "Unexpected rendered article:\n" << out.view();
        return 1;
    }
}
