export module formlight.folio.publication:transaction;
import formlight.folio.article_pages;
import std;

namespace formlight::folio
{
export struct PublicationPlan
{
    std::vector<std::string> added;
    std::vector<std::string> retained; // Present in both publications, even if the contents changed.
    std::vector<std::string> stale;
};

struct PublicationPreflight
{
    std::filesystem::path manifest;
    bool previously_published;
    PublicationPlan plan;
};

PublicationPreflight inspect_publication(const SiteOutput& site, const std::filesystem::path& manifest,
                                         const std::filesystem::path& output_directory);
std::filesystem::file_status output_path_status(const std::filesystem::path& output, const std::filesystem::path& relative);
void commit_staged_publication(const std::filesystem::path& staging, const std::filesystem::path& output,
                               const PublicationPreflight& preflight);
std::filesystem::path begin_publication(const std::filesystem::path& output, const PublicationPreflight& preflight);
void record_staged_additions(const std::filesystem::path& staging, const PublicationPreflight& preflight);
void finish_publication(const std::filesystem::path& staging, const std::filesystem::path& manifest);
void recover_publication(const std::filesystem::path& output, const std::filesystem::path& manifest);
std::filesystem::path pending_publication_path(std::filesystem::path manifest);
}
