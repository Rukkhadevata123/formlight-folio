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

void build_and_publish(const BuildCommand& command, LivePages* live = nullptr)
{
    auto site = build_site_output(command.directory, command.options);
    if (!site)
        throw std::runtime_error(describe(site.error()));
    const bool strict = !live && (command.strict_links || site->strict_links);
    for (const auto& issue : site->pages.diagnostics)
        std::cerr << issue.format(strict) << '\n';
    if (strict && !site->pages.diagnostics.empty())
        throw std::runtime_error("strict link checking failed");

    const auto* output = live ? dev_directory : "public";
    auto next = live ? std::make_shared<DevPages>() : nullptr;
    const auto result = publish_site(*site, site->site_root / output);
    if (!result)
        throw std::runtime_error(result.error());
    const auto count = site->pages.html_by_path.size();
    if (live)
    {
        // A browser reconnecting after a server restart must also see a new revision.
        const auto previous = live->load();
        next->revision = previous ? previous->revision + 1 :
            static_cast<std::uint64_t>(std::chrono::system_clock::now().time_since_epoch().count());
        next->html.swap(site->pages.html_by_path);
        live->store(std::move(next));
    }
    std::println("Built {} page(s) in {}/", count, output);
}
}

void build_site(std::span<const std::string> args)
{
    build_and_publish(parse_build(args));
}

void build_dev(const std::filesystem::path& site, LivePages& live)
{
    BuildCommand command;
    command.directory = site;
    command.options.include_drafts = true;
    build_and_publish(command, &live);
}
}
