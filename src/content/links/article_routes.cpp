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
    std::string_view source;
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
}

std::expected<ArticleRoutes, std::string> make_article_routes(const ArticleFrontmatterByPath& pages, bool include_drafts)
{
    ArticleRoutes routes;
    std::map<std::filesystem::path, OutputOwner, OutputPathLess> owners;
    for (const auto& [source, metadata] : pages)
    {
        routes.emplace(source, metadata.output_path);
        if (metadata.draft && !include_drafts)
            continue;

        const auto& output = metadata.output_path;
        std::filesystem::path file(std::u8string(output.begin(), output.end()));
        file.make_preferred();
        const auto [owner, inserted] = owners.emplace(std::move(file), OutputOwner{source, output});
        if (!inserted)
            return std::unexpected(std::format("Output path '{}' from '{}' is already used by '{}' ({})",
                                               output, source, owner->second.source, owner->second.output));
    }

    for (const auto& [file, page] : owners)
    {
        for (auto dir = file.parent_path(); dir.has_relative_path(); dir = dir.parent_path())
        {
            const auto owner = owners.find(dir);
            if (owner != owners.end())
                return std::unexpected(std::format("Output path '{}' from '{}' is required as a directory by '{}' ({})",
                                                   owner->second.output, owner->second.source,
                                                   page.source, page.output));
        }
    }
    return routes;
}
}
