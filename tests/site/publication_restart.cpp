#include <nlohmann/json.hpp>
#include "site_fixture.hpp"
import formlight.folio.article_pages;

extern std::string_view interrupt_at;
namespace
{
using namespace site_test;
using namespace formlight::folio;
const fs::path output = "public";
const fs::path manifest = ".public.folio-manifest.json";
const fs::path pending = ".public.folio-manifest.json.pending";

void publish()
{
    const auto result = publish_site(fs::current_path(), output);
    if (!result)
        throw std::runtime_error(std::get<std::string>(result.error()));
}

void run(std::string_view phase)
{
    if (phase == "temp")
        std::cout << fs::temp_directory_path().generic_string();
    else if (phase == "setup")
    {
        fs::create_directory("content");
        write_file("content/a.md", "# A");
        write_file("content/z.md", "# Z");
        publish();
        fs::copy_file(manifest, "before.json");
        write_file(output / "mine.txt", "user bytes");
        fs::rename("content/a.md", "content/new-a.md");
        fs::rename("content/z.md", "content/new-z.md");
    }
    else if (phase.starts_with("interrupt"))
    {
        interrupt_at = phase;
        publish();
    }
    else if (phase == "verify")
    {
        require(!fs::exists(output / "a.html") && fs::exists(output / "z.html"), "wrong interruption boundary");
        require(fs::exists(output / "new-a.html") && fs::exists(output / "new-z.html"), "new pages were not installed");
        require(read_bytes(manifest) == read_bytes("before.json"), "previous manifest changed before commit");
        require(read_bytes(output / "mine.txt") == "user bytes", "unmanaged output changed during interruption");
        const auto record = read_bytes(pending);
        require(!plan_site_publication(fs::current_path(), output) && read_bytes(pending) == record,
                "preview should leave the interrupted publication available for retry");
    }
    else if (phase == "verify_link")
    {
        const auto record = nlohmann::json::parse(read_bytes(pending));
        const auto staging = output / record.at("staging").get<std::string>();
        require(fs::equivalent(staging / "current/new-a.html", output / "new-a.html"),
                "expected both names for the interrupted hard-link install");
        require(!fs::exists(output / "new-z.html") && read_bytes(manifest) == read_bytes("before.json"),
                "publication advanced past the interrupted link");
    }
    else if (phase == "link_race")
    {
        interrupt_at = phase;
        const auto result = publish_site(fs::current_path(), output);
        require(!result && read_bytes(output / "new-a.html") == "mine", "exclusive install overwrote a racing user file");
        require(!fs::exists(pending) && read_bytes(manifest) == read_bytes("before.json"),
                "failed exclusive install changed the successful manifest or left a pending record");
    }
    else if (phase == "link_undo" || phase == "link_stuck")
    {
        interrupt_at = phase;
        require(!publish_site(fs::current_path(), output), "expected the injected unlink failure");
        const bool needs_recovery = phase == "link_stuck";
        require(fs::exists(output / "new-a.html") == needs_recovery && fs::exists(pending) == needs_recovery,
                "an unfinished move must keep its journal until the link is undone");
        require(read_bytes(manifest) == read_bytes("before.json"), "unlink failure changed the successful manifest");
    }
    else if (phase == "retry")
    {
        publish();
        require(!fs::exists(output / "a.html") && !fs::exists(output / "z.html"), "stale pages survived recovery");
        const auto pages = build_article_pages_from_site(fs::current_path());
        require(pages && pages->html_by_path.size() == 2, "expected two renamed articles");
        for (const auto& [path, html] : pages->html_by_path)
            require(read_bytes(output / path) == html, "incorrect recovered page");
        require(read_bytes(output / "mine.txt") == "user bytes", "recovery changed an unmanaged file");
        require(nlohmann::json::parse(read_bytes(manifest)) == nlohmann::json::array({"new-a.html", "new-z.html"}),
                "incorrect final manifest");
        require(std::ranges::distance(fs::directory_iterator(output)) == 3, "unexpected files after recovery");
        require(!fs::exists(pending), "pending record survived a successful retry");
        for (const fs::path fresh : {"fresh-a", "fresh-b"})
        {
            require(publish_site(fs::current_path(), fresh).has_value(), "clean comparison publication failed");
            const auto inventory = "." + fresh.string() + ".folio-manifest.json";
            require(read_bytes(inventory) == read_bytes(manifest), "clean and recovered inventories differ");
            for (const auto& [path, html] : pages->html_by_path)
                require(read_bytes(fresh / path) == html, "clean and recovered HTML differ");
        }
    }
    else if (phase == "conflict")
    {
        fs::rename(output / "new-a.html", "interrupted-page");
        write_file(output / "new-a.html", "user replacement");
        fs::rename("content/new-z.md", "content/latest.md");
        const auto failed = publish_site(fs::current_path(), output);
        require(!failed && std::get<std::string>(failed.error()).contains("occupied"), "expected an unmanaged-file conflict");
        require(read_bytes(output / "new-a.html") == "user replacement" && !fs::exists(output / "new-z.html"),
                "recovery confused user data with an interrupted output");
        fs::rename(output / "new-a.html", output / "keep.html");
        publish();
        require(fs::exists(output / "latest.html") && read_bytes(output / "keep.html") == "user replacement" &&
                read_bytes(output / "mine.txt") == "user bytes" && !fs::exists(pending), "revised inputs did not recover cleanly");
    }
    else if (phase == "verify_commit")
    {
        require(fs::exists(pending) && read_bytes(manifest) != read_bytes("before.json") &&
                !fs::exists(output / "z.html"), "expected a committed publication awaiting cleanup");
    }
    else if (phase == "first_setup")
    {
        fs::create_directories("content/nested");
        write_file("content/nested/first.md", "# First");
        write_file("content/nested/second.md", "# Second");
    }
    else if (phase == "first_retry")
    {
        require(!fs::exists(manifest) && fs::exists(output / "nested/first.html") &&
                !fs::exists(output / "nested/second.html"), "wrong first-publication interruption boundary");
        publish();
        require(fs::exists(output / "nested/first.html") && fs::exists(output / "nested/second.html") &&
                !fs::exists(pending), "initial publication could not retry");
    }
    else if (phase == "invalid")
    {
        fs::create_directory("content");
        fs::create_directories(output / ".folio-build-ab");
        const auto keep = output / ".folio-build-ab" / "keep.txt";
        write_file(keep, "user directory");
        for (const auto stage : {"../public", ".folio-build-ab"})
        {
            const auto record = nlohmann::json{{"staging", stage}, {"additions", nlohmann::json::object()}}.dump();
            write_file(pending, record);
            require(!publish_site(fs::current_path(), output), "expected unsafe recovery state to be rejected");
            require(read_bytes(keep) == "user directory" && read_bytes(pending) == record,
                    "invalid recovery state caused a filesystem change");
        }
    }
    else
        throw std::runtime_error("unknown test phase");
}
}

int main(int argc, char** argv)
{
    try
    {
        if (argc != 2)
            return 1;
        run(argv[1]);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
