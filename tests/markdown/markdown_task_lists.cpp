#include "markdown_checks.hpp"

using markdown_test::matches_body;

int main()
{
    const std::string unchecked = "<input disabled=\"disabled\" type=\"checkbox\" />";
    const std::string checked = "<input disabled=\"disabled\" type=\"checkbox\" checked=\"checked\" />";

    if (!matches_body("3. plain\n4. [X]  **done**\n   - [ ] child\n   - ordinary\n5. [x] last",
                 "<ol start=\"3\" class=\"contains-task-list\">\n<li>plain</li>\n<li class=\"task-list-item\">" +
                 checked + "  <strong>done</strong>\n<ul class=\"contains-task-list\">\n<li class=\"task-list-item\">" +
                 unchecked + " child</li>\n<li>ordinary</li>\n</ul>\n</li>\n<li class=\"task-list-item\">" +
                 checked + " last</li>\n</ol>\n", "plain done child ordinary last"))
        return 1;

    if (!matches_body("> - parent\n>   - [ ] nested", "<blockquote>\n<ul>\n<li>parent\n"
                 "<ul class=\"contains-task-list\">\n<li class=\"task-list-item\">" +
                 unchecked + " nested</li>\n</ul>\n</li>\n</ul>\n</blockquote>\n", "parent nested"))
        return 1;

    if (!matches_body("- [x] first\n\n  Second paragraph.\n\n- [ ]", "<ul class=\"contains-task-list\">\n"
                 "<li class=\"task-list-item\"><p>" + checked + " first</p>\n<p>Second paragraph.</p>\n</li>\n"
                 "<li class=\"task-list-item\"><p>" + unchecked + "</p>\n</li>\n</ul>\n", "first Second paragraph."))
        return 1;

    return matches_body("- [x]word\n- \\[x] escaped\n- `[ ]`\n- [other] plain",
                   "<ul>\n<li>[x]word</li>\n<li>[x] escaped</li>\n<li><code>[ ]</code></li>\n"
                   "<li>[other] plain</li>\n</ul>\n", "[x]word [x] escaped [ ] [other] plain") ? 0 : 1;
}
