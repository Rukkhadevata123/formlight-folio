module formlight.folio.site_metadata;

import formlight.folio.content_urls;
import formlight.folio.html_writer;
import std;

namespace formlight::folio
{
namespace
{
constexpr std::string_view declaration = "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n";

// XML 1.0 cannot represent every TOML string, even with character references.
// Count UTF-16 units as well, for the sitemap's URL length check.
std::optional<std::size_t> xml_length(std::string_view text)
{
    std::size_t length = 0;
    while (!text.empty())
    {
        const auto lead = static_cast<unsigned char>(text.front());
        text.remove_prefix(1);
        unsigned scalar = lead;
        if (lead >= 0x80)
        {
            const auto width = std::countl_one(lead);
            if (width < 2 || width > 4 || text.size() < static_cast<std::size_t>(width - 1))
                return {};
            scalar = lead & (0x7fu >> width);
            for (int i = 1; i < width; ++i)
            {
                const auto next = static_cast<unsigned char>(text.front());
                if ((next & 0xc0) != 0x80)
                    return {};
                scalar = (scalar << 6) | (next & 0x3f);
                text.remove_prefix(1);
            }
            static constexpr unsigned minimum[]{0, 0, 0x80, 0x800, 0x10000};
            if (scalar < minimum[width] || scalar > 0x10ffff || (scalar >= 0xd800 && scalar <= 0xdfff))
                return {};
        }
        if ((scalar < 0x20 && scalar != 9 && scalar != 10 && scalar != 13) || scalar == 0xfffe || scalar == 0xffff)
            return {};
        length += scalar >= 0x10000 ? 2 : 1;
    }
    return length;
}

std::string escaped(std::string_view text)
{
    HtmlWriter out;
    out.append_html(text);
    return std::move(out).take_string();
}

std::expected<std::string, std::string> make_feed(const SiteConfig& site, ArticleList articles)
{
    const auto& description = site.description ? *site.description : site.title;
    if (!xml_length(site.title) || !xml_length(description) || !xml_length(site.language))
        return std::unexpected("feed.xml: site title, description or language contains invalid XML text");

    std::string xml(declaration);
    auto out = std::back_inserter(xml);
    std::format_to(out, "<rss version=\"2.0\">\n  <channel>\n    <title>{}</title>\n    <link>{}</link>\n"
                        "    <description>{}</description>\n    <language>{}</language>\n",
                   escaped(site.title), escaped(*site.url), escaped(description), escaped(site.language));
    for (const auto* entry : articles | std::views::take(20))
    {
        const auto& article = *entry->page;
        if (!xml_length(article.title) || (article.description && !xml_length(*article.description)))
            return std::unexpected("feed.xml: invalid XML text in " + article.output_path);
        const auto url = escaped(absolute_page_url(*site.url, article.output_path));
        std::format_to(out, "    <item>\n      <title>{}</title>\n      <link>{}</link>\n"
                            "      <guid isPermaLink=\"true\">{}</guid>\n", escaped(article.title), url, url);
        if (article.date)
            std::format_to(out, "      <pubDate>{:%a, %d %b %Y} 00:00:00 GMT</pubDate>\n", *article.date);
        if (article.description)
        {
            // Feed readers may render this text as HTML after decoding XML.
            std::format_to(out, "      <description>{}</description>\n", escaped(escaped(*article.description)));
        }
        xml += "    </item>\n";
    }
    xml += "  </channel>\n</rss>\n";
    return xml;
}

std::expected<std::string, std::string> make_sitemap(std::string_view base, std::span<const std::string> listings,
                                                      const ArticleFrontmatterByPath& pages)
{
    constexpr std::size_t max_bytes = 52'428'800;
    constexpr std::size_t max_urls = 50'000;
    const auto page_count = std::ranges::count_if(pages, [](const auto& entry) { return !entry.second.draft; });
    if (listings.size() + static_cast<std::size_t>(page_count) > max_urls)
        return std::unexpected("sitemap.xml exceeds 50000 URLs");

    std::string xml(declaration);
    xml += "<urlset xmlns=\"http://www.sitemaps.org/schemas/sitemap/0.9\">\n";
    const auto add = [&](std::string_view path, std::optional<std::chrono::year_month_day> modified = {})
        -> std::expected<void, std::string> {
        const auto url = absolute_page_url(base, path);
        if (url.size() >= 2048 && xml_length(url).value_or(2048) >= 2048)
            return std::unexpected("sitemap.xml: URL must be shorter than 2048 characters: " + url);
        std::format_to(std::back_inserter(xml), "  <url>\n    <loc>{}</loc>\n", escaped(url));
        if (modified)
            std::format_to(std::back_inserter(xml), "    <lastmod>{:%F}</lastmod>\n", *modified);
        xml += "  </url>\n";
        if (xml.size() + std::string_view("</urlset>\n").size() > max_bytes)
            return std::unexpected("sitemap.xml exceeds 50 MiB");
        return {};
    };
    for (const auto& path : listings)
        if (auto result = add(path); !result)
            return std::unexpected(std::move(result.error()));
    for (const auto& [source, page] : pages)
    {
        if (page.draft)
            continue;
        if (auto result = add(page.output_path, page.updated ? page.updated : page.date); !result)
            return std::unexpected(std::move(result.error()));
    }
    xml += "</urlset>\n";
    return xml;
}
}

std::expected<std::map<std::string, std::string>, std::string> make_site_xml(
    const SiteConfig& site, ArticleList ordered_articles, std::span<const std::string> listings,
    const ArticleFrontmatterByPath& pages)
{
    if (!xml_length(*site.url))
        return std::unexpected("site.url contains invalid XML text");
    auto sitemap = make_sitemap(*site.url, listings, pages);
    if (!sitemap)
        return std::unexpected(std::move(sitemap.error()));
    auto rss = make_feed(site, ordered_articles);
    if (!rss)
        return std::unexpected(std::move(rss.error()));
    std::map<std::string, std::string> files;
    files.emplace("sitemap.xml", std::move(*sitemap));
    files.emplace(feed_path, std::move(*rss));
    return files;
}
}
