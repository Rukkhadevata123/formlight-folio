module;
#include <nlohmann/json.hpp>

module formlight.folio.tests.manifest_json;
import std;

namespace site_test
{
// Check the on-disk format independently of the production manifest reader.
std::vector<std::string> manifest_paths(std::string_view bytes)
{
    return nlohmann::json::parse(bytes).get<std::vector<std::string>>();
}

std::string manifest_json(std::initializer_list<std::string_view> paths)
{
    return nlohmann::json(paths).dump();
}

std::string journal_staging(std::string_view bytes)
{
    return nlohmann::json::parse(bytes).at("staging").get<std::string>();
}

std::string journal_with_staging(std::string_view staging)
{
    return nlohmann::json{{"staging", staging}, {"additions", nlohmann::json::object()}}.dump();
}
}
