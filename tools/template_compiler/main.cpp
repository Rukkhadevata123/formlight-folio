import std;
import formlight.folio.template_compiler;

int main(int argc, char* argv[])
{
    if (argc != 3 && !(argc == 5 && std::string_view(argv[3]) == "--partial"))
    {
        std::cerr << "Usage: template_compiler <post-template> <output.cpp> [--partial <name>]\n";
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

        std::optional<std::string_view> partial_name;
        if (argc == 5)
            partial_name = argv[4];
        const auto code = formlight::folio::compile_post_template(source.view(), argv[1], partial_name);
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
