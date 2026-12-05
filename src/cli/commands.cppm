export module formlight.folio.commands;
import std;

namespace formlight::folio
{
export void create_site(const std::filesystem::path& directory);
export void build_site(const std::filesystem::path& directory);
}
