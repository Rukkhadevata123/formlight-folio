module formlight.folio.article_pages;
import formlight.folio.content_urls;
import formlight.folio.markdown_content;
import formlight.folio.post;
import std;

namespace formlight::folio
{
namespace
{
std::expected<ArticleFrontmatterByPath, ArticlePageError> read_article_metadata(std::span<const ArticleSource> sources)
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

const NamedLicense* effective_license(const ArticleFrontmatter& page, const License& site_license)
{
    const bool inherits = page.article && std::holds_alternative<UnspecifiedLicense>(page.license);
    return std::get_if<NamedLicense>(inherits ? &site_license : &page.license);
}

PageHead make_page_head(const SiteConfig& site, const ArticleFrontmatter& page)
{
    PageHead head{.language = site.language, .site_title = site.title};
    if (page.draft || !site.url)
        return head;

    head.canonical_url = *site.url;
    if (page.output_path != "index.html")
        append_url_path(head.canonical_url, page.output_path);
    head.share_type = page.article ? "article" : "website";
    const auto& description = page.description ? page.description : site.description;
    if (description)
        head.share_description = *description;
    const auto& image = page.share_image ? page.share_image : site.share_image;
    if (image)
        head.share_image_url = is_external_url(*image) ? *image : *site.url + *image;
    return head;
}

std::pair<std::string, std::string> render_article(const ArticleSource& source, ArticleFrontmatter metadata,
                                                   const ArticleRoutes& routes, const SiteConfig& site)
{
    auto content = read_markdown_content(source.path, source.markdown, metadata.body_offset, &routes);
    auto head = make_page_head(site, metadata);
    Post post{.title = std::move(metadata.title), .html_content = std::move(content.body_html),
              .tags = std::move(metadata.tags), .title_html = std::move(content.title_html),
              .description = std::move(metadata.description).value_or(""), .draft = metadata.draft,
              .head = std::move(head)};
    if (metadata.article && metadata.date)
        post.publication_date = std::format("{:%F}", *metadata.date);
    if (metadata.updated)
        post.updated_date = std::format("{:%F}", *metadata.updated);
    if (metadata.article)
        post.reading_minutes = std::to_string(content.reading_minutes);
    if (const auto* license = effective_license(metadata, site.license))
    {
        post.license_name = license->name;
        if (license->url)
            post.license_url = *license->url;
    }

    HtmlWriter out;
    render_post(out, post);
    return {std::move(metadata.output_path), std::move(out).take_string()};
}
}

std::expected<ArticlePages, ArticlePageError> build_article_pages(
    std::span<const ArticleSource> sources, const ArticlePageOptions& options, const SiteConfig& config)
{
    auto metadata = read_article_metadata(sources);
    if (!metadata)
        return std::unexpected(std::move(metadata.error()));
    const auto routes = make_article_routes(*metadata, options.include_drafts, options.static_files);
    if (!routes)
        return std::unexpected(routes.error());

    ArticlePages result;
    PublishedTargets published;
    for (const auto& path : options.static_files)
        published.add_file(path);
    for (const auto& path : options.additional_files)
        published.add_file(path);

    std::map<std::string_view, std::vector<MarkdownReference>> references;
    for (const auto& source : sources)
    {
        auto& article = metadata->at(source.path);
        if (article.draft && !options.include_drafts)
            continue;

        references.emplace(source.path, read_markdown_references(source.markdown, article.body_offset));
        auto [output_path, html] = render_article(source, std::move(article), *routes, config);
        published.add_page(output_path, html);
        result.html_by_path.emplace(std::move(output_path), std::move(html));
    }

    for (const auto& [path, refs] : references)
    {
        auto issues = published.check_links(*routes, path, refs, options.deployment_path);
        result.diagnostics.append_range(std::views::as_rvalue(issues));
    }
    return result;
}
}
