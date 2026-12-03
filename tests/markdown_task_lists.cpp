import std;
import formlight.folio.markdown_content;

namespace
{
using namespace formlight::folio;

bool matches(std::string_view source, std::string_view expected, std::string_view expected_text)
{
    const auto content = read_markdown_content("tasks.md", source);
    if (!content)
    {
        std::cerr << content.error().message << '\n';
        return false;
    }
    HtmlWriter html;
    html.append_raw(content->body_html);
    if (html.view() == expected && content->search_text == expected_text)
        return true;
    std::cerr << source << "\nRendered:\n" << html.view() << "\nSearch text: " << content->search_text << '\n';
    return false;
}
} // namespace

int main()
{
    const std::string unchecked = "<input disabled=\"disabled\" type=\"checkbox\" />";
    const std::string checked = "<input disabled=\"disabled\" type=\"checkbox\" checked=\"checked\" />";

    if (!matches("3. plain\n4. [X]  **done**\n   - [ ] child\n   - ordinary\n5. [x] last",
                 "<ol start=\"3\" class=\"contains-task-list\">\n<li>plain</li>\n<li class=\"task-list-item\">" +
                 checked + "  <strong>done</strong>\n<ul class=\"contains-task-list\">\n<li class=\"task-list-item\">" +
                 unchecked + " child</li>\n<li>ordinary</li>\n</ul>\n</li>\n<li class=\"task-list-item\">" +
                 checked + " last</li>\n</ol>\n", "plain done child ordinary last"))
        return 1;

    if (!matches("> - parent\n>   - [ ] nested", "<blockquote>\n<ul>\n<li>parent\n"
                 "<ul class=\"contains-task-list\">\n<li class=\"task-list-item\">" +
                 unchecked + " nested</li>\n</ul>\n</li>\n</ul>\n</blockquote>\n", "parent nested"))
        return 1;

    if (!matches("- [x] first\n\n  Second paragraph.\n\n- [ ]", "<ul class=\"contains-task-list\">\n"
                 "<li class=\"task-list-item\"><p>" + checked + " first</p>\n<p>Second paragraph.</p>\n</li>\n"
                 "<li class=\"task-list-item\"><p>" + unchecked + "</p>\n</li>\n</ul>\n", "first Second paragraph."))
        return 1;

    return matches("- [x]word\n- \\[x] escaped\n- `[ ]`\n- [other] plain",
                   "<ul>\n<li>[x]word</li>\n<li>[x] escaped</li>\n<li><code>[ ]</code></li>\n"
                   "<li>[other] plain</li>\n</ul>\n", "[x]word [x] escaped [ ] [other] plain") ? 0 : 1;
}
