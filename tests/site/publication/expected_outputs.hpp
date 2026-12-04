#pragma once

import std;
import formlight.folio.theme_assets;

namespace site_test
{
inline std::vector<std::string> with_theme(std::vector<std::string> paths)
{
    for (const auto& sheet : formlight::folio::theme_stylesheets())
        paths.emplace_back(sheet.output_path);
    std::ranges::sort(paths);
    return paths;
}
}
