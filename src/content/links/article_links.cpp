module;
#include "md4c.h"

module formlight.folio.article_links;
import formlight.folio.content_urls;
import std;

namespace formlight::folio
{
namespace
{
auto segments(std::string_view path)
{
    return path | std::views::split('/') | std::views::transform([](auto segment) { return std::string_view(segment); });
}

std::optional<std::string> source_target(std::string_view page, std::string_view path)
{
    auto parts = segments(page) | std::ranges::to<std::vector>();
    if (!parts.empty())
        parts.pop_back();
    for (auto segment : segments(path))
    {
        if (segment.empty() || segment == ".")
            continue;
        if (segment == "..")
        {
            if (parts.empty())
                return std::nullopt;
            parts.pop_back();
        }
        else
            parts.push_back(segment);
    }
    auto target = parts | std::views::join_with('/') | std::ranges::to<std::string>();
    // A directory URL also establishes the browser's base for subsequent relative links.
    const auto last_segment = path.substr(path.find_last_of('/') + 1);
    if (!target.empty() && (last_segment.empty() || last_segment == "." || last_segment == ".."))
        target += '/';
    return target;
}

std::string relative_href(std::string_view from_page, std::string_view to_page)
{
    // Strip shared directories before counting the levels back to the target.
    for (auto slash = from_page.find('/'); slash != from_page.npos; slash = from_page.find('/'))
    {
        if (!to_page.starts_with(from_page.substr(0, slash + 1)))
            break;
        from_page.remove_prefix(slash + 1);
        to_page.remove_prefix(slash + 1);
    }
    std::string href;
    for (auto levels = std::ranges::count(from_page, '/'); levels > 0; --levels)
        href += "../";
    if (href.empty())
        href = "./";
    append_url_path(href, to_page);
    return href;
}

bool equal_ignoring_case(std::string_view left, std::string_view right)
{
    if (!std::in_range<MD_SIZE>(left.size()) || !std::in_range<MD_SIZE>(right.size()))
        return false;
    return md_equal_caseless(left.data(), static_cast<MD_SIZE>(left.size()),
                             right.data(), static_cast<MD_SIZE>(right.size())) != 0;
}

// Successful views borrow the path stored in the published file set.
std::expected<std::string_view, UnpublishedTarget> find_published_file(const PublishedFiles& files, std::string path)
{
    if (const auto file = files.find(path); file != files.end())
        return *file;

    auto index = path;
    if (!index.empty() && !index.ends_with('/'))
        index += '/';
    index += "index.html";
    if (const auto file = files.find(index); file != files.end())
        return *file;

    UnpublishedTarget issue{std::move(path), {}};
    for (const auto& file : files)
        if (equal_ignoring_case(file, issue.output_path) || equal_ignoring_case(file, index))
            issue.published_spellings.push_back(file);
    return std::unexpected(std::move(issue));
}

std::optional<MissingAnchor> missing_anchor(const PageAnchors& pages, std::string_view page,
                                            const MarkdownReference& reference)
{
    const auto hash = reference.target.find('#');
    if (reference.kind != ReferenceKind::link || hash == std::string::npos)
        return std::nullopt;
    const auto entry = pages.find(page);
    if (entry == pages.end())
        return std::nullopt;

    auto fragment = std::string_view(reference.target).substr(hash + 1);
    // Browsers handle a text directive separately from the element ID.
    fragment = fragment.substr(0, fragment.find(":~:"));
    if (fragment.empty())
        return std::nullopt;
    auto id = percent_decode(fragment).value(); // The caller validated the URL suffix.
    if (entry->second.contains(id) || equal_ignoring_case(id, "top"))
        return std::nullopt;
    return MissingAnchor{std::string(page), std::move(id)};
}

bool is_markdown_path(std::string_view path)
{
    if (path.size() < 3)
        return false;
    const auto ext = path.substr(path.size() - 3);
    return ext[0] == '.' && (ext[1] == 'm' || ext[1] == 'M') && (ext[2] == 'd' || ext[2] == 'D');
}
}

ArticleLink resolve_article_link(const ArticleRoutes& routes, std::string_view source_page,
                                 const MarkdownReference& reference)
{
    const std::string_view target = reference.target;
    const auto path = target.substr(0, target.find_first_of("?#"));
    if (path.empty() || path.front() == '/')
        return {reference.target, std::nullopt};

    auto decoded = decode_url_path(path);
    if (!decoded || decoded->starts_with('/') || decoded->contains(':'))
        return {reference.target, std::nullopt};

    const auto from = routes.find(source_page);
    if (from == routes.end() || source_page.empty())
        throw std::invalid_argument("Referring article has no output route: " + std::string(source_page));

    auto output = source_target(source_page, *decoded);
    if (!output)
        return {reference.target, std::nullopt};
    if (is_markdown_path(*output))
    {
        const auto destination = routes.find(*output);
        if (destination != routes.end())
            *output = destination->second;
        else
            output->replace(output->size() - 3, 3, ".html");
    }

    auto href = relative_href(from->second, *output);
    href += target.substr(path.size());
    return {std::move(href), std::move(output)};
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

std::vector<LinkTargetDiagnostic> check_link_targets(const ArticleRoutes& routes,
    const PublishedFiles& published_files, std::string_view source_page,
    std::span<const MarkdownReference> references, std::string_view deployment_path, const PageAnchors& page_anchors)
{
    if (!deployment_path.starts_with('/') || !deployment_path.ends_with('/'))
        throw std::invalid_argument("Deployment path must start and end with '/'");

    const auto from = routes.find(source_page);
    if (from == routes.end() || source_page.empty())
        throw std::invalid_argument("Referring article has no output route: " + std::string(source_page));

    std::string mount;
    append_url_path(mount, deployment_path);
    auto page_directory = mount;
    const std::string_view published_page = from->second;
    append_url_path(page_directory, published_page.substr(0, published_page.find_last_of('/') + 1));

    std::vector<LinkTargetDiagnostic> diagnostics;
    for (const auto& reference : references)
    {
        const std::string_view target = reference.target;
        const auto path = target.substr(0, target.find_first_of("?#"));
        if (is_external_url(path))
            continue;
        if (!valid_percent_escapes(target.substr(path.size())))
        {
            diagnostics.push_back({std::string(source_page), reference, InvalidLocalUrl{"contains a malformed percent escape"}});
            continue;
        }
        if (path.empty())
        {
            if (auto anchor = missing_anchor(page_anchors, published_page, reference))
                diagnostics.push_back({std::string(source_page), reference, std::move(*anchor)});
            continue;
        }

        auto output = resolve_article_link(routes, source_page, reference).output_path;
        if (!output)
        {
            auto host = local_host_path(path, page_directory);
            if (!host)
            {
                diagnostics.push_back({std::string(source_page), reference, InvalidLocalUrl{std::string(host.error())}});
                continue;
            }

            if (*host == std::string_view(mount).substr(0, mount.size() - 1))
                output.emplace(); // The bare mount URL serves the site index.
            else if (host->starts_with(mount))
                output = decode_url_path(std::string_view(*host).substr(mount.size())).value();
            else
            {
                diagnostics.push_back({std::string(source_page), reference,
                                       OutsideDeployment{std::move(*host), std::string(deployment_path)}});
                continue;
            }
        }
        auto file = find_published_file(published_files, std::move(*output));
        if (!file)
            diagnostics.push_back({std::string(source_page), reference, std::move(file.error())});
        else if (auto anchor = missing_anchor(page_anchors, *file, reference))
            diagnostics.push_back({std::string(source_page), reference, std::move(*anchor)});
    }
    return diagnostics;
}
}
