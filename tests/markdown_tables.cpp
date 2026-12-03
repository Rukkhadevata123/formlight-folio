import std;
import formlight.folio.markdown_content;

namespace
{
using namespace formlight::folio;

bool matches(std::string_view markdown, std::string_view expected)
{
    const auto content = read_markdown_content("table.md", markdown);
    if (!content)
    {
        std::cerr << content.error().message << '\n';
        return false;
    }
    HtmlWriter html;
    html.append_raw(content->body_html);
    if (html.view() == expected)
        return true;
    std::cerr << "Expected:\n" << expected << "Got:\n" << html.view();
    return false;
}
} // namespace

int main()
{
    if (!matches("| Name | Left | Center | Right |\n"
                 "| --- | :--- | :---: | ---: |\n"
                 "| *alpha* | a\\|b | `inline` | [link](https://example.org) |\n"
                 "| short |\n"
                 "| 1 | 2 | 3 | 4 | excess |",
                 "<table>\n<thead>\n<tr>\n<th>Name</th>\n<th style=\"text-align: left;\">Left</th>\n"
                 "<th style=\"text-align: center;\">Center</th>\n<th style=\"text-align: right;\">Right</th>\n"
                 "</tr>\n</thead>\n<tbody>\n<tr>\n<td><em>alpha</em></td>\n<td style=\"text-align: left;\">a|b</td>\n"
                 "<td style=\"text-align: center;\"><code>inline</code></td>\n"
                 "<td style=\"text-align: right;\"><a href=\"https://example.org\">link</a></td>\n</tr>\n"
                 "<tr>\n<td>short</td>\n<td style=\"text-align: left;\"></td>\n<td style=\"text-align: center;\"></td>\n"
                 "<td style=\"text-align: right;\"></td>\n</tr>\n<tr>\n<td>1</td>\n<td style=\"text-align: left;\">2</td>\n"
                 "<td style=\"text-align: center;\">3</td>\n<td style=\"text-align: right;\">4</td>\n</tr>\n</tbody>\n</table>\n"))
        return 1;

    if (!matches("| A | B |\n| --- |\n| data |", "<p>| A | B |\n| --- |\n| data |</p>\n") ||
        !matches("A |\n--- | ---", "<p>A |\n--- | ---</p>\n"))
        return 1;

    if (!matches("| `x|y` | a\\|b |  \n| --- | --- |\n| x | y |",
                 "<table>\n<thead>\n<tr>\n<th><code>x|y</code></th>\n<th>a|b</th>\n</tr>\n</thead>\n"
                 "<tbody>\n<tr>\n<td>x</td>\n<td>y</td>\n</tr>\n</tbody>\n</table>\n"))
        return 1;

    return matches("> A | B\n> --- | ---",
                   "<blockquote>\n<table>\n<thead>\n<tr>\n<th>A</th>\n<th>B</th>\n</tr>\n</thead>\n</table>\n</blockquote>\n")
               ? 0 : 1;
}
