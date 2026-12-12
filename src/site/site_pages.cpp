module formlight.folio.site_pages;
import formlight.folio.asset_files;
import formlight.folio.site_files;
import formlight.folio.page_head;
import formlight.folio.site_metadata;
import formlight.folio.article_listing;
import formlight.folio.article_links;
import formlight.folio.content_urls;
import formlight.folio.markdown_content;
import formlight.folio.theme_pages;
import formlight.folio.theme_assets;
import formlight.folio.source_text;
import std;

namespace formlight::folio
{
namespace
{
constexpr std::string_view not_found_path = "404.html";

PaletteMenu site_palette_menu(const ThemeConfig& theme)
{
    const auto& appearance = theme.options.appearance;
    using Mode = ThemeOptions::AppearanceOptions::Mode;
    std::string_view mode;
    switch (appearance.mode.value)
    {
        case Mode::value_system: break;
        case Mode::value_light: mode = "light"; break;
        case Mode::value_dark: mode = "dark"; break;
    }
    return make_palette_menu(theme.palettes, appearance.default_palette.value, mode, appearance.show_palette_picker.value);
}

std::string deployment_root(const SiteConfig& site, const SiteBuildOptions& options)
{
    if (site.url && !options.include_drafts)
        return site_url_path(*site.url);

    std::string root;
    append_url_path(root, options.deployment_path);
    return root;
}

HtmlWriter not_found_html(const PageContext& context, std::string root, const Archives& archives)
{
    // A host serves this page at arbitrary depths. Avoid a protocol-relative URL.
    if (root.starts_with("//"))
        root.insert(0, "/.");
    const NotFoundPage page{root + "index.html", archives.navigation(not_found_path, root)};
    auto head = context.base_head(not_found_path, root);
    head.noindex = true;
    const auto title = std::format("404 · 页面未找到 — {}", context.site.title);
    HtmlWriter out;
    render_not_found(out, page, {head, title, {}, {}, "not-found-shell", "404"});
    return out;
}

std::expected<ArticleFrontmatterByPath, SitePageError> read_article_metadata(std::span<const ArticleSource> sources)
{
    ArticleFrontmatterByPath metadata;
    for (const auto& source : sources)
    {
        auto article = read_frontmatter(source.path, source.markdown);
        if (!article)
            return std::unexpected(std::move(article.error()));
        if (!metadata.try_emplace(source.path, std::move(*article)).second)
            return std::unexpected(std::format("Duplicate article source '{}'", source.path));
    }
    return metadata;
}

struct SourcePage
{
    const ArticleSource& source;
    ListedArticle listing;
    MarkdownContent content;
};

// The returned pointers borrow the completed page collection.
std::vector<ListedArticle*> order_articles(std::span<SourcePage> pages)
{
    std::vector<ListedArticle*> ordered;
    for (auto& entry : pages)
        if (entry.listing.page->article)
            ordered.push_back(&entry.listing);
    std::ranges::sort(ordered, [](const ListedArticle* a, const ListedArticle* b) {
        if (a->page->date != b->page->date)
            return a->page->date > b->page->date;
        return a->sort_href < b->sort_href;
    });

    for (std::size_t i = 0; i < ordered.size(); ++i)
        ordered[i]->list_index = i;
    return ordered;
}

const NamedLicense* effective_license(const ArticleFrontmatter& page, const License& site_license)
{
    const bool inherits = page.article && std::holds_alternative<UnspecifiedLicense>(page.license);
    return std::get_if<NamedLicense>(inherits ? &site_license : &page.license);
}

std::string render_article(const ListedArticle& entry, MarkdownContent content,
                           const PageContext& context, const Archives& archives)
{
    const auto& metadata = *entry.page;
    auto head = context.page_head(metadata.output_path, metadata.article ? "article" : "website",
                                  metadata.description, metadata.share_image, metadata.draft);
    Post post{.title = metadata.title, .html_content = std::move(content.body_html),
              .sidebar = context.style.sidebar ? archives.article_sidebar(entry, context) : ArticleSidebar{},
              .terms = archives.links(metadata, metadata.output_path), .title_html = std::move(content.title_html),
              .description = metadata.description.value_or(""), .style = metadata.style.value_or(""),
              .reading_minutes = entry.reading_minutes, .draft = metadata.draft, .head = std::move(head),
              .navigation = archives.post_navigation(entry, context.site.theme.options.features)};
    for (const auto& asset : context.assets())
        if (asset.kind == ThemeAssetKind::content_script)
            post.content_scripts.push_back(relative_href(metadata.output_path, asset.output_path));
    if (context.style.toc)
    {
        for (auto& heading : make_table_of_contents(content.headings))
        {
            if (trim_unicode_space(heading.text).empty())
                heading.text = "未命名标题";
            post.toc.push_back({std::to_string(heading.level), std::move(heading.text), std::move(heading.href)});
        }
    }
    if (metadata.article && metadata.date)
        post.publication_date = std::format("{:%F}", *metadata.date);
    if (metadata.updated)
        post.updated_date = std::format("{:%F}", *metadata.updated);
    if (const auto* license = effective_license(metadata, context.site.license))
    {
        post.license_name = license->name;
        if (license->url)
            post.license_url = *license->url;
    }

    HtmlWriter out;
    render_post(out, post);
    return std::move(out).take_string();
}
}

std::expected<SitePages, SitePageError> build_site_pages(
    std::span<const ArticleSource> sources, const SiteBuildOptions& options, const SiteConfig& config,
    const SiteFileInputs& files)
{
    if (config.pack || !config.theme.assets.stylesheets.empty() || !config.theme.assets.scripts.empty())
        return std::unexpected("Use build_site_output to load configured assets from static/");
    return render_site_pages(sources, options, config, files, {});
}

std::expected<SitePages, SitePageError> render_site_pages(
    std::span<const ArticleSource> sources, const SiteBuildOptions& options, SiteConfig config,
    const SiteFileInputs& files, std::vector<SiteAsset> custom_assets)
{
    if (options.url_override)
        config.url = options.url_override;
    const auto root = deployment_root(config, options);
    const auto mount = local_host_path(root, "/");
    if (!mount)
        return std::unexpected(std::format("deployment path {}", mount.error()));

    auto metadata = read_article_metadata(sources);
    if (!metadata)
        return std::unexpected(std::move(metadata.error()));
    if (config.page_size < 1)
        return std::unexpected("site.page_size must be positive");
    const auto routes = collect_article_routes(*metadata);
    const auto& features = config.theme.options.features;
    std::vector<SourcePage> pages;
    for (const auto& source : sources)
    {
        const auto& page = metadata->at(source.path);
        if (page.draft && !options.include_drafts)
            continue;
        auto content = read_markdown_content(source.path, source.markdown, page.body_offset, &routes);
        ListedArticle listing{&page, relative_href("index.html", page.output_path)};
        if (page.article && features.reading_time.value)
            listing.reading_minutes = std::to_string(content.reading_minutes);
        pages.push_back({source, std::move(listing), std::move(content)});
    }

    SitePages result;
    result.custom_assets = std::move(custom_assets);
    std::string_view search_index_path;
    if (features.search.value)
    {
        std::vector<SearchDocument> documents;
        documents.reserve(pages.size());
        for (const auto& [source, entry, content] : pages)
            documents.push_back({entry.page->title, content.search_text, entry.sort_href, entry.page->tags});
        result.search_index = make_search_index(std::move(documents));
        search_index_path = result.search_index->path;
    }
    std::string_view theme_stylesheet_path;
    auto colors = palette_css(config.theme.palettes);
    if (!colors)
        return std::unexpected(std::move(colors.error()));
    PageStyle style(config.theme.options);
    auto css = theme_css(config.theme.options) + std::move(*colors);
    // Cross-document transitions are controlled by an at-rule, outside selector scope.
    if (!style.animation)
        css += "@view-transition { navigation: none; }\n";
    if (!css.empty())
    {
        result.theme_stylesheet = fingerprint_file("assets/theme.css", std::move(css));
        theme_stylesheet_path = result.theme_stylesheet->path;
    }

    const auto ordered = order_articles(pages);
    const Archives archives(ordered);
    const auto home_paths = home_page_paths(ordered.size(), static_cast<std::size_t>(config.page_size));
    const bool publish_metadata = config.url && !options.include_drafts;
    const PageContext context{
        .site = config, .routes = routes, .appearance = site_palette_menu(config.theme),
        .style = std::move(style),
        .search_index_path = search_index_path,
        .feed_path = publish_metadata ? feed_path : "",
        .theme_stylesheet_path = theme_stylesheet_path,
        .custom_assets = result.custom_assets,
        .favicon_path = find_static_file(files.static_files, "favicon.svg"),
    };

    std::vector<std::string> generated;
    const ListingOutput listings{result.html_by_path, generated};
    render_home_pages(listings, ordered, home_paths, context, archives);
    render_archive_pages(listings, archives, context);
    if (publish_metadata)
    {
        auto xml = make_site_xml(config, ordered, generated, *metadata);
        if (!xml)
            return std::unexpected(std::move(xml.error()));
        result.xml_by_path = std::move(*xml);
    }
    listings.add(not_found_path, not_found_html(context, root, archives));

    PublishedTargets published;
    result.for_each_generated_resource([&](std::string_view path, std::string_view) {
        generated.emplace_back(path);
        published.add_file(std::string(path));
    });
    std::vector<std::string_view> theme_paths;
    for (const auto& asset : context.assets())
    {
        theme_paths.push_back(asset.source_path);
        theme_paths.push_back(asset.output_path);
        result.assets.emplace(asset.output_path, asset.bytes);
        published.add_file(std::string(asset.output_path));
    }
    if (auto valid = validate_output_paths(*metadata, options.include_drafts, files.static_files, generated, theme_paths); !valid)
        return std::unexpected(std::move(valid.error()));

    std::map<std::string_view, std::vector<MarkdownReference>> references;
    for (auto& [source, entry, content] : pages)
    {
        const auto& article = *entry.page;
        references.emplace(source.path, read_markdown_references(source.markdown, article.body_offset));
        auto html = render_article(entry, std::move(content), context, archives);
        result.html_by_path.emplace(article.output_path, std::move(html));
    }

    for (const auto& [path, html] : result.html_by_path)
        published.add_page(path, html);
    for (const auto& path : files.static_files)
        published.add_file(path);
    for (const auto& path : files.additional_files)
        published.add_file(path);

    for (const auto& [path, refs] : references)
    {
        auto issues = published.check_links(routes, path, refs, *mount);
        result.diagnostics.append_range(std::views::as_rvalue(issues));
    }
    return result;
}
}
