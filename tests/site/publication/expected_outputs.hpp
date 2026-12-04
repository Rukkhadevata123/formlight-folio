#pragma once

import std;
import formlight.folio.theme_assets;

namespace site_test
{
inline std::vector<std::string> with_theme(std::vector<std::string> paths)
{
    for (const auto& asset : formlight::folio::theme_assets())
        paths.emplace_back(asset.output_path);
    std::ranges::sort(paths);
    return paths;
}
}
