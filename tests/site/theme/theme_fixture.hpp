#pragma once

#include "../config_fixture.hpp"
import formlight.folio.site_pages;

namespace site_test
{
inline formlight::folio::SitePages render_theme(const fs::path& root, std::string_view theme,
                                               std::span<const formlight::folio::ArticleSource> sources)
{
    write_config(root, theme, "theme.toml");
    const auto site = load_site_config(root);
    if (!site)
    {
        const auto& error = site.error();
        throw std::runtime_error(std::format("{}({},{}) {} in [{}]", error.source_path.filename().string(),
                                            error.line, error.column, error.message, theme));
    }
    auto pages = formlight::folio::build_site_pages(sources, {}, *site);
    require(pages && pages->diagnostics.empty(), std::format("could not build pages for theme [{}]", theme));
    return std::move(*pages);
}
} // namespace site_test
