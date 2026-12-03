module;
#include <toml++/toml.hpp>

module formlight.folio.license_toml;
import formlight.folio.license;
import formlight.folio.content_urls;
import formlight.folio.toml_values;
import std;

namespace formlight::folio
{
std::expected<License, LicenseFieldError> read_license(const toml::node& node)
{
    const auto* table = node.as_table();
    if (!table)
        return std::unexpected(LicenseFieldError{node.source().begin, "license must be a table"});

    if (const auto* enabled = table->get("enabled"))
    {
        const auto* flag = enabled->as_boolean();
        if (!flag)
            return std::unexpected(LicenseFieldError{enabled->source().begin, "license.enabled must be a boolean"});
        if (!flag->get())
            return HiddenLicense{};
    }

    const auto* name = table->get("name");
    const auto text = name ? trimmed_toml_string(*name) : std::nullopt;
    if (!text || text->empty())
    {
        const auto position = name ? name->source().begin : node.source().begin;
        return std::unexpected(LicenseFieldError{position, "license.name must be a nonempty string"});
    }

    NamedLicense license{std::string(*text), std::nullopt};
    if (const auto* url = table->get("url"))
    {
        const auto link = trimmed_toml_string(*url);
        if (!link)
            return std::unexpected(LicenseFieldError{url->source().begin, "license.url must be a string"});
        license.url = normalize_http_url(*link);
        if (!license.url)
            return std::unexpected(LicenseFieldError{url->source().begin,
                                                     "license.url must be an absolute HTTP(S) URL without credentials"});
    }
    return license;
}
} // namespace formlight::folio
