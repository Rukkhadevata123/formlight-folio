#include "../site_fixture.hpp"

import formlight.folio.publication;

namespace
{
using namespace site_test;
using namespace formlight::folio;

void check_previous_output(const fs::path& root, bool stale)
{
    const auto source = root / "content" / "notes" / "guide.md";
    const auto output = root / "public";
    const auto parent = output / "notes";
    const auto target = parent / "guide.html";
    const auto manifest = root / ".public.folio-manifest.json";
    fs::create_directories(source.parent_path());
    write_file(source, "# Guide");
    require(publish_site(root, output).has_value(), "expected an initial publication");
    const auto original_manifest = read_bytes(manifest);
    const auto original_home = read_bytes(output / "index.html");
    if (stale)
        fs::remove(source);
    else
        write_file(source, "# Revised");

    const auto revised = build_site_output(root);
    require(revised.has_value(), "could not build revised site");
    const auto expect_plan = [&]
    {
        const auto result = plan_site_publication(*revised, output);
        require(result.has_value(), "expected a plan for an ordinary or missing previous output");
        const auto& paths = stale ? result->stale : result->retained;
        require(std::ranges::contains(paths, "notes/guide.html"), "a missing file changed the manifest classification");
    };
    const auto expect_conflict = [&](std::string_view reason)
    {
        const auto plan = plan_site_publication(*revised, output);
        const auto publish = publish_site(*revised, output);
        require(!plan && !publish, "both entry points must reject an invalid previous output");
        const auto& error = plan.error();
        require(error.contains("notes/guide.html") && error.contains(reason) && error == publish.error(),
                std::format("expected both entry points to identify the previous output, got {}", error));
        require(read_bytes(manifest) == original_manifest && read_bytes(output / "index.html") == original_home,
                "checking a previous path changed the publication");
    };

    expect_plan();
    fs::remove(target);
    expect_plan();
    fs::create_directory(target);
    write_file(target / "mine.txt", "keep directory contents");
    expect_conflict("regular file");
    require(read_bytes(target / "mine.txt") == "keep directory contents", "the replacement directory was modified");

    fs::rename(parent, root / "saved");
    expect_plan();
    write_file(parent, "blocking parent");
    expect_conflict("directory");
    require(read_bytes(parent) == "blocking parent", "the obstructing parent file was modified");
#ifndef _WIN32
    fs::remove(parent);
    const auto outside = root / "outside";
    fs::create_directory(outside);
    write_file(outside / "guide.html", "outside the output");
    fs::create_directory_symlink(outside, parent);
    expect_conflict("directory");
    fs::remove(parent);
    fs::create_directory(parent);
    fs::create_symlink(outside / "guide.html", target);
    expect_conflict("regular file");
    require(fs::is_symlink(fs::symlink_status(target)) && read_bytes(outside / "guide.html") == "outside the output",
            "the previous path or its external link target was modified");
    fs::remove(target);
    fs::create_symlink(outside / "missing", target);
    expect_conflict("regular file");
#endif
}
}

int main()
{
    try
    {
        check_previous_output(site_test::TemporarySite{}.path, false);
        check_previous_output(site_test::TemporarySite{}.path, true);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
