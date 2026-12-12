#include "../site_fixture.hpp"
import formlight.folio.site_pages;

int main()
{
    using namespace formlight::folio;
    using site_test::require;
    try
    {
        const ArticleSource sources[]{
            {"guide.md", "+++\nurl = 'docs/guide.html'\nstar = true\ncategory = ['A','B']\n+++\n"
                         "# Guide\n\n## 安装\n\n### 安装\n\n####"},
            {"other.md", "# Other"},
            {"draft.md", "+++\ndraft = true\ncategory = ['A']\n+++"},
            {"about.md", "+++\narticle = false\n+++"}
        };
        SiteConfig site;
        site.theme.sidebar.push_back({"Guide", "guide.md?q=1#part"});
        const auto pages = build_site_pages(sources, {}, site);
        require(pages.has_value(), "failed to build article outline");
        const auto& guide = pages->html_by_path.at("docs/guide.html");
        for (auto text : {"class=\"site-sidebar card\"", "class=\"mobile-sidebar\"", "class=\"page-toc\"",
                          "class=\"mobile-toc\"", "class=\"sidebar-category\" open", "class=\"sidebar-category\">",
                          "href=\"./guide.html?q=1#part\" aria-current=\"page\"", "未分类", "未命名标题",
                          "class=\"level-3\" href=\"#%E5%AE%89%E8%A3%85-2\""})
            require(guide.contains(text), std::format("missing outline markup: {}", text));
        for (const auto* name : {"sidebar", "toc"})
        {
            const auto hook = std::format(R"(data-folio="{}")", name);
            require(guide.find(hook) != guide.rfind(hook), "both desktop and mobile outlines need styling hooks");
        }
        require(!guide.contains("sidebar-draft"), "formal sidebar exposed a draft");
        const auto& about = pages->html_by_path.at("about.html");
        require(about.contains("without-toc") && !about.contains("sidebar-category\" open"),
                "ordinary page should have no current article group");
        const auto preview = build_site_pages(sources, {.include_drafts = true}, site);
        require(preview && preview->html_by_path.at("docs/guide.html").contains("sidebar-draft"),
                "draft missing in preview sidebar");
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
