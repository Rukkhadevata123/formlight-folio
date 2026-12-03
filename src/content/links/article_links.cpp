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
    // Browser paths clamp at the host root. Source-relative paths may only resolve inside content/.
    const bool from_host = page.starts_with('/');
    if (from_host)
        page.remove_prefix(1);
    auto parts = segments(page) | std::ranges::to<std::vector>();
    if (!parts.empty())
        parts.pop_back();
    for (auto segment : segments(path))
    {
        if (segment.empty() || segment == ".")
            continue;
        if (segment == "..")
        {
            if (!parts.empty())
                parts.pop_back();
            else if (!from_host)
                return std::nullopt;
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

// If the renderer kept a local URL verbatim, the browser resolves it from the published page.
std::optional<std::string> unchanged_output_path(std::string_view target, std::string_view deployment_path,
                                                 std::string_view published_page)
{
    const auto path = target.substr(0, target.find_first_of("?#"));
    if (path.empty() || path.starts_with("//") || path.substr(0, path.find('/')).contains(':'))
        return std::nullopt;

    const bool absolute = path.starts_with('/');
    const auto decoded = decode_url_path(absolute ? path.substr(1) : path);
    if (!decoded || decoded->starts_with('/'))
        return std::nullopt;
    const auto base = absolute ? std::string("/") : std::string(deployment_path).append(published_page);
    const auto normalized = source_target(base, *decoded);
    const auto prefix = deployment_path.substr(1);
    if (normalized->starts_with(prefix))
        return normalized->substr(prefix.size());
    if (!prefix.empty() && *normalized == prefix.substr(0, prefix.size() - 1))
        return std::string{};
    return std::nullopt;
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

bool same_path_ignoring_case(std::string_view left, std::string_view right)
{
    if (!std::in_range<MD_SIZE>(left.size()) || !std::in_range<MD_SIZE>(right.size()))
        return false;
    return md_equal_caseless(left.data(), static_cast<MD_SIZE>(left.size()),
                             right.data(), static_cast<MD_SIZE>(right.size())) != 0;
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
    if (published_spellings.empty())
        return message + std::format("is not published (output '{}')", output_path);

    auto paths = published_spellings | std::views::join_with(std::string_view("', '"));
    return message + std::format("differs in case from published {} '{}'",
                                 published_spellings.size() == 1 ? "path" : "paths",
                                 paths | std::ranges::to<std::string>());
}

std::vector<LinkTargetDiagnostic> check_link_targets(const ArticleRoutes& routes,
    const PublishedFiles& published_files, std::string_view source_page,
    std::span<const MarkdownReference> references, std::string_view deployment_path)
{
    if (!deployment_path.starts_with('/') || !deployment_path.ends_with('/'))
        throw std::invalid_argument("Deployment path must start and end with '/'");

    const auto from = routes.find(source_page);
    if (from == routes.end() || source_page.empty())
        throw std::invalid_argument("Referring article has no output route: " + std::string(source_page));

    std::vector<LinkTargetDiagnostic> diagnostics;
    for (const auto& reference : references)
    {
        auto output = resolve_article_link(routes, source_page, reference).output_path;
        if (!output)
            output = unchanged_output_path(reference.target, deployment_path, from->second);
        if (!output || published_files.contains(*output))
            continue;

        auto index = *output;
        if (!index.empty() && !index.ends_with('/'))
            index += '/';
        index += "index.html";
        if (published_files.contains(index))
            continue;

        LinkTargetDiagnostic issue{std::string(source_page), reference, std::move(*output), {}};
        for (const auto& file : published_files)
            if (same_path_ignoring_case(file, issue.output_path) || same_path_ignoring_case(file, index))
                issue.published_spellings.push_back(file);
        diagnostics.push_back(std::move(issue));
    }
    return diagnostics;
}
}
