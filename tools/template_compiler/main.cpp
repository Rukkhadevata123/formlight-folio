import std;
import formlight.folio.template_compiler;

int main(int argc, char* argv[])
{
    using namespace formlight::folio;
    PostTemplate target = PostPage{};
    if (argc == 4 && std::string_view(argv[3]) == "--layout")
        target = PostLayout{};
    else if ((argc == 5 || argc == 6) && std::string_view(argv[3]) == "--partial")
        target = PostPartial{argv[4], argc == 6 ? argv[5] : "Post"};
    else if (argc != 3)
    {
        std::cerr << "Usage: template_compiler <post-template> <output.cpp> [--layout | --partial <name> [model]]\n";
        return 2;
    }

    try
    {
        std::ifstream input(argv[1], std::ios::binary);
        if (!input)
            throw std::runtime_error(std::format("cannot open template: {}", argv[1]));
        std::ostringstream source;
        source << input.rdbuf();
        if (input.bad() || source.bad())
            throw std::runtime_error(std::format("cannot read template: {}", argv[1]));

        const auto code = compile_post_template(source.view(), argv[1], target);
        std::ofstream output;
        output.exceptions(std::ios::failbit | std::ios::badbit);
        output.open(argv[2], std::ios::binary);
        output << code;
        output.close();
    }
    catch (const std::exception& error)
    {
        std::cerr << "template_compiler: " << error.what() << '\n';
        return 1;
    }
}
