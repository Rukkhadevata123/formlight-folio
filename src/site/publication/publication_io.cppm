export module formlight.folio.publication_io;
import std;

namespace formlight::folio
{
export class PublicationLock
{
public:
    explicit PublicationLock(const std::filesystem::path& path);
    PublicationLock(const PublicationLock&) = delete;
    PublicationLock& operator=(const PublicationLock&) = delete;
    ~PublicationLock();

private:
    std::intptr_t handle_;
};

export enum class InstallMode { create, replace };
// The destination may already be installed. Leave the journal for a fresh preflight.
export class IncompleteFileMove : public std::filesystem::filesystem_error
{
public:
    using std::filesystem::filesystem_error::filesystem_error;
};
export void install_file(const std::filesystem::path& source, const std::filesystem::path& destination, InstallMode mode);
// Renaming a staged file preserves its identity, size and last write time.
export std::string publication_file_identity(const std::filesystem::path& path);
}
