module;
#include <toml++/toml.hpp>

export module formlight.folio.toml_values;
import formlight.folio.source_text;
import std;

namespace formlight::folio
{
// The view borrows the node's string. An empty string is distinct from a non-string node.
export std::optional<std::string_view> trimmed_toml_string(const toml::node& node)
{
    const auto* value = node.as_string();
    if (!value)
        return std::nullopt;
    return trim_unicode_space(value->get());
}
} // namespace formlight::folio
