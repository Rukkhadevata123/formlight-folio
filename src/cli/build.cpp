module formlight.folio.commands;
import formlight.folio.publication;
import std;

namespace formlight::folio
{
namespace
{
struct BuildCommand
{
    std::filesystem::path directory = ".";
    SiteBuildOptions options;
    bool strict_links = false;
};

BuildCommand parse_build(std::span<const std::string> args)
{
    BuildCommand command;
    std::set<std::string_view> seen;
    for (std::size_t i = 0; i < args.size(); ++i)
    {
        const auto& key = args[i];
        if (!seen.insert(key).second)
            throw std::invalid_argument("duplicate build option: " + key);
        if (key == "--strict-links")
        {
            command.strict_links = true;
            continue;
        }
        if (key != "--site" && key != "--url")
            throw std::invalid_argument("unknown build option: " + key);
        if (++i == args.size() || args[i].empty() || args[i].starts_with('-'))
            throw std::invalid_argument("missing value for " + key);
        if (key == "--site")
            command.directory = directory_argument(args[i]);
        else
        {
            auto url = normalize_site_url(args[i]);
            if (!url)
                throw std::invalid_argument(std::format("--url {}", url.error()));
            command.options.url_override = std::move(*url);
        }
    }
    return command;
}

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

void build_site(std::span<const std::string> args)
{
    const auto command = parse_build(args);
    const auto site = build_site_output(command.directory, command.options);
    if (!site)
        throw std::runtime_error(describe(site.error()));
    const bool strict = command.strict_links || site->strict_links;
    for (const auto& issue : site->pages.diagnostics)
        std::cerr << issue.format(strict) << '\n';
    if (strict && !site->pages.diagnostics.empty())
        throw std::runtime_error("strict link checking failed");

    const auto result = publish_site(*site, site->site_root / "public");
    if (!result)
        throw std::runtime_error(result.error());
    std::cout << std::format("Built {} page(s) in public/\n", site->pages.html_by_path.size());
}
}
