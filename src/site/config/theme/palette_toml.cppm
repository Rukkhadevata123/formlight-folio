export module formlight.folio.palette_toml;
import formlight.folio.config_file;
import formlight.folio.config_error;
import formlight.folio.palettes;
import std;

namespace formlight::folio
{
export std::expected<void, SiteConfigError> read_palettes(const ConfigFile& file, std::vector<Palette>& palettes);
}
