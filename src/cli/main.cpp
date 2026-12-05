import std;
import formlight.folio.commands;

namespace
{
namespace fs = std::filesystem;

constexpr std::string_view usage =
    "Formlight Folio\n"
    "  folio new <directory>       Create a site in a new or empty directory.\n"
    "  folio build [--site DIR]    Publish to public/ in DIR or the current directory.\n"
    "  folio --help                Show this help.\n"
    "  folio --version             Show the version.\n";

fs::path directory(std::string_view value)
{
    if (value.starts_with('-') || value.find_first_not_of(" \t\r\n") == value.npos)
        throw std::invalid_argument("expected a directory name");
    return fs::path(std::u8string(value.begin(), value.end()));
}

void run(std::span<const std::string> args)
{
    if (args.empty() || (args.size() == 1 && (args.front() == "--help" || args.front() == "-h")))
        std::cout << usage;
    else if (args.size() == 1 && args.front() == "--version")
        std::cout << "Formlight Folio " FOLIO_VERSION "\n";
    else if (args.size() == 2 && args.front() == "new")
        formlight::folio::create_site(directory(args[1]));
    else if (args.size() == 1 && args.front() == "build")
        formlight::folio::build_site(fs::current_path());
    else if (args.size() == 3 && args.front() == "build" && args[1] == "--site")
        formlight::folio::build_site(directory(args[2]));
    else
        throw std::invalid_argument("invalid command or arguments");
}
}

#ifdef _WIN32
int wmain(int argc, wchar_t* argv[])
#else
int main(int argc, char* argv[])
#endif
{
    try
    {
        std::vector<std::string> args;
        for (int i = 1; i < argc; ++i)
        {
            const auto bytes = fs::path(argv[i]).u8string();
            args.emplace_back(bytes.begin(), bytes.end());
        }
        run(args);
        return 0;
    }
    catch (const std::invalid_argument& error)
    {
        std::cerr << "folio: " << error.what() << '\n' << usage;
        return 2;
    }
    catch (const std::exception& error)
    {
        std::cerr << "folio: " << error.what() << '\n';
        return 1;
    }
}
