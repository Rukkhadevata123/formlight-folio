module formlight.folio.article_pages;
import formlight.folio.markdown_content;
import formlight.folio.post;
import std;

namespace formlight::folio
{
namespace
{
std::string render_article(const ArticleSource& source, ArticleFrontmatter& metadata, const ArticleRoutes& routes)
{
    auto content = read_markdown_content(source.path, source.markdown, metadata.body_offset, &routes);
    const Post post{.title = std::move(metadata.title), .html_content = std::move(content.body_html),
                    .tags = std::move(metadata.tags), .title_html = std::move(content.title_html)};
    HtmlWriter out;
    render_post(out, post);
    return std::move(out).take_string();
}
}

std::expected<ArticlePages, ArticlePageError> build_article_pages(
    std::span<const ArticleSource> sources, ArticlePageOptions options)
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
    const auto routes = make_article_routes(metadata, options.include_drafts);
    if (!routes)
        return std::unexpected(routes.error());

    ArticlePages result;
    PageAnchors anchors;
    auto published = std::move(options.additional_files);
    std::map<std::string_view, std::vector<MarkdownReference>> references;
    for (const auto& source : sources)
    {
        auto& article = metadata.at(source.path);
        if (article.draft && !options.include_drafts)
            continue;
        auto html = render_article(source, article, *routes);
        anchors.emplace(article.output_path, read_html_anchors(html));
        published.insert(article.output_path);
        result.html_by_path.emplace(article.output_path, std::move(html));
        references.emplace(source.path, read_markdown_references(source.markdown, article.body_offset));
    }

    for (const auto& [path, refs] : references)
    {
        auto issues = check_link_targets(*routes, published, path, refs, options.deployment_path, anchors);
        result.diagnostics.append_range(std::views::as_rvalue(issues));
    }
    return result;
}
}
