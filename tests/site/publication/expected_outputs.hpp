#pragma once

import std;
import formlight.folio.theme_assets;

namespace site_test
{
inline std::vector<std::string> with_site_assets(std::vector<std::string> paths, std::string index = {})
{
    paths.emplace_back("search-index.json");
    if (!index.empty())
        paths.push_back(std::move(index));
    for (const auto& asset : formlight::folio::theme_assets())
        paths.emplace_back(asset.output_path);
    std::ranges::sort(paths);
    return paths;
}
}
