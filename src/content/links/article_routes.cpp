module formlight.folio.article_routes;
import formlight.folio.frontmatter;
import formlight.folio.output_path;
import std;

namespace formlight::folio
{
namespace
{
struct OutputOwner
{
    std::string source;
    std::string_view output;
};

using OutputOwners = std::map<std::filesystem::path, OutputOwner, OutputPathLess>;

std::expected<void, std::string> claim_output(OutputOwners& owners, OutputOwner claim)
{
    std::filesystem::path file(std::u8string(claim.output.begin(), claim.output.end()));
    file.make_preferred();
    const auto [owner, inserted] = owners.try_emplace(std::move(file), std::move(claim));
    if (!inserted)
        return std::unexpected(std::format("Output path '{}' from '{}' conflicts with '{}' from '{}'",
                                           claim.output, claim.source, owner->second.output, owner->second.source));
    return {};
}
}

std::expected<ArticleRoutes, std::string> make_article_routes(const ArticleFrontmatterByPath& pages, bool include_drafts,
                                                              const StaticFilePaths& static_files,
                                                              std::span<const std::string> generated_pages,
                                                              std::span<const std::string_view> theme_paths)
{
    ArticleRoutes routes;
    OutputOwners owners;
    for (const auto& [source, metadata] : pages)
    {
        routes.emplace(source, metadata.output_path);
        if (metadata.draft && !include_drafts)
            continue;

        if (auto result = claim_output(owners, {"content/" + source, metadata.output_path}); !result)
            return std::unexpected(std::move(result.error()));
    }

    for (const auto& path : static_files)
    {
        if (auto result = claim_output(owners, {"static/" + path, path}); !result)
            return std::unexpected(std::move(result.error()));
    }

    for (const auto& path : generated_pages)
        if (auto result = claim_output(owners, {"generated page " + path, path}); !result)
            return std::unexpected(std::move(result.error()));

    for (const auto path : theme_paths)
        if (auto result = claim_output(owners, {std::format("default theme {}", path), path}); !result)
            return std::unexpected(std::move(result.error()));

    for (const auto& [file, child] : owners)
    {
        for (auto dir = file.parent_path(); dir.has_relative_path(); dir = dir.parent_path())
        {
            const auto owner = owners.find(dir);
            if (owner != owners.end())
                return std::unexpected(std::format("Output path '{}' from '{}' is required as a directory by '{}' ({})",
                                                   owner->second.output, owner->second.source,
                                                   child.source, child.output));
        }
    }
    return routes;
}
}
