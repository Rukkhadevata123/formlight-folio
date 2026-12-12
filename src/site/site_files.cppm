export module formlight.folio.site_files;

import formlight.folio.article_routes;
import formlight.folio.site_assets;
import formlight.folio.site_config;
import std;

namespace formlight::folio
{
export std::string utf8_path(const std::filesystem::path& path);
export std::expected<std::string, std::string> read_file_bytes(const std::filesystem::path& path);
export std::string_view find_static_file(const StaticFilePaths& files, std::string_view filename);

export struct StaticAssets
{
    StaticFilePaths to_copy;
    std::vector<SiteAsset> linked;
    std::map<std::string, std::string> pack_files;
};

// Reserve every original name, including files already snapshotted in memory.
export std::expected<StaticAssets, std::string> load_static_assets(const std::filesystem::path& root,
                                                                  const SiteConfig& config, StaticFilePaths& reserved);
}
