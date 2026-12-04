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
export void install_file(const std::filesystem::path& source, const std::filesystem::path& destination, InstallMode mode);
// Renaming a staged file preserves its identity, size and last write time.
export std::string publication_file_identity(const std::filesystem::path& path);
}
