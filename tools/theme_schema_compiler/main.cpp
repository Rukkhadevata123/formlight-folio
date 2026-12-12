import std;
import formlight.folio.theme_schema;
import formlight.folio.palettes;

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

void write_outputs(const fs::path& directory, const formlight::folio::schema::Schema& schema)
{
    const auto generated = formlight::folio::schema::generate(schema);
    const auto reference = formlight::folio::schema::reference(schema);
    const auto palettes = formlight::folio::palette_css(formlight::folio::builtin_palettes());
    if (!palettes)
        throw std::runtime_error(palettes.error());
    fs::create_directories(directory);
    const auto write = [&](const char* name, const std::string& bytes) {
        std::ofstream file(directory / name, std::ios::binary);
        file << bytes;
        file.close();
        if (!file)
            throw std::runtime_error(std::format("cannot write {}", name));
    };
    write("theme_options.generated.cppm", generated.options);
    write("theme_reader.generated.cpp", generated.reader);
    write("theme_css.generated.cpp", generated.css);
    write("theme_defaults.css.inc", generated.defaults);
    write("theme_palettes.css.inc", *palettes);
    write("theme_reference.generated.md", reference.markdown);
    write("theme_example.generated.toml", reference.example);
    write("theme.schema.json", reference.json_schema);
}
}

#ifdef _WIN32
int wmain(int argc, wchar_t* argv[])
#else
int main(int argc, char* argv[])
#endif
{
    using namespace formlight::folio;
    const auto mode = argc > 1 ? fs::path(argv[1]).u8string() : std::u8string{};
    const bool inspect = argc == 3 && (mode == u8"--check" || mode == u8"--dump");
    const bool generate = argc == 4 && mode == u8"--generate";
    if (!inspect && !generate)
    {
        std::cerr << "Usage: theme_schema_compiler (--check | --dump) <schema.toml>\n"
                     "       theme_schema_compiler --generate <schema.toml> <output-directory>\n";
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
        else if (generate)
            write_outputs(argv[3], *result);
    }
    catch (const std::exception& error)
    {
        std::cerr << path << ": " << error.what() << '\n';
        return 1;
    }
}
