module;
#include <toml++/toml.hpp>

module formlight.folio.config_file;
import formlight.folio.config_error;
import formlight.folio.source_text;
import formlight.folio.file_io;
import std;

namespace formlight::folio
{
std::unexpected<SiteConfigError> ConfigFile::error_at(toml::source_position pos, std::string_view message) const
{
    return std::unexpected(SiteConfigError{path, pos.line, utf16_column(source, pos.line, pos.column), std::string(message)});
}

std::expected<ConfigFile, SiteConfigError> read_config_file(const std::filesystem::path& path, ConfigSource source)
{
    ConfigFile config{path, {}, {}};
    std::error_code ec;
    const bool pack = source == ConfigSource::required_pack_file;
    const auto status = pack ? std::filesystem::symlink_status(path, ec) : std::filesystem::status(path, ec);
    if (!pack && status.type() == std::filesystem::file_type::not_found && (!ec || ec == std::errc::no_such_file_or_directory))
        return config;
    if (ec)
        return std::unexpected(SiteConfigError{path, 1, 1, ec.message()});
    if (!std::filesystem::is_regular_file(status))
        return std::unexpected(SiteConfigError{path, 1, 1, pack ? "expected a regular theme.toml without links"
                                                                : "expected a regular configuration file"});

    auto bytes = read_binary_file(path);
    if (!bytes)
    {
        const auto message = bytes.error() == FileReadError::open
            ? "could not open configuration file" : "could not read configuration file";
        return std::unexpected(SiteConfigError{path, 1, 1, message});
    }
    config.source = std::move(*bytes);
    if (config.source.starts_with("\xef\xbb\xbf"))
        config.source.erase(0, 3);
    try
    {
        config.root = toml::parse(config.source);
    }
    catch (const toml::parse_error& error)
    {
        return config.error_at(error.source().begin, error.description());
    }
    return config;
}
} // namespace formlight::folio
