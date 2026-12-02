export module formlight.folio.content_urls;

import std;

namespace formlight::folio
{
export std::optional<std::string> decode_url_path(std::string_view path);
export void append_url_path(std::string& href, std::string_view path);
export bool contains_url_control(std::string_view text);
// Accept a nonempty, trimmed site-relative reference or an absolute HTTP(S) URL.
export std::optional<std::string> normalize_share_image(std::string_view image);
}
