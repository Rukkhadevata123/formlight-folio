export module formlight.folio.article_listing;

import formlight.folio.link_diagnostics;
import formlight.folio.page_head;
import formlight.folio.frontmatter;
import formlight.folio.post;
import std;

namespace formlight::folio
{
export struct ListedArticle
{
    const ArticleFrontmatter* page;
    std::string sort_href;
    std::uint64_t reading_minutes{};
    std::size_t list_index{}; // Position among visible articles; unused for ordinary pages.
};

export using ArticleList = std::span<const ListedArticle* const>;

export struct ArchiveGroup
{
    std::string id;
    std::string detail_path;
    std::vector<const ListedArticle*> articles;
};

struct OrdinalLess
{
    bool operator()(std::string_view a, std::string_view b) const
    {
        // UTF-16 surrogate pairs sort before U+E000..U+FFFF in the reference theme's ordinal order.
        const auto rank = [](unsigned char byte) { return byte == 0xee || byte == 0xef ? byte + 8 : int(byte); };
        return std::ranges::lexicographical_compare(a, b, {}, rank, rank);
    }
};

export using ArchiveGroups = std::map<std::string_view, ArchiveGroup, OrdinalLess>;

// The ordered span, group names and article pointers borrow storage owned by the site build.
export struct Archives
{
    ArticleList articles;
    ArchiveGroups categories, tags;
    std::vector<const ListedArticle*> starred;
    std::vector<const ListedArticle*> uncategorized;
    explicit Archives(ArticleList ordered);
    ArticleSidebar article_sidebar(const ListedArticle& current, const PageContext& context) const;
    HomeSidebar home_sidebar(std::string_view from) const;
    ArticleTerms links(const ArticleFrontmatter& page, std::string_view from) const;
    PostNavigation post_navigation(const ListedArticle& current) const;
    BrowseNav navigation(std::string_view from, std::string_view site_root = {}) const;
    std::vector<std::string> paths() const;
};

export struct ListingOutput
{
    std::map<std::string, std::string, std::less<>>& pages;
    PublishedTargets& targets;

    void add(std::string_view path, HtmlWriter out) const
    {
        targets.add_page(std::string(path), out.view());
        pages.emplace(path, std::move(out).take_string());
    }
};

export ArticleCard make_card(const ListedArticle& entry, std::string_view from, const Archives& archives);
export std::vector<std::string> home_page_paths(std::size_t article_count, std::size_t page_size);
export void render_home_pages(ListingOutput output, ArticleList articles,
                              std::span<const std::string> paths, const PageContext& context, const Archives& archives);
export void render_archive_pages(ListingOutput output, const Archives& archives, const PageContext& context);
}
