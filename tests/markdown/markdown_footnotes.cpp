import std;
import formlight.folio.markdown_content;

namespace
{
using namespace formlight::folio;

std::string ref(unsigned note, unsigned occurrence)
{
    return std::format("<a id=\"fnref:{0}-{1}\" href=\"#fn:{0}\" class=\"footnote-ref\"><sup>{0}</sup></a>", note, occurrence);
}

std::string back(unsigned note, unsigned occurrence)
{
    return std::format("<a href=\"#fnref:{}-{}\" class=\"footnote-back-ref\">&#8617;</a>", note, occurrence);
}

std::string note(unsigned number, const std::string& body)
{
    return std::format("<li id=\"fn:{}\">\n<p>{}</p>\n</li>\n", number, body);
}

bool matches(std::string_view source, std::string_view expected, std::string_view title = {})
{
    const auto content = read_markdown_content("article.md", source);
    HtmlWriter body_html, title_html;
    body_html.append_raw(content.body_html);
    title_html.append_raw(content.title_html);
    if (body_html.view() == expected && title_html.view() == title)
        return true;
    std::cerr << source << "\nUnexpected title or body:\n" << title_html.view() << '\n' << body_html.view();
    return false;
}
} // namespace

int main()
{
    const std::string open = "<div class=\"footnotes\">\n<hr />\n<ol>\n";
    const std::string close = "</ol>\n</div>\n";
    if (!matches("# T[^a]\n\nB[label][^b], A[^a].\n\n[^b]: *Beta*.\n[^unused]: Hidden.\n[^a]: Alpha.",
                 "<p>B" + ref(2, 1) + ", A" + ref(1, 2) + ".</p>\n" + open +
                 note(1, "Alpha." + back(1, 1) + back(1, 2)) + note(2, "<em>Beta</em>." + back(2, 1)) + close,
                 "<h1 id=\"t\">T" + ref(1, 1) + "</h1>"))
        return 1;
    if (!matches("Pair[^a][^b].\n\n[^a]: Unused.\n[^b]: See[^c].\n[^c]: Again[^b].",
                 "<p>Pair" + ref(1, 1) + ".</p>\n" + open +
                 note(1, "See" + ref(2, 1) + "." + back(1, 1) + back(1, 2)) +
                 note(2, "Again" + ref(1, 2) + "." + back(2, 1)) + close))
        return 1;
    if (!matches("![alt[^n]](pic) and `[^n]` and [^missing].\n\n[^n]: Hidden.",
                 "<p><img src=\"pic\" alt=\"alt\" /> and <code>[^n]</code> and [^missing].</p>\n"))
        return 1;
    if (!matches("Inline [^a](url). Full [^a][ref]. Collapsed [^a][]. Missing [^a][missing].\n\n"
                 "[ref]: /fine\n[^a]: Alpha",
                 "<p>Inline <a href=\"url\">^a</a>. Full <a href=\"/fine\">^a</a>. Collapsed " + ref(1, 1) +
                 ". Missing [^a][missing].</p>\n" + open + note(1, "Alpha" + back(1, 1)) + close))
        return 1;
    if (!matches("| Notes |\n| --- |\n| [^a] | [^unused] |\n\nAlso[^a].\n\n[^unused]: Hidden.\n[^a]: Alpha.",
                 "<table>\n<thead>\n<tr>\n<th>Notes</th>\n</tr>\n</thead>\n<tbody>\n<tr>\n<td>" + ref(1, 1) +
                 "</td>\n</tr>\n</tbody>\n</table>\n<p>Also" + ref(1, 2) + ".</p>\n" +
                 open + note(1, "Alpha." + back(1, 1) + back(1, 2)) + close))
        return 1;
    return 0;
}
