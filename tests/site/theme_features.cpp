#include "config_fixture.hpp"
import formlight.folio.site_pages;

namespace
{
using namespace site_test;
using namespace formlight::folio;

SitePages render(const fs::path& root, std::string_view theme)
{
    const ArticleSource sources[]{
        {"a.md", "+++\ntags=['tag']\n+++\n# A"},
        {"b.md", "+++\ntags=['tag']\n+++\n# B"},
        {"c.md", "# C"}
    };
    write_config(root, theme, "theme.toml");
    const auto site = load_site_config(root);
    require(site.has_value(), "could not load feature flags");
    auto pages = build_site_pages(sources, {}, *site);
    require(pages && pages->diagnostics.empty(), "could not build pages with feature flags");
    return std::move(*pages);
}

void check(const SitePages& pages, std::string_view disabled)
{
    const auto enabled = [&](std::string_view key) { return disabled != "all" && disabled != key; };
    const bool search = enabled("search");
    const bool time = enabled("reading_time");
    require(pages.search_index.has_value() == search, "unexpected search publication");
    for (const auto& [path, html] : pages.html_by_path)
    {
        for (const auto* marker : {"data-search-open", "aria-label=\"站内搜索\"", "aria-controls=\"rf-search\"", "id=\"rf-search\"",
                                   "data-index-url", "assets/search.", "Ctrl K"})
            require(html.contains(marker) == search, std::format("{}: unexpected search state for {}", path, marker));
        require(html.contains("data-reading-progress") == enabled("reading_progress") &&
                html.contains("data-back-to-top") == enabled("back_to_top"), "incorrect scroll controls on " + path);
        if (path == "index.html" || path.starts_with("tags/"))
            require(html.contains("reading-min") == time && html.contains("tag-chip") && html.contains("class=\"meta\""),
                    "incorrect reading time or lost tags on " + path);
    }
    const auto& middle = pages.html_by_path.at("b.html");
    require(middle.contains("related-articles") == enabled("related_articles"), "incorrect related articles");
    for (const auto* marker : {"article-navigation", "rel=\"prev\"", "rel=\"next\""})
        require(middle.contains(marker) == enabled("previous_next"), "incorrect previous or next article");
    const auto& last = pages.html_by_path.at("c.html");
    require(middle.contains("article-reading-time") == time && last.contains("article-meta-bar") == time &&
            !last.contains("related-articles"), "missing reading time or empty metadata block");
    const auto& home = pages.html_by_path.at("index.html");
    const auto card = std::string_view(home).substr(home.rfind("data-folio=\"card\""));
    require(card.contains("class=\"meta\"") == time, "empty metadata on card without tags");
}

void check_features(const fs::path& root)
{
    const auto defaults = render(root, "");
    check(defaults, "");
    std::string all_off, all_on;
    for (std::string_view key : {"search", "reading_progress", "back_to_top", "related_articles", "reading_time", "previous_next"})
    {
        const auto setting = std::format("features.{} = false\n", key);
        check(render(root, setting), key);
        all_off += setting;
        all_on += std::format("features.{} = true\n", key);
    }
    check(render(root, all_off), "all");
    require(render(root, all_on).html_by_path == defaults.html_by_path, "explicit defaults changed HTML");
}
}

int main()
{
    try
    {
        check_features(TemporarySite{}.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
