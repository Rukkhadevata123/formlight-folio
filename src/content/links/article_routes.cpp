module;
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

module formlight.folio.article_routes;
import formlight.folio.frontmatter;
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

#ifdef _WIN32
struct OutputPathLess
{
    bool operator()(const std::filesystem::path& left, const std::filesystem::path& right) const
    {
        return CompareStringOrdinal(left.c_str(), -1, right.c_str(), -1, TRUE) == CSTR_LESS_THAN;
    }
};
#else
using OutputPathLess = std::less<>;
#endif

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
                                                              const StaticFilePaths& static_files)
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
