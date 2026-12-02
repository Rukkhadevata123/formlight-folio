module formlight.folio.article_links;
import std;

namespace formlight::folio
{
namespace
{
std::optional<std::string> decode_url_path(std::string_view path)
{
    std::string decoded;
    for (std::size_t i = 0; i < path.size(); ++i)
    {
        char c = path[i];
        if (c == '%')
        {
            const auto digits = path.substr(i + 1, 2);
            unsigned byte{};
            const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), byte, 16);
            if (digits.size() != 2 || error != std::errc{} || end != digits.data() + digits.size())
                return std::nullopt;
            c = static_cast<char>(byte);
            i += 2;
        }
        if (c == '\0' || c == '\\')
            return std::nullopt;
        decoded += c;
    }
    return decoded;
}

auto segments(std::string_view path)
{
    return path | std::views::split('/') | std::views::transform([](auto segment) { return std::string_view(segment); });
}

std::optional<std::string> source_target(std::string_view page, std::string_view path)
{
    auto parts = segments(page) | std::ranges::to<std::vector>();
    parts.pop_back(); // The reference starts in the source article's directory.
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

void append_url_path(std::string& href, std::string_view path)
{
    constexpr std::string_view hex = "0123456789ABCDEF";
    for (unsigned char byte : path)
    {
        if ((byte >= 'A' && byte <= 'Z') || (byte >= 'a' && byte <= 'z') ||
            (byte >= '0' && byte <= '9') || std::string_view("/-._~").contains(static_cast<char>(byte)))
        {
            href += static_cast<char>(byte);
        }
        else
        {
            href += '%';
            href += hex[byte >> 4];
            href += hex[byte & 0xf];
        }
    }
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
}
