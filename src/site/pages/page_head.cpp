module formlight.folio.page_head;
import formlight.folio.article_links;
import formlight.folio.content_urls;
import formlight.folio.site_assets;
import formlight.folio.theme_pages;
import formlight.folio.theme_assets;
import std;

namespace formlight::folio
{
namespace
{
std::string output_href(std::string_view from, std::string_view target, std::string_view deployment_root)
{
    if (deployment_root.empty())
        return relative_href(from, target);
    std::string url(deployment_root);
    append_url_path(url, target);
    return url;
}
}

PageStyle::PageStyle(const ThemeOptions& options)
{
    using Layout = ThemeOptions::LayoutOptions;
    const auto& layout = options.layout;
    sidebar = layout.sidebar.value != Layout::Sidebar::value_hidden;
    profile_in_intro = layout.profile_position.value == Layout::Profile_position::value_intro;
    toc = layout.toc.value != Layout::Toc::value_hidden;
    animation = options.animation.enabled.value && options.animation.duration.value > 0;

    const auto add = [&](std::string_view name) {
        if (!classes.empty())
            classes += ' ';
        classes += name;
    };
    // Presets fill gaps only after the pack and site have both supplied their overrides.
    using Frame = ThemeOptions::AppearanceOptions::Frame;
    using List = Layout::Article_list;
    auto frame = options.appearance.frame.value;
    auto list = layout.article_list.value;
    switch (layout.preset.value)
    {
    case Layout::Preset::value_blog: break;
    case Layout::Preset::value_docs:
        add("layout-docs");
        if (!options.appearance.frame.specified)
            frame = Frame::value_outlined;
        if (!layout.article_list.specified)
            list = List::value_cards;
        break;
    case Layout::Preset::value_minimal:
        add("layout-minimal");
        if (!options.appearance.frame.specified)
            frame = Frame::value_flat;
        sidebar = sidebar && layout.sidebar.specified;
        toc = toc && layout.toc.specified;
        break;
    }
    switch (frame)
    {
    case Frame::value_flat: add("frame-flat"); break;
    case Frame::value_outlined: add("frame-outlined"); break;
    case Frame::value_raised: add("frame-raised"); break;
    }

    // One explicit position moves the other article rail to the opposite side.
    if (layout.sidebar.value == Layout::Sidebar::value_right || layout.toc.value == Layout::Toc::value_left)
        add("reverse-rails");
    // The home sidebar defaults to the right, unlike the article sidebar.
    if (layout.sidebar.specified && layout.sidebar.value == Layout::Sidebar::value_left)
        add("home-sidebar-left");
    switch (list)
    {
    case List::value_list: break;
    case List::value_grid: add("feed-grid"); break;
    case List::value_compact: add("feed-compact"); break;
    case List::value_cards: add("feed-cards"); break;
    }
    if (layout.header.value == Layout::Header::value_fixed)
        add("header-fixed");
    if (layout.header.value == Layout::Header::value_static)
        add("header-static");
    if (layout.density.value == Layout::Density::value_compact)
        add("density-compact");
    if (layout.density.value == Layout::Density::value_comfortable)
        add("density-comfortable");
    if (options.typography.font_size.specified)
        add("custom-size");
    if (options.typography.line_height.specified)
        add("custom-leading");
    if (!animation)
        add("motion-off");
    else if (options.animation.duration.specified)
        add("custom-motion");
}

std::string PageContext::configured_href(std::string_view from, const std::string& link,
                                         std::string_view deployment_root) const
{
    if (is_external_url(link))
        return link;
    const auto suffix = link.find_first_of("?#");
    auto decoded = decode_url_path(std::string_view(link).substr(0, suffix));
    if (!decoded)
        return link;
    resolve_markdown_output(*decoded, routes);
    auto url = output_href(from, *decoded, deployment_root);
    if (suffix != link.npos)
        url.append(link, suffix);
    return url;
}

BrowseNav PageContext::navigation(std::string_view from, std::span<const NavigationItem> items,
                                  std::string_view deployment_root) const
{
    BrowseNav nav;
    const auto current_href = output_href(from, from, deployment_root);
    for (const auto& item : items)
    {
        auto url = configured_href(from, item.link, deployment_root);
        const bool current = std::string_view(url).substr(0, url.find_first_of("?#")) == current_href;
        nav.links.push_back({item.text, std::move(url), current ? "page" : ""});
    }
    return nav;
}

PageHead PageContext::base_head(std::string_view path, std::string_view deployment_root) const
{
    PageHead head{.language = site.language, .site_title = site.title, .header = {.appearance = appearance.view()}};
    head.layout_classes = style.classes;
    head.preset = site.theme.options.layout.preset.value;
    head.view_transitions = style.animation;
    head.reading_progress = site.theme.options.features.reading_progress.value;
    head.back_to_top = site.theme.options.features.back_to_top.value;
    if (!search_index_path.empty())
        head.header.search_index_href = output_href(path, search_index_path, deployment_root);
    head.footer_text = site.theme.footer.value_or("");
    if (!feed_path.empty())
    {
        head.feed_url = absolute_page_url(*site.url, feed_path);
        head.feed_href = output_href(path, feed_path, deployment_root);
    }
    auto& header = head.header;
    header.home_href = output_href(path, "index.html", deployment_root);
    header.brand_text = site.theme.brand.text.value_or(site.title);
    if (site.theme.brand.image)
        header.brand_image = configured_href(path, *site.theme.brand.image, deployment_root);
    header.navigation = navigation(path, site.navigation, deployment_root);

    for (const auto& asset : assets())
    {
        if (asset.kind == ThemeAssetKind::stylesheet)
            head.stylesheets.push_back(output_href(path, asset.output_path, deployment_root));
        else if (asset.kind == ThemeAssetKind::script)
            head.scripts.push_back(output_href(path, asset.output_path, deployment_root));
    }
    if (!theme_stylesheet_path.empty())
        head.stylesheets.push_back(output_href(path, theme_stylesheet_path, deployment_root));
    for (const auto& asset : custom_assets)
    {
        auto& urls = asset.kind == SiteAsset::Kind::stylesheet ? head.stylesheets : head.scripts;
        urls.push_back(output_href(path, asset.file.path, deployment_root));
    }
    if (!favicon_path.empty())
        head.favicon_href = output_href(path, favicon_path, deployment_root);
    return head;
}

PageHead PageContext::page_head(std::string_view path, std::string_view type,
                                const std::optional<std::string>& description,
                                const std::optional<std::string>& image, bool draft) const
{
    auto head = base_head(path);
    if (draft || !site.url)
        return head;

    head.canonical_url = absolute_page_url(*site.url, path);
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
