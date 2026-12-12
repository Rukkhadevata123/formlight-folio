module;
#include <toml++/toml.hpp>

export module formlight.folio.navigation_toml;
import formlight.folio.config_file;
import formlight.folio.config_error;
import formlight.folio.navigation;
import std;

namespace formlight::folio
{
export std::expected<NavigationItem, SiteConfigError>
read_navigation_item(const ConfigFile& file, const toml::node& node, std::string_view field, NavigationItem item = {});

export std::expected<std::vector<NavigationItem>, SiteConfigError>
read_navigation(const ConfigFile& file, const toml::node& node, std::string_view field);
} // namespace formlight::folio
