module formlight.folio.site_pages;
import formlight.folio.page_head;
import formlight.folio.article_links;
import formlight.folio.markdown_content;
import formlight.folio.post;
import std;

namespace formlight::folio
{
namespace
{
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

const NamedLicense* effective_license(const ArticleFrontmatter& page, const License& site_license)
{
    const bool inherits = page.article && std::holds_alternative<UnspecifiedLicense>(page.license);
    return std::get_if<NamedLicense>(inherits ? &site_license : &page.license);
}

std::string render_article(const ArticleFrontmatter& metadata, MarkdownContent content, const SiteConfig& site)
{
    auto head = make_page_head(site, metadata.output_path, metadata.article ? "article" : "website",
                               metadata.description, metadata.share_image, metadata.draft);
    Post post{.title = metadata.title, .html_content = std::move(content.body_html),
              .tags = metadata.tags, .title_html = std::move(content.title_html),
              .description = metadata.description.value_or(""), .draft = metadata.draft,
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
    return std::move(out).take_string();
}
}

std::expected<SitePages, SitePageError> build_site_pages(
    std::span<const ArticleSource> sources, const SitePageOptions& options, const SiteConfig& config)
{
    auto metadata = read_article_metadata(sources);
    if (!metadata)
        return std::unexpected(std::move(metadata.error()));
    if (config.page_size < 1)
        return std::unexpected("site.page_size must be positive");
    const auto listed = [&](const auto& entry) {
        return entry.second.article && (!entry.second.draft || options.include_drafts);
    };
    const auto count = static_cast<std::size_t>(std::ranges::count_if(*metadata, listed));
    const auto paths = home_page_paths(count, static_cast<std::size_t>(config.page_size));
    const auto routes = make_article_routes(*metadata, options.include_drafts, options.static_files, paths);
    if (!routes)
        return std::unexpected(routes.error());

    SitePages result;
    PublishedTargets published;
    for (const auto& path : options.static_files)
        published.add_file(path);
    for (const auto& path : options.additional_files)
        published.add_file(path);

    std::vector<ListedArticle> articles;
    articles.reserve(count);
    std::map<std::string_view, std::vector<MarkdownReference>> references;
    for (const auto& source : sources)
    {
        const auto& article = metadata->at(source.path);
        if (article.draft && !options.include_drafts)
            continue;

        references.emplace(source.path, read_markdown_references(source.markdown, article.body_offset));
        auto content = read_markdown_content(source.path, source.markdown, article.body_offset, &*routes);
        if (article.article)
            articles.push_back({&article, relative_href(paths.front(), article.output_path), content.reading_minutes});
        auto html = render_article(article, std::move(content), config);
        published.add_page(article.output_path, html);
        result.html_by_path.emplace(article.output_path, std::move(html));
    }

    render_home_pages(result, published, articles, paths, config);

    for (const auto& [path, refs] : references)
    {
        auto issues = published.check_links(*routes, path, refs, options.deployment_path);
        result.diagnostics.append_range(std::views::as_rvalue(issues));
    }
    return result;
}
}
