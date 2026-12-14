module formlight.folio.article_listing;
import formlight.folio.page_head;
import formlight.folio.site_config;
import formlight.folio.article_links;
import formlight.folio.theme_pages;
import std;

namespace formlight::folio
{
namespace
{
HomeHero make_hero(const PageContext& context, std::string_view from)
{
    const auto& config = context.site.theme.hero;
    if (!config)
        return {};
    HomeHero hero;
    hero.title = config->title.value_or(context.site.title);
    hero.description = config->description.value_or(context.site.description.value_or(""));
    if (config->image)
        hero.image = context.configured_href(from, *config->image);
    if (const auto& button = config->button)
        hero.button = {button->text, context.configured_href(from, button->link)};

    hero.classes = config->full_screen ? "hero" : "hero hero-compact";
    switch (config->background.mode)
    {
    case HeroBackgroundMode::none:
        hero.background_mode = "none";
        hero.classes += " hero-tonal";
        break;
    case HeroBackgroundMode::image:
        hero.background_mode = "image";
        break;
    case HeroBackgroundMode::bing:
        hero.background_mode = "bing";
        break;
    }
    if (config->background.mode != HeroBackgroundMode::none && config->background.image)
        hero.background_image = context.configured_href(from, *config->background.image);
    return hero;
}

AuthorProfile make_profile(const PageContext& context, std::string_view from)
{
    const auto& config = context.site.theme.profile;
    if (!config)
        return {};
    AuthorProfile profile{.name = config->name, .description = config->description.value_or(""),
                          .bio = config->bio.value_or("")};
    if (config->avatar)
        profile.avatar = context.configured_href(from, *config->avatar);
    for (const auto& link : config->links)
        profile.links.push_back({link.text, context.configured_href(from, link.link)});
    return profile;
}
}

std::vector<std::string> home_page_paths(std::size_t article_count, std::size_t page_size)
{
    const auto count = article_count == 0 ? 1 : 1 + (article_count - 1) / page_size;
    std::vector<std::string> paths{"index.html"};
    for (std::size_t number = 2; number <= count; ++number)
        paths.push_back(std::format("page/{}.html", number));
    return paths;
}

ArticleCard make_card(const ListedArticle& entry, std::string_view from, const Archives& archives)
{
    const auto& page = *entry.page;
    const std::string_view description = page.description ? std::string_view(*page.description) : "";
    return {
        .href = relative_href(from, page.output_path),
        .classes = std::format("{} {}", description.empty() ? "is-compact" : "", page.star ? "is-featured" : ""),
        .date = page.date ? std::format("{:%F}", *page.date) : "",
        .minutes = entry.reading_minutes,
        .title = page.title,
        .description = description,
        .terms = archives.links(page, from),
        .star = page.star,
        .draft = page.draft
    };
}

void render_home_pages(ListingOutput output, ArticleList articles,
                       std::span<const std::string> paths, const PageContext& context, const Archives& archives)
{
    const auto size = static_cast<std::size_t>(context.site.page_size);
    for (std::size_t i = 0; i < paths.size(); ++i)
    {
        const auto& path = paths[i];
        HomePage home{
            .site_title = context.site.title,
            .description = context.site.description ? std::string_view(*context.site.description) : "",
            .hero = make_hero(context, path),
            .current = std::to_string(i + 1), .total = std::to_string(paths.size()), .paginated = paths.size() > 1,
            .browse = archives.navigation(path)
        };
        if (const auto& title = context.site.theme.feed_title)
            home.feed_title = *title;
        if (context.style.sidebar)
            home.sidebar = archives.home_sidebar(path);
        if (context.style.profile_in_intro)
            home.intro_profile = make_profile(context, path);
        else if (context.style.sidebar)
            home.sidebar.profile = make_profile(context, path);
        if (i > 0)
        {
            home.previous = std::to_string(i);
            home.previous_href = relative_href(path, paths[i - 1]);
        }
        if (i + 1 < paths.size())
        {
            home.next = std::to_string(i + 2);
            home.next_href = relative_href(path, paths[i + 1]);
        }
        const auto group = articles.first(std::min(articles.size(), size));
        for (const auto& article : group)
            home.cards.push_back(make_card(*article, path, archives));
        articles = articles.subspan(group.size());

        const auto title = i == 0 ? context.site.title : std::format("{} — 第 {} 页", context.site.title, i + 1);
        const auto head = context.page_head(path, "website");
        HtmlWriter out;
        render_home(out, home, {head, title, title, home.description, "home-page", "home"});
        output.add(path, std::move(out));
    }
}
}
