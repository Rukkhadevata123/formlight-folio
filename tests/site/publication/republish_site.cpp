#include <nlohmann/json.hpp>
#ifndef _WIN32
#include <csignal>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/resource.h>
#include <unistd.h>
#endif
#include "../site_fixture.hpp"
#include "expected_outputs.hpp"

import formlight.folio.publication;

namespace
{
using namespace site_test;
using namespace formlight::folio;

void republish(const fs::path& root)
{
    const auto content = root / "content";
    const auto assets = root / "static";
    const auto output = root / "public";
    const auto manifest = root / ".public.folio-manifest.json";
    fs::create_directories(content / "notes");
    fs::create_directory(assets);
    write_file(content / "entry.md", "# Old home");
    write_file(content / "notes" / "old.md", "# Old name");
    write_file(assets / "obsolete", "old attachment");
    write_file(assets / "image.png", "old image");
    require(publish_site(root, output).has_value(), "first publication failed");

    const auto old_manifest = read_bytes(manifest);
    const auto old_home = read_bytes(output / "entry.html");
    write_file(output / "notes" / "mine.txt", "keep this");
    fs::rename(content / "notes" / "old.md", content / "notes" / "new.md");
    write_file(content / "entry.md", "# New home");
    fs::remove(assets / "obsolete");
    write_file(assets / "image.png", "new image");
    write_file(assets / "recreated", "new file");
    const auto expected = build_site_output(root);
    require(expected.has_value(), "could not render the revised articles");

    const auto result = publish_site(root, output);
    require(result.has_value(), "second publication failed");
    for (const auto& [name, html] : expected->pages.html_by_path)
        require(read_bytes(output / name) == html, "incorrect published HTML");
    require(read_bytes(output / "entry.html") != old_home && read_bytes(output / "image.png") == "new image",
            "retained outputs were not replaced");
    require(!fs::exists(output / "notes" / "old.html") && !fs::exists(output / "obsolete"), "stale outputs survived");
    require(read_bytes(output / "notes" / "mine.txt") == "keep this", "untracked sibling was modified");
    const auto files = nlohmann::json::parse(read_bytes(manifest));
    require(files == nlohmann::json(with_site_assets({"404.html", "archives.html", "entry.html", "image.png", "index.html", "notes/new.html", "recreated"}, expected->pages.search_index.value().path)) &&
            read_bytes(manifest) != old_manifest, "incorrect replacement manifest");

    fs::remove(output / "recreated");
    fs::remove(content / "notes" / "new.md");
    fs::remove(output / "notes" / "new.html");
    require(publish_site(root, output).has_value() && read_bytes(output / "recreated") == "new file",
            "a repeat build must restore a missing retained file and tolerate a missing stale file");
}

void republish_assets(const fs::path& root)
{
    const auto assets = root / "static/ui";
    const auto output = root / "public";
    const auto manifest = root / ".public.folio-manifest.json";
    fs::create_directory(root / "content");
    fs::create_directories(assets);
    write_file(root / "theme.toml", "[assets]\nstylesheets = ['ui/main.css']\nscripts = ['ui/main.js']");
    write_file(assets / "main.css", "abc");
    write_file(assets / "main.js", "abc");
    require(publish_site(root, output).has_value(), "asset publication failed");
    const auto original = read_bytes(manifest);
    const auto html = read_bytes(output / "index.html");
    const auto old_css = output / "ui/main.ba7816bf8f01cfea.css";
    const auto old_js = output / "ui/main.ba7816bf8f01cfea.js";
    const auto new_js = output / "ui/main.e3b0c44298fc1c14.js";
    const auto unmanaged = output / "ui/main.0123456789abcdef.css";
    write_file(unmanaged, "mine");
    write_file(assets / "main.css", "");
    fs::remove(assets / "main.js");
    const auto check_previous = [&] {
        require(!publish_site(root, output), "expected a failed rebuild");
        require(read_bytes(manifest) == original && read_bytes(output / "index.html") == html &&
                read_bytes(old_css) == "abc" && read_bytes(old_js) == "abc" && read_bytes(output / "ui/main.css") == "abc",
                "failed rebuild replaced the last successful output");
    };
    check_previous();
    write_file(assets / "main.js", "");
    write_file(new_js, "occupied");
    check_previous();
    require(read_bytes(new_js) == "occupied", "preflight modified an unmanaged script");
    fs::remove(new_js);
    require(publish_site(root, output).has_value(), "could not publish repaired assets");
    const auto files = nlohmann::json::parse(read_bytes(manifest)).get<std::vector<std::string>>();
    for (const auto* name : {"ui/main.css", "ui/main.js", "ui/main.e3b0c44298fc1c14.css", "ui/main.e3b0c44298fc1c14.js"})
        require(std::ranges::count(files, name) == 1 && read_bytes(output / name).empty(), "incorrect asset manifest");
    require(!fs::exists(old_css) && !fs::exists(old_js), "obsolete fingerprints survived");

    fs::remove(root / "theme.toml");
    fs::remove(assets / "main.css");
    require(publish_site(root, output).has_value(), "could not remove the asset configuration");
    require(!fs::exists(output / "ui/main.css") && !fs::exists(output / "ui/main.e3b0c44298fc1c14.css") &&
            !fs::exists(new_js) && fs::exists(output / "ui/main.js") && read_bytes(unmanaged) == "mine" &&
            !read_bytes(output / "index.html").contains("ui/main."), "asset cleanup changed unrelated files or kept stale URLs");
}

void check_failed_manifest_commit(const fs::path& root)
{
    const auto assets = root / "static";
    const auto output = root / "public";
    const auto manifest = root / ".public.folio-manifest.json";
    fs::create_directory(root / "content");
    fs::create_directory(assets);
    write_file(assets / "retained", "first");
    write_file(assets / "stale", "restore me");
    write_file(assets / std::string(120, 'b'), "");
    write_file(assets / std::string(120, 'c'), "");
#ifndef _WIN32
    // Long paths let the inventory exceed the largest staged asset with few files.
    std::size_t largest_file = 4096;
    for (const auto& asset : theme_assets())
        largest_file = std::max(largest_file, asset.bytes.size());
    auto deep = assets;
    for (int i = 0; i < 6; ++i)
        deep /= std::string(200, 'd');
    fs::create_directories(deep);
    const auto count = largest_file / deep.lexically_relative(assets).generic_string().size() + 1;
    for (std::size_t i = 0; i < count; ++i)
        write_file(deep / std::to_string(i), "");
#endif
    require(publish_site(root, output).has_value(), "initial publication for rollback failed");
    const auto previous = read_bytes(manifest);
    write_file(output / "mine", "user data");
    write_file(assets / "retained", "second");
    fs::remove(assets / "stale");
    fs::create_directory(assets / "new");
    const auto added = fs::path("new") / std::string(96, 'a');
    write_file(assets / added, "added");

#ifdef _WIN32
    const auto permissions = fs::status(manifest).permissions();
    fs::permissions(manifest, fs::perms::owner_read);
    const auto failed = publish_site(root, output);
    fs::permissions(manifest, permissions);
#else
    // The new inventory is longer than the previous one; the staged files and pending record fit.
    struct rlimit original{};
    require(getrlimit(RLIMIT_FSIZE, &original) == 0, "cannot read file size limit");
    const auto handler = std::signal(SIGXFSZ, SIG_IGN);
    const struct rlimit limit{previous.size(), original.rlim_max};
    require(handler != SIG_ERR && setrlimit(RLIMIT_FSIZE, &limit) == 0, "cannot set test file size limit");
    const auto failed = publish_site(root, output);
    require(setrlimit(RLIMIT_FSIZE, &original) == 0, "cannot restore file size limit");
    std::signal(SIGXFSZ, handler);
#endif
    require(!failed && std::get<std::string>(failed.error()).contains("manifest"), "expected a manifest commit failure");
    require(read_bytes(manifest) == previous && read_bytes(output / "retained") == "first" &&
            read_bytes(output / "stale") == "restore me", "failed commit did not restore the previous publication");
    require(!fs::exists(output / "new") && read_bytes(output / "mine") == "user data",
            "rollback left added outputs or changed a user file");
    require(publish_site(root, output).has_value() && read_bytes(output / added) == "added" &&
            read_bytes(output / "retained") == "second" && !fs::exists(output / "stale"),
            "publication could not retry after rollback");
}

void check_publication_lock(const fs::path& root)
{
    fs::create_directory(root / "content");
    const auto article = root / "content" / "entry.md";
    const auto output = root / "public";
    write_file(article, "# Before");
    require(publish_site(root, output).has_value(), "initial publication for the lock test failed");
    const auto before = read_bytes(output / "entry.html");
    write_file(article, "# After");

    const auto path = root / ".public.folio-manifest.json.lock";
#ifdef _WIN32
    std::ifstream held(path);
    require(held.is_open(), "could not hold the publication lock file");
    const auto busy = publish_site(root, output / ".");
    held.close();
#else
    const int fd = open(path.c_str(), O_RDWR);
    require(fd >= 0 && flock(fd, LOCK_EX | LOCK_NB) == 0, "could not hold the publication lock");
    const auto busy = publish_site(root, output / ".");
    close(fd);
#endif
    require(!busy && std::get<std::string>(busy.error()).contains("lock") && read_bytes(output / "entry.html") == before,
            "a contending writer changed the publication");
    require(publish_site(root, output).has_value() && read_bytes(output / "entry.html") != before,
            "a retry should acquire the released lock");
}
}

int main()
{
    try
    {
        republish(site_test::TemporarySite{}.path);
        republish_assets(site_test::TemporarySite{}.path);
        check_failed_manifest_commit(site_test::TemporarySite{}.path);
        check_publication_lock(site_test::TemporarySite{}.path);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
