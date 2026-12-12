export module formlight.folio.palette_toml;
import formlight.folio.config_file;
import formlight.folio.config_error;
import formlight.folio.palettes;
import std;

namespace formlight::folio
{
export std::expected<std::vector<Palette>, SiteConfigError>
read_palettes(const ConfigFile& file, std::string_view default_id);
}
