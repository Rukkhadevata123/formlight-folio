module;
#include "md4c.h"

module formlight.folio.link_diagnostics;
import formlight.folio.article_links;
import formlight.folio.content_urls;
import std;

namespace formlight::folio
{
namespace
{
bool equal_ignoring_case(std::string_view left, std::string_view right)
{
    if (!std::in_range<MD_SIZE>(left.size()) || !std::in_range<MD_SIZE>(right.size()))
        return false;
    return md_equal_caseless(left.data(), static_cast<MD_SIZE>(left.size()),
                             right.data(), static_cast<MD_SIZE>(right.size())) != 0;
}

// Successful views borrow the path stored in the published file set.
std::expected<std::string_view, UnpublishedTarget> find_published_file(const TargetIndex& files, std::string path)
{
    if (const auto file = files.find(path); file != files.end())
        return file->first;

    auto index = path;
    if (!index.empty() && !index.ends_with('/'))
        index += '/';
    index += "index.html";
    if (const auto file = files.find(index); file != files.end())
        return file->first;

    UnpublishedTarget issue{std::move(path), {}};
    for (const auto& file : std::views::keys(files))
        if (equal_ignoring_case(file, issue.output_path) || equal_ignoring_case(file, index))
            issue.published_spellings.push_back(file);
    return std::unexpected(std::move(issue));
}

std::optional<MissingAnchor> missing_anchor(const TargetIndex& pages, std::string_view page,
                                            const MarkdownReference& reference)
{
    const auto hash = reference.target.find('#');
    if (reference.kind != ReferenceKind::link || hash == std::string::npos)
        return std::nullopt;
    const auto entry = pages.find(page);
    if (entry == pages.end() || !entry->second)
        return std::nullopt;

    auto fragment = std::string_view(reference.target).substr(hash + 1);
    // Browsers handle a text directive separately from the element ID.
    fragment = fragment.substr(0, fragment.find(":~:"));
    if (fragment.empty())
        return std::nullopt;
    auto id = percent_decode(fragment).value(); // The caller validated the URL suffix.
    if (entry->second->contains(id) || equal_ignoring_case(id, "top"))
        return std::nullopt;
    return MissingAnchor{std::string(page), std::move(id)};
}

// Encoded URL paths for resolving references that the Markdown renderer leaves unchanged.
struct PageLocation
{
    std::string_view source;
    std::string_view output;
    std::string_view deployment;
    std::string mount;
    std::string directory;

    PageLocation(std::string_view source_path, std::string_view output_path, std::string_view deployment_path)
        : source(source_path), output(output_path), deployment(deployment_path)
    {
        append_url_path(mount, deployment);
        directory = mount;
        append_url_path(directory, output.substr(0, output.find_last_of('/') + 1));
    }

    std::expected<std::string, LinkTargetIssue> resolve_local_path(std::string_view path) const
    {
        auto host = local_host_path(path, directory);
        if (!host)
            return std::unexpected(InvalidLocalUrl{std::string(host.error())});
        if (*host == std::string_view(mount).substr(0, mount.size() - 1))
            return std::string{}; // The bare mount URL serves the site index.
        if (host->starts_with(mount))
            return decode_url_path(std::string_view(*host).substr(mount.size())).value();
        return std::unexpected(OutsideDeployment{std::move(*host), std::string(deployment)});
    }
};

std::optional<LinkTargetIssue> check_reference(const ArticleRoutes& routes, const TargetIndex& files,
                                               const PageLocation& page, const MarkdownReference& reference)
{
    const std::string_view target = reference.target;
    const auto path = target.substr(0, target.find_first_of("?#"));
    if (is_external_url(path))
        return std::nullopt;
    if (!valid_percent_escapes(target.substr(path.size())))
        return InvalidLocalUrl{"contains a malformed percent escape"};
    if (path.empty())
        return missing_anchor(files, page.output, reference);

    auto output = resolve_article_link(routes, page.source, reference).output_path;
    if (!output)
    {
        auto local = page.resolve_local_path(path);
        if (!local)
            return std::move(local.error());
        output = std::move(*local);
    }
    auto file = find_published_file(files, std::move(*output));
    if (!file)
        return std::move(file.error());
    return missing_anchor(files, *file, reference);
}
} // namespace

void PublishedTargets::add_file(std::string path)
{
    files_.try_emplace(std::move(path));
}

void PublishedTargets::add_page(std::string path, std::string_view rendered_html)
{
    files_.insert_or_assign(std::move(path), read_html_anchors(rendered_html));
}

std::string LinkTargetDiagnostic::format() const
{
    const auto kind = reference.kind == ReferenceKind::image ? "image" : "link";
    auto message = std::format("{}({},{}): warning: {} target '{}' ", source_path, reference.line,
                               reference.column, kind, reference.target);
    if (const auto* invalid = std::get_if<InvalidLocalUrl>(&target))
        return message + invalid->reason;
    if (const auto* outside = std::get_if<OutsideDeployment>(&target))
        return message + std::format("resolves to '{}' outside deployment path '{}'",
                                     outside->host_path, outside->deployment_path);

    if (const auto* anchor = std::get_if<MissingAnchor>(&target))
        return message + std::format("has no matching anchor in '{}'", anchor->output_path);

    const auto& [output_path, published_spellings] = std::get<UnpublishedTarget>(target);
    if (published_spellings.empty())
        return message + std::format("is not published (output '{}')", output_path);

    auto paths = published_spellings | std::views::join_with(std::string_view("', '"));
    return message + std::format("differs in case from published {} '{}'",
                                 published_spellings.size() == 1 ? "path" : "paths",
                                 paths | std::ranges::to<std::string>());
}

std::vector<LinkTargetDiagnostic> PublishedTargets::check_links(const ArticleRoutes& routes, std::string_view source_page,
    std::span<const MarkdownReference> references, std::string_view deployment_path) const
{
    if (!deployment_path.starts_with('/') || !deployment_path.ends_with('/'))
        throw std::invalid_argument("Deployment path must start and end with '/'");

    const auto from = routes.find(source_page);
    if (from == routes.end() || source_page.empty())
        throw std::invalid_argument("Referring article has no output route: " + std::string(source_page));

    const PageLocation page(source_page, from->second, deployment_path);
    std::vector<LinkTargetDiagnostic> diagnostics;
    for (const auto& reference : references)
        if (auto issue = check_reference(routes, files_, page, reference))
            diagnostics.push_back({std::string(source_page), reference, std::move(*issue)});
    return diagnostics;
}
} // namespace formlight::folio
