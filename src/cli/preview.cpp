module formlight.folio.commands;
import std;

namespace formlight::folio
{
namespace
{
std::uint16_t port_argument(std::string_view text)
{
    std::uint16_t port{};
    const auto* end = text.data() + text.size();
    const auto [next, error] = std::from_chars(text.data(), end, port);
    if (error != std::errc{} || next != end || port == 0)
        throw std::invalid_argument("--port must be an integer between 1 and 65535");
    return port;
}
}

void preview_site(std::span<const std::string> args)
{
    std::filesystem::path site = ".";
    std::filesystem::path directory = "public";
    std::optional<std::uint16_t> port;
    std::optional<std::string> url;
    Arguments options(args);
    while (!options.empty())
    {
        const auto key = options.option();
        if (key == "--site")
            site = directory_argument(options.value(key));
        else if (key == "--directory")
            directory = directory_argument(options.value(key));
        else if (key == "--port")
            port = port_argument(options.value(key));
        else if (key == "--url")
            url = url_argument(options.value(key));
        else
            throw std::invalid_argument(std::format("unknown preview option: {}", key));
    }

    const auto config = load_site_config(site);
    if (!config)
        throw std::runtime_error(config_message(config.error()));
    const auto& base = url ? url : config->url;
    serve_directory(site / directory, base ? site_url_path(*base) : "/", port.value_or(config->port));
}
}
