#pragma once

#include "site_fixture.hpp"

import formlight.folio.site_config;

namespace site_test
{
using formlight::folio::load_site_config;

inline void write_config(const fs::path& directory, std::string_view source, const char* filename = "folio.toml")
{
    write_file(directory / filename, source);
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
} // namespace site_test
