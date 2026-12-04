export module formlight.folio.page_head;
import formlight.folio.content_urls;
import formlight.folio.site_config;
import formlight.folio.post;
import formlight.folio.article_links;
import formlight.folio.theme_assets;
import std;

namespace formlight::folio
{
export PageHead make_page_head(const SiteConfig& site, std::string_view path, std::string_view type,
                               const std::optional<std::string>& description = {},
                               const std::optional<std::string>& image = {}, bool draft = false)
{
    PageHead head{.language = site.language, .site_title = site.title};
    for (const auto& sheet : theme_stylesheets())
        head.stylesheets.push_back(relative_href(path, sheet.output_path));
    if (draft || !site.url)
        return head;

    head.canonical_url = *site.url;
    if (path != "index.html")
        append_url_path(head.canonical_url, path);
    head.share_type = type;
    const auto& summary = description ? description : site.description;
    if (summary)
        head.share_description = *summary;
    const auto& cover = image ? image : site.share_image;
    if (cover)
        head.share_image_url = is_external_url(*cover) ? *cover : *site.url + *cover;
    return head;
}
}
