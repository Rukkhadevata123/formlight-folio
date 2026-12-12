module formlight.folio.commands;
import formlight.folio.site_config;
import std;

namespace formlight::folio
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

std::string url_argument(std::string_view value)
{
    auto url = normalize_site_url(value);
    if (!url)
        throw std::invalid_argument(std::format("--url {}", url.error()));
    return std::move(*url);
}

std::string config_message(const SiteConfigError& error)
{
    const auto path = error.source_path.generic_u8string();
    return std::format("{}({},{}): {}", std::string(path.begin(), path.end()), error.line, error.column, error.message);
}

std::filesystem::path directory_argument(std::string_view value)
{
    if (value.starts_with('-') || value.find_first_not_of(" \t\r\n") == value.npos)
        throw std::invalid_argument("expected a directory name");
    return std::filesystem::path(std::u8string(value.begin(), value.end()));
}
}
