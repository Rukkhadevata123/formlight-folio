module;
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <stdio.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

module formlight.folio.publication_io;
import std;

namespace formlight::folio
{
namespace fs = std::filesystem;

PublicationLock::PublicationLock(const fs::path& path)
{
    const auto status = fs::symlink_status(path);
    if (fs::exists(status) && !fs::is_regular_file(status))
        throw fs::filesystem_error("Expected a regular publication lock", path, std::make_error_code(std::errc::invalid_argument));
#ifdef _WIN32
    const auto handle = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                                    FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
        throw fs::filesystem_error("Could not lock publication", path, {static_cast<int>(GetLastError()), std::system_category()});
    handle_ = reinterpret_cast<std::intptr_t>(handle);
#else
    const int fd = open(path.c_str(), O_RDWR | O_CREAT | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC, 0600);
    if (fd < 0)
        throw fs::filesystem_error("Could not open publication lock", path, {errno, std::generic_category()});
    struct stat info{};
    std::error_code error;
    if (fstat(fd, &info) != 0)
        error = {errno, std::generic_category()};
    else if (!S_ISREG(info.st_mode))
        error = std::make_error_code(std::errc::invalid_argument);
    else if (flock(fd, LOCK_EX | LOCK_NB) != 0)
        error = {errno, std::generic_category()};
    if (error)
    {
        close(fd);
        throw fs::filesystem_error("Could not lock publication", path, error);
    }
    handle_ = fd;
#endif
}

PublicationLock::~PublicationLock()
{
    // Keep the file in place so all contenders lock the same filesystem object.
#ifdef _WIN32
    CloseHandle(reinterpret_cast<HANDLE>(handle_));
#else
    close(static_cast<int>(handle_));
#endif
}

#ifndef _WIN32
namespace
{
// link() claims the name exclusively even on mounts that reject RENAME_NOREPLACE.
std::error_code move_with_hard_link(const fs::path& source, const fs::path& destination)
{
    if (link(source.c_str(), destination.c_str()) != 0)
        return {errno, std::generic_category()};
    if (unlink(source.c_str()) == 0)
        return {};

    const std::error_code failure(errno, std::generic_category());
    std::error_code undo_error;
    const auto status = fs::symlink_status(destination, undo_error);
    if (!undo_error && fs::is_regular_file(status) && fs::equivalent(source, destination, undo_error))
    {
        if (unlink(destination.c_str()) == 0)
            return failure;
        undo_error = {errno, std::generic_category()};
    }
    if (!undo_error)
        undo_error = std::make_error_code(std::errc::file_exists);
    throw IncompleteFileMove(std::format("Could not remove publication source ({}); could not undo its link", failure.message()),
                             source, destination, undo_error);
}
}
#endif

void install_file(const fs::path& source, const fs::path& destination, InstallMode mode)
{
#ifdef _WIN32
    if (MoveFileExW(source.c_str(), destination.c_str(), mode == InstallMode::replace ? MOVEFILE_REPLACE_EXISTING : 0))
        return;
    const std::error_code error(static_cast<int>(GetLastError()), std::system_category());
#else
    if (renameat2(AT_FDCWD, source.c_str(), AT_FDCWD, destination.c_str(), mode == InstallMode::create ? RENAME_NOREPLACE : 0) == 0)
        return;
    std::error_code error(errno, std::generic_category());
    if (mode == InstallMode::create && (error.value() == EINVAL || error.value() == EOPNOTSUPP || error.value() == ENOSYS))
    {
        error = move_with_hard_link(source, destination);
        if (!error)
            return;
    }
#endif
    throw fs::filesystem_error("Could not install publication file", source, destination, error);
}

std::string publication_file_identity(const fs::path& path)
{
#ifdef _WIN32
    const auto handle = CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                    nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
        throw fs::filesystem_error("Could not identify publication file", path, {static_cast<int>(GetLastError()), std::system_category()});
    BY_HANDLE_FILE_INFORMATION info{};
    const auto ok = GetFileInformationByHandle(handle, &info);
    const auto error = GetLastError();
    CloseHandle(handle);
    if (!ok)
        throw fs::filesystem_error("Could not identify publication file", path, {static_cast<int>(error), std::system_category()});
    if (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))
        throw fs::filesystem_error("Expected a regular publication file", path, std::make_error_code(std::errc::invalid_argument));
    return std::format("{:x}-{:x}.{:x}-{:x}.{:x}-{:x}.{:x}", info.dwVolumeSerialNumber, info.nFileIndexHigh,
                       info.nFileIndexLow, info.nFileSizeHigh, info.nFileSizeLow,
                       info.ftLastWriteTime.dwHighDateTime, info.ftLastWriteTime.dwLowDateTime);
#else
    struct stat info{};
    if (lstat(path.c_str(), &info) != 0)
        throw fs::filesystem_error("Could not identify publication file", path, {errno, std::generic_category()});
    if (!S_ISREG(info.st_mode))
        throw fs::filesystem_error("Expected a regular publication file", path, std::make_error_code(std::errc::invalid_argument));
    return std::format("{:x}-{:x}-{:x}-{:x}.{:x}", info.st_dev, info.st_ino, info.st_size,
                       info.st_mtim.tv_sec, info.st_mtim.tv_nsec);
#endif
}
}
