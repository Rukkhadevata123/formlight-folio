export module formlight.folio.content_urls;

import std;

namespace formlight::folio
{
export bool is_external_url(std::string_view path);
export bool valid_percent_escapes(std::string_view text);
// Errors describe the invalid input and borrow static storage.
export std::expected<std::string, std::string_view> percent_decode(std::string_view text);
export std::expected<std::string, std::string_view> decode_url_path(std::string_view path);
// The site base ends in a slash; index.html has the base itself as its canonical URL.
export std::string absolute_page_url(std::string_view site_base, std::string_view output_path);
export void append_url_path(std::string& href, std::string_view path);
// Resolve a nonempty local path against an encoded, host-absolute page directory.
export std::expected<std::string, std::string_view> local_host_path(std::string_view path, std::string_view page_directory);
// Build a same-document link from a raw UTF-8 element ID.
export std::string fragment_href(std::string_view id);
export bool contains_url_control(std::string_view text);
// Normalize an absolute HTTP(S) link without user information. A fragment is allowed.
export std::optional<std::string> normalize_http_url(std::string_view url);
// Accept a nonempty, trimmed site-relative reference or an absolute HTTP(S) URL.
export std::optional<std::string> normalize_share_image(std::string_view image);
// A navigation reference with an empty path resolves to index.html.
export std::optional<std::string> normalize_navigation_link(std::string_view link);
}
