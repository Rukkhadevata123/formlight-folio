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
    Arguments options(args);
    while (!options.empty())
    {
        const auto key = options.option();
        if (key == "--strict-links")
            command.strict_links = true;
        else if (key == "--site")
            command.directory = directory_argument(options.value(key));
        else if (key == "--url")
            command.options.url_override = url_argument(options.value(key));
        else
            throw std::invalid_argument(std::format("unknown build option: {}", key));
    }
    return command;
}

std::string describe(const SitePageError& error)
{
    if (const auto* source = std::get_if<FrontmatterError>(&error))
        return std::format("content/{}({},{}): {}", source->source_path, source->line, source->column, source->message);
    if (const auto* config = std::get_if<SiteConfigError>(&error))
        return config_message(*config);
    return std::get<std::string>(error);
}

SiteOutput prepare_build(const std::filesystem::path& directory, const SiteBuildOptions& options)
{
    auto site = build_site_output(directory, options);
    if (!site)
        throw std::runtime_error(describe(site.error()));
    return std::move(*site);
}

void publish_build(const SiteOutput& site, std::string_view output, bool strict)
{
    for (const auto& issue : site.pages.diagnostics)
        std::cerr << issue.format(strict) << '\n';
    if (strict && !site.pages.diagnostics.empty())
        throw std::runtime_error("strict link checking failed");

    const auto result = publish_site(site, site.site_root / output);
    if (!result)
        throw std::runtime_error(result.error());
}
}

void build_site(std::span<const std::string> args)
{
    const auto command = parse_build(args);
    const auto site = prepare_build(command.directory, command.options);
    publish_build(site, "public", command.strict_links || site.strict_links);
    std::println("Built {} page(s) in public/", site.pages.html_by_path.size());
}

void publish_drafts(const std::filesystem::path& directory, DevPages& next)
{
    auto site = prepare_build(directory, {.include_drafts = true});
    publish_build(site, dev_directory, false);
    next.html.swap(site.pages.html_by_path);
}
}
