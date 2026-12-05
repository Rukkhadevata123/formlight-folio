#pragma once

#include <sha256.h>
#include "../site_fixture.hpp"

namespace site_test
{
inline std::string published_index(const fs::path& output)
{
    const auto bytes = read_bytes(output / "search-index.json");
    auto name = std::format("search-index.{}.json", SHA256{}(bytes).substr(0, 16));
    require(read_bytes(output / name) == bytes, "search index differs from its fingerprinted copy");
    return name;
}
}
