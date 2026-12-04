#pragma once

import std;

namespace site_test
{
namespace fs = std::filesystem;

struct TemporarySite
{
    fs::path path = fs::temp_directory_path() / std::format("formlight-site-{}", std::random_device{}());

    TemporarySite()
    {
        if (!fs::create_directory(path))
            throw std::runtime_error("test directory already exists");
    }

    TemporarySite(const TemporarySite&) = delete;
    TemporarySite& operator=(const TemporarySite&) = delete;

    ~TemporarySite()
    {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
};

inline void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

inline void write_file(const fs::path& path, std::string_view source)
{
    std::ofstream file;
    file.exceptions(std::ios::badbit | std::ios::failbit);
    file.open(path, std::ios::binary);
    file << source;
    file.close();
}

} // namespace site_test
