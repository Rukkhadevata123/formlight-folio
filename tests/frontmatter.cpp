import std;
import formlight.folio.frontmatter;
import formlight.folio.article_links;

namespace
{
using namespace formlight::folio;
constexpr std::string_view page = "notes/getting.started.md";

bool article_routes_and_positions(std::string_view newline)
{
    std::string source = "\xef\xbb\xbf";
    for (auto line : {"+++", "title = '  Getting started  '", "url = '/guides/start.HTML'",
                      "tags = ['[skip](ignore.md)']", "+++"})
        source.append(line).append(newline);
    const auto start = source.size();
    source += "\U0001f600 [next](next.md#section)";
    const auto article = read_frontmatter(page, source);
    const auto next = read_frontmatter("notes/next.md", "+++\nurl = 'manual/next.html'\n+++");
    if (!article || !next || article->title != "Getting started" || article->output_path != "guides/start.HTML" ||
        article->body_offset != start || next->title != "next" || next->output_path != "manual/next.html")
        return false;

    const auto references = read_markdown_references(source, article->body_offset);
    if (references.size() != 1 || references[0].line != 6 || references[0].column != 4 ||
        references[0].byte_offset != start + 5)
        return false;
    const auto routes = make_article_routes({{std::string(page), *article}, {"notes/next.md", *next}});
    return routes && resolve_article_link(*routes, page, references[0]).href == "../manual/next.html#section";
}

bool defaults(std::string_view source, std::size_t expected_offset)
{
    const auto article = read_frontmatter(page, source);
    if (article && article->title == "getting.started" && article->output_path == "notes/getting.started.html" &&
        article->body_offset == expected_offset)
        return true;
    std::cerr << "Unexpected default metadata or body offset for [" << source << "]\n";
    return false;
}

bool error_at(std::string_view source, std::size_t line, std::size_t column, std::string_view detail)
{
    const auto article = read_frontmatter(page, source);
    if (article)
    {
        std::cerr << "Expected a frontmatter error for [" << source << "]\n";
        return false;
    }
    const auto& error = article.error();
    if (error.source_path == page && error.line == line && error.column == column &&
        !error.message.empty() && error.message.contains(detail))
        return true;
    std::cerr << error.source_path << '(' << error.line << ',' << error.column << "): " << error.message << '\n';
    return false;
}

bool dates_match(std::string_view fields, std::optional<std::chrono::year_month_day> date,
                 std::optional<std::chrono::year_month_day> updated)
{
    const auto article = read_frontmatter(page, std::format("+++\n{}+++\n", fields));
    if (article && article->date == date && article->updated == updated)
        return true;
    std::cerr << "Unexpected article dates for [" << fields << "]\n";
    return false;
}

bool article_dates()
{
    using namespace std::chrono;
    constexpr auto leap_day = year{2000} / February / 29;
    constexpr auto following_day = year{2000} / March / 1;
    return dates_match("", {}, {}) &&
           dates_match("date = 2000-02-29\n", leap_day, {}) &&
           dates_match("updated = 2000-03-01\n", {}, following_day) &&
           dates_match("updated = 2000-03-01\ndate = 2000-02-29\n", leap_day, following_day) &&
           dates_match("date = 2000-02-29\nupdated = 2000-02-29\n", leap_day, leap_day) &&
           dates_match("date = 0001-01-01\nupdated = 9999-12-31\n", year{1} / January / 1, year{9999} / December / 31) &&
           error_at("+++\r\nupdated = 2000-02-28\r\ndate = 2000-02-29\r\n+++", 2, 11, "updated") &&
           error_at("+++\ndate = '2000-02-29'\n+++", 2, 8, "date") &&
           error_at("+++\ndate = 2000-02-29T12:00:00\n+++", 2, 8, "date") &&
           error_at("+++\nupdated = 2000-03-01T00:00:00Z\n+++", 2, 11, "updated") &&
           error_at("+++\ndate = 0000-01-01\n+++", 2, 8, "date") &&
           error_at("+++\ndate = 1900-02-29\n+++", 2, 16, "day");
}

bool names_match(std::string_view fields, const std::vector<std::string>& tags,
                 const std::vector<std::string>& categories)
{
    const auto article = read_frontmatter(page, std::format("+++\n{}+++\n", fields));
    if (article && article->tags == tags && article->categories == categories)
        return true;
    std::cerr << "Unexpected tags or categories for [" << fields << "]\n";
    return false;
}

bool article_names()
{
    return names_match("", {}, {}) &&
           names_match("tags = []\ncategory = []\n", {}, {}) &&
           names_match("tags = ['  C++', 'c++', '', 'C++ ', '\u3000\u5de5\u5177\u00a0', '\t', '\u2003']\n"
                       "category = ['\u5de5\u5177', 'C++', '\u5de5\u5177']\n",
                       {"C++", "c++", "\u5de5\u5177"}, {"\u5de5\u5177", "C++"}) &&
           names_match("category = ['a b', 'ab']\n", {}, {"a b", "ab"}) &&
           error_at("+++\ntags = 'C++'\n+++", 2, 8, "tags") &&
           error_at("+++\ncategory = { name = 'notes' }\n+++", 2, 12, "category") &&
           error_at("+++\ntags = ['\U0001f600', 42]\n+++", 2, 15, "tags") &&
           error_at("+++\r\ncategory = [\r\n  'notes',\r\n  false\r\n]\r\n+++", 4, 3, "category");
}

bool flags_match(std::string_view source, bool article, bool draft, bool star)
{
    const auto metadata = read_frontmatter(page, source);
    if (metadata && metadata->article == article && metadata->draft == draft && metadata->star == star)
        return true;
    std::cerr << "Unexpected article, draft or star flag for [" << source << "]\n";
    return false;
}

bool article_flags()
{
    return flags_match("# Title\n", true, false, false) &&
           flags_match("+++\n+++\n", true, false, false) &&
           flags_match("+++\narticle = false\n+++", false, false, false) &&
           flags_match("+++\ndraft = true\n+++", true, true, false) &&
           flags_match("+++\nstar = true\n+++", true, false, true) &&
           flags_match("+++\nstar = true\ndraft = true\narticle = false\n+++", false, true, true) &&
           flags_match("+++\narticle = true\nstar = false\ndraft = false\n+++", true, false, false) &&
           error_at("+++\narticle = 'false'\n+++", 2, 11, "article") &&
           error_at("+++\r\ntitle = 'note'\r\ndraft = 1\r\n+++", 3, 9, "draft") &&
           error_at("+++\nstar = []\n+++", 2, 8, "star");
}

bool article_aliases()
{
    const auto missing = read_frontmatter(page, "# Title\n");
    const auto empty = read_frontmatter(page, "+++\naliases = []\n+++");
    const auto alias_only = read_frontmatter(page, "+++\naliases = ['/previous.html']\n+++");
    const auto multiple = read_frontmatter(page,
        "+++\nurl = '/guides/new.html'\naliases = [\n"
        "  '  /old.html  ', 'old.html', '/Older/\u7b14\u8bb0.HTML', 'Old.html'\n]\n+++");
    const std::vector<std::string> expected{"old.html", "Older/\u7b14\u8bb0.HTML", "Old.html"};
    if (!missing || !missing->aliases.empty() || !empty || !empty->aliases.empty() ||
        !alias_only || alias_only->output_path != "notes/getting.started.html" ||
        alias_only->aliases != std::vector<std::string>{"previous.html"} ||
        !multiple || multiple->output_path != "guides/new.html" || multiple->aliases != expected)
    {
        std::cerr << "Unexpected canonical path or normalized alias list\n";
        return false;
    }
    return error_at("+++\naliases = '/old.html'\n+++", 2, 11, "aliases") &&
           error_at("+++\r\naliases = [\r\n  'first.html',\r\n  42\r\n]\r\n+++", 4, 3, "aliases") &&
           error_at("+++\naliases = ['\U0001f600.html', '../old.html']\n+++", 2, 23, "aliases");
}

bool sharing_metadata()
{
    const auto missing = read_frontmatter(page, "# Title");
    const auto blank = read_frontmatter(page, "+++\ndescription = ' \u3000'\nshare_image = '\t'\n+++");
    const auto local = read_frontmatter(page,
        "+++\ndescription = '  \u7b14\u8bb0 & examples\u3000'\nshare_image = '/images/\u5c01 \u9762.png?v=2'\n+++");
    if (!missing || missing->description || missing->share_image || !blank || blank->description || blank->share_image ||
        !local || local->description != "\u7b14\u8bb0 & examples" || local->share_image != "images/%E5%B0%81%20%E9%9D%A2.png?v=2")
    {
        std::cerr << "Unexpected description or site-relative share image\n";
        return false;
    }
    for (auto [input, expected] : {std::pair{"images/cover%20one.png?x=1&y=2", "images/cover%20one.png?x=1&y=2"},
                                   {"HtTpS://CDN.Example:443/p/../cover.png?v=1", "https://cdn.example/cover.png?v=1"},
                                   {"http://localhost:8080/img", "http://localhost:8080/img"},
                                   {"https://[::1]/cover.png", "https://[::1]/cover.png"}})
    {
        const auto article = read_frontmatter(page, std::format("+++\nshare_image = '{}'\n+++", input));
        if (!article || article->share_image != expected)
        {
            std::cerr << "Unexpected share image for " << input << '\n';
            return false;
        }
    }
    for (auto invalid : {"?v=1", "//cdn.example/i", "file:///cover", "data:image/png,abc", "images/../x",
                         "images/%2e%2e/x", "images/a%2fb", "images/a%5Cb", "a%3Ab", "a\\b", "img.png#fig",
                         "https:///i", "https://user:pwd@host/i", "https://host/i#frag", "https://bad host/i",
                         "https://host:65536/i", "https://[oops]/i", "https://host/i%ZZ", "image\u0085x.png"})
        if (!error_at(std::format("+++\r\nshare_image = '{}'\r\n+++", invalid), 2, 15, "share_image"))
            return false;
    return error_at("+++\ndescription = false\n+++", 2, 15, "description") &&
           error_at("+++\ntitle = 'note'\nshare_image = []\n+++", 3, 15, "share_image");
}

bool article_licenses()
{
    const auto missing = read_frontmatter(page, "+++\narticle = false\n+++");
    const auto hidden = read_frontmatter(page, "+++\nlicense = { enabled = false }\n+++");
    const auto disabled = read_frontmatter(page, "+++\nlicense = { enabled = false, url = '/unused' }\n+++");
    const auto text = read_frontmatter(page, "+++\nlicense = { name = '  MIT\u3000' }\n+++");
    const auto link = read_frontmatter(page,
        "+++\n[license]\nenabled = true\nname = 'Custom'\nurl = ' HTTPS://Example.org:443/legal?q=1#terms '\n+++");
    const auto* plain = text ? std::get_if<NamedLicense>(&text->license) : nullptr;
    const auto* linked = link ? std::get_if<NamedLicense>(&link->license) : nullptr;
    if (!missing || !std::holds_alternative<UnspecifiedLicense>(missing->license) ||
        !hidden || !std::holds_alternative<HiddenLicense>(hidden->license) ||
        !disabled || !std::holds_alternative<HiddenLicense>(disabled->license) ||
        !plain || plain->name != "MIT" || plain->url ||
        !linked || linked->name != "Custom" || linked->url != "https://example.org/legal?q=1#terms")
    {
        std::cerr << "Unexpected article license state, name or URL\n";
        return false;
    }
    for (auto invalid : {"", "/terms", "ftp://example.org/license", "https://user:pass@example.org/",
                         "https:///terms", "https://host:99999/", "https://example.org/#bad fragment"})
        if (!error_at(std::format("+++\r\n[license]\r\nname = 'MIT'\r\nurl = '{}'\r\n+++", invalid),
                      4, 7, "license.url"))
            return false;
    return error_at("+++\nlicense = false\n+++", 2, 11, "license") &&
           error_at("+++\nlicense = {}\n+++", 2, 11, "license.name") &&
           error_at("+++\n[license]\nenabled = 'false'\n+++", 3, 11, "license.enabled") &&
           error_at("+++\n[license]\nname = ' \u3000'\n+++", 3, 8, "license.name") &&
           error_at("+++\n[license]\nname = 42\n+++", 3, 8, "license.name") &&
           error_at("+++\n[license]\nname = 'MIT'\nurl = []\n+++", 4, 7, "license.url");
}
}

int main()
{
    if (!article_dates() || !article_names() || !article_flags() || !article_aliases() ||
        !sharing_metadata() || !article_licenses())
        return 1;
    for (auto newline : {"\n", "\r\n", "\r"})
    {
        if (!article_routes_and_positions(newline))
        {
            std::cerr << "Article route or original Markdown position mismatch\n";
            return 1;
        }
    }

    constexpr std::string_view blank_title = "+++\ntitle = '  '\n+++";
    if (!defaults("", 0) || !defaults("  +++\ntitle = 1", 0) || !defaults("# Body\n+++\n", 0) ||
        !defaults("+++\n+++", 7) || !defaults(blank_title, blank_title.size()) ||
        !defaults("\xef\xbb\xbf# Title", 3))
        return 1;
    const auto with_bom = read_markdown_references("\xef\xbb\xbf[link](a.md)", 3);
    if (with_bom.size() != 1 || with_bom[0].byte_offset != 3 || with_bom[0].column != 1)
        return 1;

    if (!error_at("+++", 1, 1, "closing") || !error_at("+++\ntitle = 42\n+++ ", 1, 1, "closing") ||
        !error_at("+++\r\ntitle = 42\r\n+++", 2, 9, "title") ||
        !error_at("+++\ntitle = 'ok'\nurl = []\n+++", 3, 7, "url") ||
        !error_at("+++\ntitle = '\U0001f600' !\n+++", 2, 14, ""))
        return 1;

    for (std::string_view url : {"", "../a.html", "//host/a.html", "a//b.html", "a/./b.html", "a.md",
                                 "file.html#fragment", "a?q.html", "a%20b.html", "a\\b.html", "C:/a.html",
                                 "dir./a.html", "dir /a.html", "NUL.html", "lpt\u00b2/file.html"})
        if (!error_at(std::format("+++\nurl = '{}'\n+++", url), 2, 7, "url") ||
            !error_at(std::format("+++\naliases = ['{}']\n+++", url), 2, 12, "aliases"))
            return 1;
    return 0;
}
