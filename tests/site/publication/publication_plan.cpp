#include "published_index.hpp"
#include "expected_outputs.hpp"

import formlight.folio.publication;

namespace
{
using namespace site_test;
using namespace formlight::folio;
using Paths = std::vector<std::string>;

void check_renamed_article(const fs::path& root)
{
    const auto content = root / "content";
    const auto assets = root / "static";
    const auto output = root / "public";
    const auto manifest = root / ".public.folio-manifest.json";
    fs::create_directories(content / "notes");
    fs::create_directory(assets);
    write_file(content / "notes" / "old.md", "# Guide");
    write_file(content / "draft.md", "+++\ndraft = true\n+++\n");
    write_file(assets / u8"图.png", "old image");
    const SiteFileInputs inputs{.additional_files = {"feed.xml"}, .static_files = {"virtual.css"}};

    const auto initial = build_site_output(root, {}, inputs);
    require(initial.has_value(), "could not build initial site");
    const auto first = plan_site_publication(*initial, output);
    require(first.has_value(), "could not plan initial publication");
    require(!fs::exists(output) && !fs::exists(manifest), "planning an initial publication wrote to disk");
    require(publish_site(*initial, output).has_value(), "expected an initial publication");
    const auto old_index = published_index(output);
    require(first->added == with_site_assets({"404.html", "archives.html", "index.html", "notes/old.html", "图.png"}, old_index) &&
            first->retained.empty() && first->stale.empty(), "first plan should add only files that will be published");

    const auto original_manifest = read_bytes(manifest);
    fs::rename(content / "notes" / "old.md", content / "notes" / "new.md");
    write_file(assets / u8"图.png", "new image");
    write_file(output / "notes" / "mine.txt", "keep me");
    const auto renamed = build_site_output(root, {}, inputs);
    require(renamed.has_value(), "could not build renamed article");
    const auto plan = plan_site_publication(*renamed, output / ".");
    require(plan && plan->added == Paths{"notes/new.html", renamed->pages.search_index.value().path} &&
            plan->stale == Paths{"notes/old.html", old_index},
            "renaming should replace the article and the fingerprinted index");
    require(plan->retained == with_site_assets({"404.html", "archives.html", "index.html", "图.png"}),
            "a changed static file still retains its published path");
    require(fs::exists(output / "notes" / "old.html") && !fs::exists(output / "notes" / "new.html") &&
            read_bytes(output / "notes" / "mine.txt") == "keep me" && read_bytes(output / u8"图.png") == "old image" &&
            read_bytes(manifest) == original_manifest, "planning modified the previous publication");

    write_file(manifest, R"(["../escape"])");
    const auto invalid = plan_site_publication(*renamed, output);
    require(!invalid && invalid.error().contains("entry 1"), "planning must validate the previous manifest");
}

void check_case_only_change(const fs::path& root)
{
    fs::create_directory(root / "content");
    write_file(root / "content" / "guide.md", "+++\nurl = 'notes/Guide.html'\n+++\n");
    const auto output = root / "public";
    require(publish_site(root, output).has_value(), "expected an initial publication");
    const auto old_index = published_index(output);
    write_file(root / "content" / "guide.md", "+++\nurl = 'notes/guide.html'\n+++\n");
    const auto renamed = build_site_output(root);
    require(renamed.has_value(), "could not build case-only change");
    const auto plan = plan_site_publication(*renamed, output);
    require(plan.has_value(), "expected a plan for a case-only change");
#ifdef _WIN32
    require(plan->retained == with_site_assets({"404.html", "archives.html", "index.html", "notes/guide.html"}) &&
            plan->added == Paths{renamed->pages.search_index.value().path} && plan->stale == Paths{old_index},
            "Windows should retain the path with its current spelling");
#else
    require(plan->added == Paths{"notes/guide.html", renamed->pages.search_index.value().path} &&
            plan->stale == Paths{"notes/Guide.html", old_index} &&
            plan->retained == with_site_assets({"404.html", "archives.html", "index.html"}),
            "Linux should distinguish case-only output changes");
#endif
}

void check_occupied_addition(const fs::path& root)
{
    const auto content = root / "content";
    const auto output = root / "public";
    const auto manifest = root / ".public.folio-manifest.json";
    fs::create_directories(content / "notes");
    write_file(content / "entry.md", "# First publication");
    require(publish_site(root, output).has_value(), "expected an initial publication");
    const auto old_index = published_index(output);
    const auto old_page = read_bytes(output / "entry.html");
    const auto old_manifest = read_bytes(manifest);

    fs::create_directory(output / "notes");
    const auto target = output / "notes" / "guide.html";
    write_file(target, "user file");
    write_file(content / "notes" / "guide.md", "# Guide");
    write_file(content / "entry.md", "# Revised");
    const auto revised = build_site_output(root);
    require(revised.has_value(), "could not build revised site");
    const auto expect_conflict = [&](std::string_view reason)
    {
        const auto preview = plan_site_publication(*revised, output);
        const auto publish = publish_site(*revised, output);
        require(!preview && !publish, "an occupied addition must block both preview and publication");
        const auto& error = preview.error();
        require(error.contains("notes/guide.html") && error.contains(reason) && error == publish.error(),
                std::format("expected the same path-specific conflict from both entry points, got {}", error));
        require(read_bytes(manifest) == old_manifest && read_bytes(output / "entry.html") == old_page,
                "preflight changed the previous publication");
    };
    expect_conflict("occupied");
    require(read_bytes(target) == "user file", "the untracked file was altered");

    fs::rename(target, output / "notes" / "mine.txt");
    const auto clear = plan_site_publication(*revised, output);
    require(clear && clear->added == Paths{"notes/guide.html", revised->pages.search_index.value().path} &&
            clear->stale == Paths{old_index} &&
            clear->retained == with_site_assets({"404.html", "archives.html", "entry.html", "index.html"}),
            "a sibling user file should leave the addition available");
    fs::create_directory(target);
    expect_conflict("occupied");
    fs::remove(target);

    fs::rename(output / "notes", output / "saved");
    write_file(output / "notes", "parent file");
    expect_conflict("directory");
    require(read_bytes(output / "notes") == "parent file", "the obstructing parent was altered");
#ifndef _WIN32
    fs::remove(output / "notes");
    fs::create_directory_symlink(output / "saved", output / "notes");
    expect_conflict("directory");
    fs::remove(output / "notes");
    fs::rename(output / "saved", output / "notes");
    fs::create_symlink(root / "missing", target);
    expect_conflict("occupied");
    require(fs::is_symlink(fs::symlink_status(target)), "the dangling link was replaced");
#endif
}
}

int main()
{
    try
    {
        check_renamed_article(site_test::TemporarySite{}.path);
        check_case_only_change(site_test::TemporarySite{}.path);
        check_occupied_addition(site_test::TemporarySite{}.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
