#include <nlohmann/json.hpp>
#include "published_index.hpp"
#include "expected_outputs.hpp"

import formlight.folio.publication;

namespace
{
using namespace site_test;
using namespace formlight::folio;

std::string read_manifest(const fs::path& path)
{
    std::ifstream file(path, std::ios::binary);
    require(file.is_open(), "expected a successful output manifest");
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

void check_inventory(const fs::path& root)
{
    fs::create_directories(root / "content" / "posts");
    fs::create_directories(root / "static" / u8"图片");
    write_file(root / "content" / "posts" / "guide.md", "+++\nurl = 'docs/guide.html'\n+++\n[Missing](missing.md)");
    write_file(root / "content" / "draft.md", "+++\ndraft = true\n+++\n");
    write_file(root / "static" / "attachment", "");
    write_file(root / "static" / u8"图片/a b.png", "image");
    const SiteFileInputs inputs{.additional_files = {"feed.xml"}, .static_files = {"virtual.css"}};

    for (const auto* name : {"public", "second"})
    {
        const auto output = root / name;
        const auto site = build_site_output(root, {}, inputs);
        require(site && site->pages.diagnostics.size() == 1, "expected one broken link in the prepared site");
        require(publish_site(*site, output / ".").has_value(), "a link warning should still allow publication");
        const auto bytes = read_manifest(root / std::format(".{}.folio-manifest.json", name));
        const auto paths = nlohmann::json::parse(bytes).get<std::vector<std::string>>();
        const auto expected = with_site_assets(
            {"404.html", "archives.html", "attachment", "docs/guide.html", "index.html", "图片/a b.png"}, published_index(output));
        require(paths == expected, "expected sorted relative output paths for published articles and physical static files");

        std::vector<std::string> actual;
        for (const auto& entry : fs::recursive_directory_iterator(output))
        {
            if (entry.is_regular_file())
            {
                const auto path = entry.path().lexically_relative(output).generic_u8string();
                actual.emplace_back(path.begin(), path.end());
            }
        }
        std::ranges::sort(actual);
        require(actual == paths, "manifest and output tree differ");
    }
    require(read_manifest(root / ".public.folio-manifest.json") == read_manifest(root / ".second.folio-manifest.json"),
            "independent publications of the same inputs should produce identical manifest bytes");
}

void check_commit_failure(const fs::path& root)
{
    fs::create_directory(root / "content");
    write_file(root / "content" / "a.md", "# Article");
    const auto manifest = root / ".public.folio-manifest.json";
    const auto output = root / "public";
    fs::create_directory(output);
    write_file(manifest, "keep existing state");
    require(!publish_site(root, output) && fs::is_empty(output), "a blocked manifest must leave no installed files");
    require(read_manifest(manifest) == "keep existing state", "existing state was overwritten");

    fs::remove(manifest);
    write_file(root / "content" / "z.md", "+++\nurl = '" + std::string(300, 'z') + ".html'\n+++\n");
    require(!publish_site(root, output) && !fs::exists(manifest), "a failed page write should leave no success manifest");
    fs::remove(root / "content" / "z.md");
    fs::remove(root / "content" / "a.md");
    require(publish_site(root, output).has_value() && fs::exists(output / "index.html"), "expected the empty site home on retry");
    const auto expected = with_site_assets({"404.html", "index.html"}, published_index(output));
    require(nlohmann::json::parse(read_manifest(manifest)) == nlohmann::json(expected), "expected an empty-site manifest array");
}

void check_previous_manifest(const fs::path& root)
{
    fs::create_directory(root / "content");
    const auto manifest = root / ".public.folio-manifest.json";
    const auto output = root / "public";
    const auto check = [&](std::string_view json, std::string_view detail)
    {
        write_file(manifest, json);
        const auto result = publish_site(root, output / ".");
        require(!result, "expected preflight to stop before publication");
        const auto* error = std::get_if<std::string>(&result.error());
        require(error && error->contains(".public.folio-manifest.json") && error->contains(detail),
                std::format("expected '{}' in the error for [{}], got {}", detail, json, error ? *error : "no message"));
        require(read_manifest(manifest) == json, "preflight changed the existing manifest");
    };

    check("[", "invalid JSON");
    check(R"(["docs/../outside.txt"])", "entry 1");
    require(!fs::exists(output), "invalid state should not create the output directory");
    fs::create_directory(output);
    write_file(output / "keep.txt", "existing output");
    write_file(root / "outside.txt", "outside output");
    check(R"({"files":[]})", "array");
    check(R"(["ok.html", 1])", "entry 2");
    for (const auto path : {"../outside.txt", "a/../../outside.txt", "./a", "/outside", "", "a//b", "dir/"})
        check(nlohmann::json::array({"ok.html", path}).dump(), "entry 2");
    check(R"(["a\u0000b"])", "entry 1");
    check(R"(["guide.html","guide.html"])", "Duplicate");
    check(R"(["docs/guide.html","docs"])", "required as a directory");
#ifdef _WIN32
    for (const auto path : {"C:/outside", "..\\outside", "docs/.. /outside", "data:stream", "NUL.txt"})
        check(nlohmann::json::array({path}).dump(), "entry 1");
    check(R"(["Ä.html","ä.HTML"])", "Duplicate");
#endif
    check("[] trailing", "invalid JSON");
    check(std::string("[]\0trailing", 11), "invalid JSON");
    const auto check_valid = [&](std::string_view json)
    {
        write_file(manifest, json);
        require(publish_site(root, output).has_value(), "a valid previous manifest should allow repeat publication");
        const auto expected = with_site_assets({"404.html", "index.html"}, published_index(output));
        require(nlohmann::json::parse(read_manifest(manifest)) == nlohmann::json(expected),
                "expected an empty-site current inventory");
        // Each sample describes an independent previous publication.
        for (const auto& file : expected)
            fs::remove(output / file);
    };
#ifndef _WIN32
    check_valid(R"(["Ä.html","ä.HTML"])");
#endif
    check_valid(R"(["图片/a b.png","plain"])");
    check_valid("[]");
    require(read_manifest(output / "keep.txt") == "existing output" && read_manifest(root / "outside.txt") == "outside output",
            "preflight changed an existing file");
    fs::remove(manifest);
    fs::create_directory(manifest);
    const auto blocked = publish_site(root, output);
    require(!blocked && std::get<std::string>(blocked.error()).contains("regular output manifest"),
            "a directory at the manifest location must be reported");
#ifndef _WIN32
    fs::remove(manifest);
    fs::create_symlink(root / "outside.txt", manifest);
    const auto linked = publish_site(root, output);
    require(!linked && std::get<std::string>(linked.error()).contains("regular output manifest"),
            "the reader followed a linked manifest");
#endif
}
}

int main()
{
    try
    {
        check_inventory(site_test::TemporarySite{}.path);
        check_commit_failure(site_test::TemporarySite{}.path);
        check_previous_manifest(site_test::TemporarySite{}.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
