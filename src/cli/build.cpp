module formlight.folio.commands;
import formlight.folio.publication;
import std;

namespace formlight::folio
{
namespace
{
std::string describe(const SitePageError& error)
{
    if (const auto* source = std::get_if<FrontmatterError>(&error))
        return std::format("content/{}({},{}): {}", source->source_path, source->line, source->column, source->message);
    if (const auto* config = std::get_if<SiteConfigError>(&error))
    {
        const auto path = config->source_path.generic_u8string();
        return std::format("{}({},{}): {}", std::string(path.begin(), path.end()), config->line, config->column, config->message);
    }
    return std::get<std::string>(error);
}
}

void build_site(const std::filesystem::path& directory)
{
    const auto site = build_site_output(directory);
    if (!site)
        throw std::runtime_error(describe(site.error()));
    for (const auto& issue : site->pages.diagnostics)
        std::cerr << issue.format() << '\n';
    if (site->strict_links && !site->pages.diagnostics.empty())
        throw std::runtime_error("strict link checking failed");

    const auto result = publish_site(*site, site->site_root / "public");
    if (!result)
        throw std::runtime_error(result.error());
    std::cout << std::format("Built {} page(s) in public/\n", site->pages.html_by_path.size());
}
}
