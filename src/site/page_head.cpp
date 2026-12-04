module formlight.folio.page_head;
import formlight.folio.article_links;
import formlight.folio.content_urls;
import formlight.folio.post;
import formlight.folio.theme_assets;
import std;

namespace formlight::folio
{
PageHead PageContext::base_head(std::string_view path, std::string_view deployment_root) const
{
    const auto href = [&](std::string_view output) {
        if (deployment_root.empty())
            return relative_href(path, output);
        std::string url(deployment_root);
        append_url_path(url, output);
        return url;
    };
    const auto configured_href = [&](const std::string& link) {
        if (is_external_url(link))
            return link;
        const auto suffix = link.find_first_of("?#");
        auto decoded = decode_url_path(std::string_view(link).substr(0, suffix));
        if (!decoded)
            return link;
        resolve_markdown_output(*decoded, routes);
        auto url = href(*decoded);
        if (suffix != link.npos)
            url.append(link, suffix);
        return url;
    };

    PageHead head{.language = site.language, .site_title = site.title};
    auto& header = head.header;
    header.home_href = href("index.html");
    header.brand_text = site.theme.brand.text.value_or(site.title);
    if (site.theme.brand.image)
        header.brand_image = configured_href(*site.theme.brand.image);
    const auto current_href = href(path);
    for (const auto& item : site.navigation)
    {
        auto url = configured_href(item.link);
        const bool current = std::string_view(url).substr(0, url.find_first_of("?#")) == current_href;
        header.navigation.links.push_back({item.text, std::move(url), current ? "page" : ""});
    }

    for (const auto& asset : theme_assets())
    {
        if (asset.output_path.ends_with(".css"))
            head.stylesheets.push_back(href(asset.output_path));
        else if (asset.output_path.ends_with(".js"))
            head.scripts.push_back(href(asset.output_path));
    }
    return head;
}

PageHead PageContext::page_head(std::string_view path, std::string_view type,
                                const std::optional<std::string>& description,
                                const std::optional<std::string>& image, bool draft) const
{
    auto head = base_head(path);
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
