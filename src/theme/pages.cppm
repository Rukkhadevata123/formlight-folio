export module formlight.folio.theme_pages;

export import formlight.folio.html_writer;
export import formlight.folio.palettes;
import formlight.folio.theme_options;
import std;

namespace formlight::folio
{
export struct BrowseLink
{
    std::string name, href;
    std::string current{};
};

export struct ArticleTerms
{
    std::vector<BrowseLink> categories, tags;
};

export struct BrowseNav
{
    std::vector<BrowseLink> links;
};

export struct PaletteChoice
{
    std::string_view id, name, checked;
};

// The menu borrows palette strings from the site configuration or the built-in table.
export struct PaletteMenu
{
    std::string_view seed, mode;
    std::string ids;
    std::vector<PaletteChoice> choices;

    // All pages in a build share the menu owned by their page context.
    struct View
    {
        std::string_view seed, mode, ids;
        std::span<const PaletteChoice> choices;
    };
    View view() const & { return {seed, mode, ids, choices}; }
    View view() const && = delete;
};

export PaletteMenu make_palette_menu(std::span<const Palette> custom, std::string_view seed,
                                     std::string_view mode, bool enabled);
export PaletteMenu::View default_palette_menu();

export struct SiteHeader
{
    std::string home_href = "./index.html";
    std::string brand_text = "Formlight Folio";
    std::string brand_image;
    BrowseNav navigation;
    PaletteMenu::View appearance = default_palette_menu();
    std::string search_index_href;
};

export using LayoutPreset = ThemeOptions::LayoutOptions::Preset;

export struct PageHead
{
    std::string language = "zh-CN";
    std::string site_title;
    std::string canonical_url;
    std::string favicon_href;
    std::string footer_text, feed_url, feed_href;
    std::string share_type;
    std::string share_description;
    std::string share_image_url;
    bool noindex = false;
    std::vector<std::string> stylesheets{}, scripts{};
    SiteHeader header{};
    std::string_view layout_classes;
    LayoutPreset preset = LayoutPreset::value_blog;
    bool view_transitions = true;
    bool reading_progress = true;
    bool back_to_top = true;
};

export struct PostLink
{
    std::string href, title;
    bool draft{};
};

export struct PostNavigation
{
    PostLink previous, next;
    std::vector<PostLink> related;
};

export struct SidebarEntry
{
    std::string href, title, current;
    bool draft{};
};

export struct SidebarGroup
{
    std::string_view name;
    std::string count, current_class;
    std::vector<SidebarEntry> entries;
};

export struct ArticleSidebar
{
    SidebarGroup starred;
    std::vector<SidebarGroup> categories;
    BrowseNav shortcuts;
    bool empty() const { return categories.empty() && starred.entries.empty() && shortcuts.links.empty(); }
};

export struct PageHeading
{
    std::string level, text, href;
};

export struct Post
{
    std::string title;
    HtmlFragment html_content{};
    ArticleSidebar sidebar{};
    std::vector<PageHeading> toc{};
    ArticleTerms terms{};
    HtmlFragment title_html{};
    std::string description{};
    std::string style{};
    std::string publication_date{};
    std::string updated_date{};
    std::string reading_minutes{};
    std::string license_name{};
    std::string license_url{};
    bool draft = false;
    PageHead head{};
    PostNavigation navigation{};
    std::vector<std::string> content_scripts{};
};

export void render_post(HtmlWriter& out, const Post& post);
export struct PageLayout
{
    const PageHead& head;
    std::string_view title;
    std::string_view share_title;
    std::string_view description;
    std::string_view css_class;
    std::string_view page_type;
};

export struct ArticleCard
{
    std::string href, classes, date;
    std::string_view minutes, title, description;
    ArticleTerms terms;
    bool star, draft;
};

export struct NotFoundPage
{
    std::string home_href;
    BrowseNav browse;
};

export struct HomeHero
{
    std::string title, description, image, background_image;
    std::string_view background_mode;
    std::string classes;
    BrowseLink button{"向下阅读 ↓", "#rf-articles"};
};

export struct AuthorProfile
{
    std::string name, description, bio, avatar;
    std::vector<BrowseLink> links;
};

export struct SidebarCategory
{
    std::string_view name;
    std::string count;
    std::string href{};
};

export struct HomeSidebar
{
    AuthorProfile profile;
    std::vector<BrowseLink> starred;
    std::vector<SidebarCategory> categories;

    bool empty() const { return profile.name.empty() && starred.empty() && categories.empty(); }
};

export struct HomePage
{
    std::string_view site_title, description;
    HomeHero hero;
    AuthorProfile intro_profile;
    std::string_view feed_title = "最新文章";
    HomeSidebar sidebar;
    std::vector<ArticleCard> cards;
    std::string current, total, previous, next, previous_href, next_href;
    bool paginated;
    BrowseNav browse;
};

export struct ArchiveEntry
{
    std::string href, date;
    std::string_view title;
    bool draft;
};

export struct ArchiveSection
{
    std::string name, id;
    std::string href, detail_href, count;
    std::string_view heading_suffix{};
    bool has_dates{};
    std::vector<ArchiveEntry> entries;
};

export struct ArchivePage
{
    std::string_view heading, index_label;
    std::string home_href;
    BrowseNav browse;
    std::vector<ArchiveSection> sections;
};

export struct TagPage
{
    std::string_view name;
    std::string home_href, tags_href, count;
    BrowseNav browse;
    std::vector<ArticleCard> cards;
};

export void render_archive(HtmlWriter& out, const ArchivePage& page, const PageLayout& layout);
export void render_tag(HtmlWriter& out, const TagPage& page, const PageLayout& layout);
void render_partial_archive(HtmlWriter& out, const ArchivePage& post);
void render_partial_tag_detail(HtmlWriter& out, const TagPage& post);
void render_partial_browse_links(HtmlWriter& out, const BrowseNav& post);

export void render_not_found(HtmlWriter& out, const NotFoundPage& page, const PageLayout& layout);
void render_partial_not_found(HtmlWriter& out, const NotFoundPage& post);
export void render_home(HtmlWriter& out, const HomePage& home, const PageLayout& layout);
void render_layout(HtmlWriter& out, const PageLayout& post, const std::function<void()>& body);
void render_partial_home_intro(HtmlWriter& out, const HomePage& post);
void render_partial_home_feed(HtmlWriter& out, const HomePage& post);
void render_partial_home_hero(HtmlWriter& out, const HomePage& post);
void render_partial_home_sidebar(HtmlWriter& out, const HomeSidebar& post);
void render_partial_profile(HtmlWriter& out, const AuthorProfile& post);
void render_partial_home(HtmlWriter& out, const HomePage& post);
void render_partial_home_docs(HtmlWriter& out, const HomePage& post);
void render_partial_home_minimal(HtmlWriter& out, const HomePage& post);
void render_partial_article_card(HtmlWriter& out, const ArticleCard& post);
void render_partial_search(HtmlWriter& out, const SiteHeader& post);
void render_partial_header(HtmlWriter& out, const SiteHeader& post);
void render_partial_navigation_items(HtmlWriter& out, const BrowseNav& post);
struct ArticleLayout
{
    const Post& article;
    std::string classes;
};
void render_partial_article_layout(HtmlWriter& out, const ArticleLayout& post);
void render_partial_post(HtmlWriter& out, const Post& post);
void render_partial_toc(HtmlWriter& out, const Post& post);
void render_partial_sidebar(HtmlWriter& out, const ArticleSidebar& post);
void render_partial_sidebar_entries(HtmlWriter& out, const SidebarGroup& post);
}
