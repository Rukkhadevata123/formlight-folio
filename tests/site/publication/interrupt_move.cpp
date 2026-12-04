// Interrupt only after the selected filesystem operation has taken effect.
// Only this test executable links the interceptor.
#include "interrupt_move.hpp"
#include <filesystem>

MoveFault move_fault = MoveFault::none;
static bool stop_after(const std::filesystem::path& from, const std::filesystem::path& to)
{
    if (move_fault == MoveFault::interrupt_retire)
        return from.filename() == "a.html" && to.parent_path().filename() == "previous";
    if (move_fault == MoveFault::interrupt_add)
        return to.filename() == "first.html" && to.parent_path().filename() == "nested";
    return move_fault == MoveFault::interrupt_commit && to.filename() == ".public.folio-manifest.json";
}
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
static BOOL WINAPI move_and_interrupt(LPCWSTR from, LPCWSTR to, DWORD flags)
{
    static const auto move = reinterpret_cast<decltype(&MoveFileExW)>(
        GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "MoveFileExW"));
    const BOOL result = move(from, to, flags);
    if (result && move_fault != MoveFault::none && stop_after(from, to))
        TerminateProcess(GetCurrentProcess(), 86);
    return result;
}
extern "C" { decltype(&MoveFileExW) __imp_MoveFileExW = move_and_interrupt; }
#else
#include <cerrno>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>
extern "C" int __real_renameat2(int, const char*, int, const char*, unsigned);
extern "C" int __real_link(const char*, const char*);
extern "C" int __real_unlink(const char*);
static bool stop_after_unlink;

extern "C" int __wrap_renameat2(int oldfd, const char* from, int newfd, const char* to, unsigned flags)
{
    const bool force_link = move_fault == MoveFault::interrupt_link || move_fault == MoveFault::occupy_destination ||
                            move_fault == MoveFault::fail_source_unlink || move_fault == MoveFault::fail_both_unlinks;
    if (force_link && flags != 0 && std::filesystem::path(to).filename() == "new-a.html")
    {
        if (move_fault == MoveFault::occupy_destination)
        {
            // A user claims the name after preflight, just before our exclusive install.
            const int file = open(to, O_WRONLY | O_CREAT | O_EXCL, 0600);
            if (file < 0 || write(file, "mine", 4) != 4 || close(file) != 0)
                _exit(1);
        }
        errno = EOPNOTSUPP;
        return -1;
    }
    const auto result = __real_renameat2(oldfd, from, newfd, to, flags);
    if (result == 0 && move_fault != MoveFault::none && stop_after(from, to))
        kill(getpid(), SIGKILL);
    return result;
}

extern "C" int __wrap_link(const char* from, const char* to)
{
    const int result = __real_link(from, to);
    if (result == 0 && move_fault != MoveFault::none)
    {
        if (move_fault == MoveFault::interrupt_link && std::filesystem::path(to).filename() == "new-a.html")
            kill(getpid(), SIGKILL);
        stop_after_unlink = stop_after(from, to);
    }
    return result;
}

extern "C" int __wrap_unlink(const char* path)
{
    const std::filesystem::path name(path);
    if (name.filename() == "new-a.html" &&
        (move_fault == MoveFault::fail_both_unlinks ||
         (move_fault == MoveFault::fail_source_unlink && name.parent_path().filename() == "current")))
    {
        errno = EACCES;
        return -1;
    }
    const int result = __real_unlink(path);
    if (result == 0 && stop_after_unlink)
        kill(getpid(), SIGKILL);
    return result;
}
#endif
