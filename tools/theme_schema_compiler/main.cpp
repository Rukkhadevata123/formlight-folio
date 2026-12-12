import std;
import formlight.folio.theme_schema;

namespace
{
namespace fs = std::filesystem;

std::string read_source(const fs::path& file)
{
    std::error_code ec;
    if (!fs::is_regular_file(file, ec))
        throw std::runtime_error("expected a regular schema file");
    std::ifstream input(file, std::ios::binary);
    if (!input)
        throw std::runtime_error("cannot open schema");
    std::string source;
    std::array<char, 8192> buffer{};
    do
    {
        input.read(buffer.data(), buffer.size());
        source.append(buffer.data(), static_cast<std::size_t>(input.gcount()));
    } while (input);
    if (input.bad() || !input.eof())
        throw std::runtime_error("cannot read schema");
    return source;
}
}

#ifdef _WIN32
int wmain(int argc, wchar_t* argv[])
#else
int main(int argc, char* argv[])
#endif
{
    using namespace formlight::folio;
    const auto mode = argc == 3 ? fs::path(argv[1]).u8string() : std::u8string{};
    if (mode != u8"--check" && mode != u8"--dump")
    {
        std::cerr << "Usage: theme_schema_compiler (--check | --dump) <schema.toml>\n";
        return 2;
    }

    const fs::path file(argv[2]);
    const auto bytes = file.u8string();
    const std::string path(bytes.begin(), bytes.end());
    try
    {
        const auto result = schema::parse(read_source(file));
        if (!result)
        {
            const auto& [position, field, message] = result.error();
            std::cerr << std::format("{}:{}:{}: {}: {}\n", path, position.line, position.column, field, message);
            return 1;
        }
        if (mode == u8"--dump")
        {
            std::cout.exceptions(std::ios::failbit | std::ios::badbit);
            std::cout << schema::dump(*result) << std::flush;
        }
    }
    catch (const std::exception& error)
    {
        std::cerr << path << ": " << error.what() << '\n';
        return 1;
    }
}
