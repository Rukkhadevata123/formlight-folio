#pragma once

import std;
import formlight.folio.theme_assets;
import formlight.folio.site_pages;

namespace site_test
{
inline std::string expected_index(const std::filesystem::path& root)
{
    const auto pages = formlight::folio::build_site_pages_from_site(root);
    if (!pages)
        throw std::runtime_error("could not build expected search index");
    return pages->search_index.path;
}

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
