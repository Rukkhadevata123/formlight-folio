#pragma once

import std;
import formlight.folio.site_config;

namespace config_test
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

    ConfigDirectory(const ConfigDirectory&) = delete;
    ConfigDirectory& operator=(const ConfigDirectory&) = delete;

    ~ConfigDirectory()
    {
        std::error_code ec;
        fs::remove(path / "folio.toml", ec);
        fs::remove(path / "theme.toml", ec);
        fs::remove(path, ec);
    }
};

inline void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

inline void write_config(const fs::path& directory, std::string_view source, const char* filename = "folio.toml")
{
    std::ofstream file;
    file.exceptions(std::ios::badbit | std::ios::failbit);
    file.open(directory / filename, std::ios::binary);
    file << source;
    file.close();
}

inline void error_at(const fs::path& directory, std::string_view source, std::size_t line, std::size_t column,
                     std::string_view detail, const char* filename = "folio.toml")
{
    write_config(directory, source, filename);
    const auto config = load_site_config(directory);
    require(!config, std::format("expected an error for [{}]", source));
    const auto& error = config.error();
    require(error.source_path == directory / filename && error.line == line && error.column == column &&
            !error.message.empty() && error.message.contains(detail),
            std::format("for [{}] got {}:{}: {}", source, error.line, error.column, error.message));
}
} // namespace config_test
