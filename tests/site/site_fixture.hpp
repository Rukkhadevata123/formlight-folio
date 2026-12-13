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

// Each scenario owns a fresh site. Tests with shared state or subprocesses manage their own lifetime.
inline int run_site_tests(std::initializer_list<void (*)(const fs::path&)> scenarios)
{
    try
    {
        for (const auto scenario : scenarios)
        {
            const TemporarySite site;
            scenario(site.path);
        }
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}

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

inline std::string read_bytes(const fs::path& path)
{
    std::ifstream input(path, std::ios::binary);
    require(input.is_open(), "expected a readable file");
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

} // namespace site_test
