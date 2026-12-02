import std;
import formlight.folio.site_config;

namespace
{
namespace fs = std::filesystem;
using formlight::folio::load_site_config;

struct ConfigDirectory
{
    fs::path path = fs::temp_directory_path() / std::format("formlight-site-config-{}", std::random_device{}());

    ConfigDirectory()
    {
        if (!fs::create_directory(path))
            throw std::runtime_error("test directory already exists");
    }

    ~ConfigDirectory()
    {
        std::error_code ec;
        fs::remove(path / "folio.toml", ec);
        fs::remove(path, ec);
    }
};

void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

void write_config(const fs::path& directory, std::string_view source)
{
    std::ofstream file;
    file.exceptions(std::ios::badbit | std::ios::failbit);
    file.open(directory / "folio.toml", std::ios::binary);
    file << source;
    file.close();
}

void check_defaults(const fs::path& directory)
{
    const auto config = load_site_config(directory);
    require(config && config->title == "Formlight Folio" && config->language == "zh-CN" && !config->url,
            "missing configuration values should select the site defaults");
}

void error_at(const fs::path& directory, std::string_view source, std::size_t line, std::size_t column,
              std::string_view detail)
{
    write_config(directory, source);
    const auto config = load_site_config(directory);
    require(!config, std::format("expected an error for [{}]", source));
    const auto& error = config.error();
    require(error.source_path == directory / "folio.toml" && error.line == line && error.column == column &&
            !error.message.empty() && error.message.contains(detail),
            std::format("for [{}] got {}:{}: {}", source, error.line, error.column, error.message));
}

void site_values(const fs::path& directory)
{
    check_defaults(directory);
    for (auto source : {"", "[author]\nname = 'Editor'", "[site]\n"})
    {
        write_config(directory, source);
        check_defaults(directory);
    }

    write_config(directory, "\xef\xbb\xbf[site]\r\ntitle = '\u3000\u65e5\u8bb0 '\r\nlanguage = ' en-GB\u00a0'\r\n"
                            "url = ' HTTPS://ExAmple.Org:443/old/../blog/%E7%AB%99 '\r\npage_size = 10\r\n");
    const auto config = load_site_config(directory);
    require(config.has_value(), "expected a valid site configuration");
    require(config->title == "\u65e5\u8bb0", "Unicode title trimming failed");
    require(config->language == "en-GB", "language trimming failed");
    require(config->url == "https://example.org/blog/%E7%AB%99/", "deployment URL lost its directory");

    for (const auto& [input, expected] : {std::pair{"http://example.org:8080", "http://example.org:8080/"},
                                         {"https://example.org/blog/", "https://example.org/blog/"}})
    {
        write_config(directory, std::format("[site]\nurl = '{}'", input));
        const auto partial = load_site_config(directory);
        require(partial && partial->url == expected && partial->language == "zh-CN" && partial->title == "Formlight Folio",
                std::format("unexpected configuration with only url = '{}'", input));
    }
}

void invalid_config(const fs::path& directory)
{
    error_at(directory, "site = false", 1, 8, "site must be a table");
    error_at(directory, "[site]\r\ntitle = '\u3000'", 2, 9, "site.title");
    error_at(directory, "\xef\xbb\xbfsite = { title = '\U0001f4d6', language = false }", 1, 35, "site.language");
    error_at(directory, "[site]\nurl = 3", 2, 7, "site.url");
    error_at(directory, "[site]\n titel = 'A'", 2, 2, "site.titel");
    error_at(directory, "sit = {}", 1, 1, "sit");
    error_at(directory, "[site]\nurl = ]", 2, 7, "");

    for (auto url : {"", "  ", "/blog", "//example.org/blog", "ftp://example.org", "https://a@example.org/",
                     "https://example.org/blog?x=1", "https://example.org/blog#top", "https://example.org:99999/"})
        error_at(directory, std::format("[site]\nurl = '{}'", url), 2, 7, "site.url");

    const auto path = directory / "folio.toml";
    fs::remove(path);
    fs::create_directory(path);
    const auto config = load_site_config(directory);
    require(!config && config.error().source_path == path, "unreadable configuration treated as missing");
}
} // namespace

int main()
{
    try
    {
        const ConfigDirectory directory;
        site_values(directory.path);
        invalid_config(directory.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
