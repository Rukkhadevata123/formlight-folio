module;
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#endif

module formlight.folio.content_urls;
import std;

namespace formlight::folio
{
namespace
{
bool unreserved(unsigned char byte)
{
    return (byte >= 'A' && byte <= 'Z') || (byte >= 'a' && byte <= 'z') || (byte >= '0' && byte <= '9') ||
           std::string_view("-._~").contains(static_cast<char>(byte));
}

void append_escape(std::string& out, unsigned char byte)
{
    constexpr std::string_view hex = "0123456789ABCDEF";
    out += '%';
    out += hex[byte >> 4];
    out += hex[byte & 0xf];
}

std::optional<unsigned char> escaped_byte(std::string_view input)
{
    if (input.size() < 3 || input.front() != '%')
        return std::nullopt;
    unsigned char byte{};
    const auto* end = input.data() + 3;
    const auto [pos, error] = std::from_chars(input.data() + 1, end, byte, 16);
    if (error != std::errc{} || pos != end)
        return std::nullopt;
    return byte;
}

void append_component_byte(std::string& out, unsigned char byte)
{
    if (unreserved(byte))
        out += static_cast<char>(byte);
    else
        append_escape(out, byte);
}

char lower_ascii(char c)
{
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c;
}

std::optional<std::string> http_authority(std::string_view authority, bool https)
{
    std::string host;
    if (authority.starts_with('['))
    {
        const auto close = authority.find(']');
        if (close == authority.npos)
            return std::nullopt;
        const std::string literal(authority.substr(1, close - 1));
        in6_addr address{};
        char canonical[INET6_ADDRSTRLEN]{};
        if (inet_pton(AF_INET6, literal.c_str(), &address) != 1 ||
            !inet_ntop(AF_INET6, &address, canonical, sizeof(canonical)))
            return std::nullopt;
        host = std::format("[{}]", canonical);
        authority.remove_prefix(close + 1);
    }
    else
    {
        const auto name = authority.substr(0, authority.find(':'));
        if (name.empty() || name.starts_with('.') || name.contains(".."))
            return std::nullopt;
        for (unsigned char c : name)
        {
            if (c < 128 && (!unreserved(c) || c == '~'))
                return std::nullopt;
            host += lower_ascii(static_cast<char>(c));
        }
        authority.remove_prefix(name.size());
    }
    if (authority.empty())
        return host;
    if (authority.front() != ':')
        return std::nullopt;
    authority.remove_prefix(1);
    if (!authority.empty())
    {
        unsigned port{};
        const auto* end = authority.data() + authority.size();
        const auto [pos, error] = std::from_chars(authority.data(), end, port);
        if (pos != end || error != std::errc{} || port > 65535)
            return std::nullopt;
        if (port != (https ? 443u : 80u))
            host += std::format(":{}", port);
    }
    return host;
}

std::optional<std::string> encode_reference(std::string_view text, bool absolute)
{
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i)
    {
        const auto byte = static_cast<unsigned char>(text[i]);
        if (const auto escaped = escaped_byte(text.substr(i)))
        {
            if (unreserved(*escaped))
                out += static_cast<char>(*escaped);
            else
                out.append(text.substr(i, 3));
            i += 2;
        }
        else if (unreserved(byte) || std::string_view("/?:@!$&'()*+,;=").contains(text[i]) ||
                 (!absolute && std::string_view("[]#").contains(text[i])))
            out += text[i];
        else if (absolute && byte < 128)
            return std::nullopt;
        else
            append_escape(out, byte);
    }
    return out;
}

// Strip dot segments only in the absolute URL path. Query bytes and empty path segments are significant.
std::string http_path(std::string_view path)
{
    std::vector<std::string_view> segments;
    for (auto part : path | std::views::split('/'))
    {
        const std::string_view segment(part);
        if (segment == "..")
        {
            if (!segments.empty())
                segments.pop_back();
        }
        else if (segment != ".")
            segments.push_back(segment);
    }
    if (path == "." || path == ".." || path.ends_with("/.") || path.ends_with("/.."))
        segments.emplace_back();
    return "/" + (segments | std::views::join_with('/') | std::ranges::to<std::string>());
}
} // namespace

bool is_external_url(std::string_view path)
{
    if (path.starts_with("//"))
        return true;
    const auto colon = path.find(':');
    if (colon == path.npos || colon == 0)
        return false;

    const auto letter = [](char c) { return lower_ascii(c) >= 'a' && lower_ascii(c) <= 'z'; };
    const auto after = path.substr(colon + 1);
    if (colon == 1 && (after.starts_with('\\') || escaped_byte(after) == '\\'))
        return false; // Check Windows drive paths for a mistaken separator.
    return letter(path.front()) && std::ranges::all_of(path.substr(1, colon - 1), [&](char c) {
        return letter(c) || (c >= '0' && c <= '9') || c == '+' || c == '-' || c == '.';
    });
}

bool valid_percent_escapes(std::string_view text)
{
    for (auto pos = text.find('%'); pos != text.npos; pos = text.find('%', pos + 3))
        if (!escaped_byte(text.substr(pos)))
            return false;
    return true;
}

namespace
{
enum class UrlComponent { path, fragment };

std::expected<std::string, std::string_view> decode_component(std::string_view text, UrlComponent component)
{
    std::string decoded;
    for (std::size_t i = 0; i < text.size(); ++i)
    {
        char c = text[i];
        if (c == '%')
        {
            const auto byte = escaped_byte(text.substr(i));
            if (!byte)
                return std::unexpected("contains a malformed percent escape");
            c = static_cast<char>(*byte);
            i += 2;
        }
        if (component == UrlComponent::path && c == '\0')
            return std::unexpected("contains a null byte in its path");
        if (component == UrlComponent::path && c == '\\')
            return std::unexpected("contains a backslash in its path; use '/'");
        decoded += c;
    }
    return decoded;
}
} // namespace

std::expected<std::string, std::string_view> percent_decode(std::string_view text)
{
    return decode_component(text, UrlComponent::fragment);
}

std::expected<std::string, std::string_view> decode_url_path(std::string_view path)
{
    return decode_component(path, UrlComponent::path);
}

std::string absolute_page_url(std::string_view site_base, std::string_view output_path)
{
    std::string url(site_base);
    if (output_path != "index.html")
        append_url_path(url, output_path);
    return url;
}

void append_url_path(std::string& href, std::string_view path)
{
    for (unsigned char byte : path)
    {
        if (byte == '/')
            href += '/';
        else
            append_component_byte(href, byte);
    }
}

std::expected<std::string, std::string_view> local_host_path(std::string_view path, std::string_view page_directory)
{
    std::string encoded;
    if (path.starts_with('/'))
        path.remove_prefix(1);
    else
        encoded = page_directory.substr(1);

    if (escaped_byte(path) == '/')
        return std::unexpected("uses a percent-encoded leading slash; write '/' directly");

    // Canonicalize each segment separately so an escaped slash cannot change the deployment boundary.
    while (!path.empty())
    {
        const auto slash = path.find('/');
        const auto segment = decode_url_path(path.substr(0, slash));
        if (!segment)
            return std::unexpected(segment.error());
        for (unsigned char byte : *segment)
            append_component_byte(encoded, byte);
        if (slash == path.npos)
            break;
        encoded += '/';
        path.remove_prefix(slash + 1);
    }
    return http_path(encoded);
}

std::string fragment_href(std::string_view id)
{
    std::string href = "#";
    for (unsigned char byte : id)
        append_component_byte(href, byte);
    return href;
}

namespace
{
std::string_view http_prefix(std::string_view url)
{
    for (std::string_view prefix : {"https://", "http://"})
        if (std::ranges::equal(url.substr(0, prefix.size()), prefix, {}, lower_ascii))
            return prefix;
    return {};
}
}

std::optional<std::string> normalize_http_url(std::string_view url)
{
    const auto prefix = http_prefix(url);
    if (prefix.empty() || url.contains('\\') || contains_url_control(url))
        return std::nullopt;
    url.remove_prefix(prefix.size());
    const auto authority = url.substr(0, url.find_first_of("/?#"));
    const auto host = http_authority(authority, prefix == "https://");
    if (!host)
        return std::nullopt;
    url.remove_prefix(authority.size());
    if (url.starts_with('/'))
        url.remove_prefix(1);

    const auto hash = url.find('#');
    const auto encoded = encode_reference(url.substr(0, hash), true);
    if (!encoded)
        return std::nullopt;
    const std::string_view reference = *encoded;
    const auto path = reference.substr(0, reference.find('?'));
    std::string result(prefix);
    result.append(*host).append(http_path(path)).append(reference.substr(path.size()));
    if (hash != url.npos)
    {
        const auto fragment = encode_reference(url.substr(hash + 1), true);
        if (!fragment)
            return std::nullopt;
        result += '#';
        result += *fragment;
    }
    return result;
}

namespace
{
std::optional<std::string> normalize_site_link(std::string_view link, std::string_view default_path)
{
    if (link.empty() || link.starts_with("//") || link.contains('\\') || contains_url_control(link))
        return std::nullopt;
    if (!http_prefix(link).empty())
        return normalize_http_url(link);
    if (link.starts_with('/'))
        link.remove_prefix(1);
    auto encoded = encode_reference(link, false);
    if (!encoded)
        return std::nullopt;
    const std::string_view url = *encoded;
    const auto path = url.substr(0, url.find_first_of("?#"));
    if (path.empty())
    {
        if (default_path.empty())
            return std::nullopt;
        return std::string(default_path).append(url);
    }
    for (auto part : path | std::views::split('/'))
    {
        const auto segment = decode_url_path(std::string_view(part));
        if (!segment || *segment == "." || *segment == ".." || segment->find_first_of(":/") != segment->npos)
            return std::nullopt;
    }
    return encoded;
}
} // namespace

std::optional<std::string> normalize_share_image(std::string_view image)
{
    if (image.contains('#'))
        return std::nullopt;
    return normalize_site_link(image, {});
}

std::optional<std::string> normalize_navigation_link(std::string_view link)
{
    return normalize_site_link(link, "index.html");
}

bool contains_url_control(std::string_view text)
{
    for (std::size_t i = 0; i < text.size(); ++i)
    {
        const auto byte = static_cast<unsigned char>(text[i]);
        if (byte < 0x20 || byte == 0x7f)
            return true;
        // In UTF-8 the C1 controls are encoded as C2 80 through C2 9F.
        if (byte == 0xc2 && i + 1 < text.size() && (static_cast<unsigned char>(text[i + 1]) & 0xe0) == 0x80)
            return true;
    }
    return false;
}
} // namespace formlight::folio
