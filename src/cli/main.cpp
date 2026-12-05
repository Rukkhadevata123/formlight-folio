import std;
import formlight.folio.commands;

namespace
{
namespace fs = std::filesystem;

constexpr std::string_view usage =
    "Formlight Folio\n"
    "  folio new <directory>       Create a site in a new or empty directory.\n"
    "  folio build [--site DIR] [--url URL] [--strict-links]\n"
    "      Publish to public/ in DIR or the current directory.\n"
    "      --url URL          Override the site URL for this build.\n"
    "      --strict-links     Stop before publication if any local link is broken.\n"
    "  folio preview [--site DIR] [--directory DIR] [--port PORT] [--url URL]\n"
    "      Serve existing output on 127.0.0.1. Defaults to public/ under the site.\n"
    "      --port PORT        Override the configured port (default 8080).\n"
    "      --url URL          Use the deployment path of this URL.\n"
    "  folio dev [--site DIR] [--port PORT]\n"
    "      Build with drafts in .folio/dev/ and reload browsers after successful rebuilds.\n"
    "  folio --help                Show this help.\n"
    "  folio --version             Show the version.\n";

void run(std::span<const std::string> args)
{
    using namespace formlight::folio;
    if (args.empty() || (args.size() == 1 && (args.front() == "--help" || args.front() == "-h")))
        std::print("{}", usage);
    else if (args.size() == 1 && args.front() == "--version")
        std::println("Formlight Folio {}", FOLIO_VERSION);
    else if (args.size() == 2 && args.front() == "new")
        create_site(directory_argument(args[1]));
    else if (args.front() == "build")
        build_site(args.subspan(1));
    else if (args.front() == "preview")
        preview_site(args.subspan(1));
    else if (args.front() == "dev")
        dev_site(args.subspan(1));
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
