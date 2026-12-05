export module formlight.folio.commands;
import std;

namespace formlight::folio
{
export void create_site(const std::filesystem::path& directory);
export void build_site(std::span<const std::string> args);

export std::filesystem::path directory_argument(std::string_view value)
{
    if (value.starts_with('-') || value.find_first_not_of(" \t\r\n") == value.npos)
        throw std::invalid_argument("expected a directory name");
    return std::filesystem::path(std::u8string(value.begin(), value.end()));
}
}
