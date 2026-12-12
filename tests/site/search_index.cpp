#include <nlohmann/json.hpp>
#include <sha256.h>
#include "site_fixture.hpp"
import formlight.folio.publication;

int main()
{
    using namespace formlight::folio;
    using namespace site_test;
    try
    {
        std::array sources{
            ArticleSource{"note.md", "+++\nurl = 'docs/deep/a b.html'\ntitle = '笔记'\ntags = ['C++']\n+++\n正文 **词条**"},
            ArticleSource{"draft.md", "+++\ndraft = true\n+++\nOnlyInPreview"},
            ArticleSource{"about.md", "+++\narticle = false\ntitle = 'About'\n+++\n[Guide](search-index.json)"}
        };
        SiteConfig config;
        config.url = "https://example.org/blog/";
        const auto formal = build_site_pages(sources, {}, config);
        const auto preview = build_site_pages(sources, {.include_drafts = true}, config);
        require(formal && preview && formal->diagnostics.empty(), "could not build visible search documents");
        const auto& index = formal->search_index.value();
        require(index.path == "search-index." + SHA256{}(index.bytes).substr(0, 16) + ".json", "wrong fingerprint");
        const auto json = nlohmann::json::parse(index.bytes);
        const auto& docs = json.at("documents");
        require(json.at("version") == 1 && docs.size() == 2 && docs[0].at("url") == "./about.html",
                "expected the ordinary page and the article in URL order");
        require(docs[1] == nlohmann::json{{"title", "笔记"}, {"tags", {"C++"}}, {"text", "正文 词条"},
                                          {"url", "./docs/deep/a%20b.html"}}, "wrong article fields");
        require(!index.bytes.contains("OnlyInPreview") && preview->search_index.value().bytes.contains("OnlyInPreview") &&
                preview->search_index.value().path != index.path, "draft visibility did not affect the search index");
        require(formal->html_by_path.at("docs/deep/a b.html").contains("data-index-url=\"../../" + index.path + "\"") &&
                formal->html_by_path.at("404.html").contains("data-index-url=\"/blog/" + index.path + "\""),
                "incorrect search URLs on nested or missing pages");

        std::ranges::reverse(sources);
        const auto reversed = build_site_pages(sources);
        require(reversed && reversed->search_index.value().bytes == index.bytes, "input order changed the search index");
        for (const auto path : index.paths())
        {
            SiteFileInputs files;
            files.static_files.emplace(path);
            const auto collision = build_site_pages(sources, {}, {}, files);
            require(!collision && std::get<std::string>(collision.error()).contains("static/" + std::string(path)),
                    "expected both search outputs to be reserved");
        }

        const TemporarySite site;
        fs::create_directory(site.path / "content");
        for (const auto& source : sources)
            write_file(site.path / "content" / source.path, source.markdown);
        const auto output = site.path / "public";
        require(publish_site(site.path, output, {.include_drafts = true}).has_value() &&
                read_bytes(output / preview->search_index.value().path) == preview->search_index.value().bytes, "preview index missing");
        require(publish_site(site.path, output).has_value(), "could not switch the same directory to formal output");
        require(read_bytes(output / "search-index.json") == index.bytes && read_bytes(output / index.path) == index.bytes &&
                !fs::exists(output / preview->search_index.value().path) && !fs::exists(output / "draft.html"),
                "formal republication retained draft data or a stale index");

        write_file(site.path / "theme.toml", "[features]\nsearch = false");
        const auto disabled = build_site_output(site.path);
        require(disabled && !disabled->pages.search_index && disabled->pages.diagnostics.size() == 1 &&
                disabled->pages.diagnostics.front().reference.target == "search-index.json",
                "unpublished search index should no longer be a link target");
        require(publish_site(*disabled, output).has_value() && !fs::exists(output / "search-index.json") &&
                !fs::exists(output / index.path), "disabling search retained an old index");
        for (const auto& [name, bytes] : formal->assets)
            if (name.starts_with("assets/search."))
                require(!fs::exists(output / name), "disabling search retained its script or stylesheet");
        write_file(site.path / "theme.toml", "");
        const auto restored = publish_site(site.path, output);
        require(restored && restored->empty() && read_bytes(output / index.path) == index.bytes &&
                read_bytes(output / index.alias) == index.bytes, "default search did not return");
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
