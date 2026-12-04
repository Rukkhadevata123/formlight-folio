#pragma once

import std;
import formlight.folio.markdown_content;

namespace markdown_test
{
inline bool matches_body(std::string_view source, std::string_view expected,
                         std::optional<std::string_view> expected_text = std::nullopt)
{
    using namespace formlight::folio;
    const auto content = read_markdown_content("article.md", source);
    HtmlWriter html;
    html.append_raw(content.body_html);
    if (html.view() != expected)
    {
        std::cerr << source << "\nExpected HTML:\n" << expected << "\nRendered:\n" << html.view() << '\n';
        return false;
    }
    if (expected_text && content.search_text != *expected_text)
    {
        std::cerr << source << "\nExpected search text: " << *expected_text << "\nGot: " << content.search_text << '\n';
        return false;
    }
    return true;
}
} // namespace markdown_test
