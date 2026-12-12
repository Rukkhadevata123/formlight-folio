export module formlight.folio.tests.manifest_json;

import std;

namespace site_test
{
export std::vector<std::string> manifest_paths(std::string_view bytes);
export std::string manifest_json(std::initializer_list<std::string_view> paths);
export std::string journal_staging(std::string_view bytes);
export std::string journal_with_staging(std::string_view staging);
}
