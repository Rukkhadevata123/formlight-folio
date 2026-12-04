// Interrupt only after the selected filesystem operation has taken effect.
// Only this test executable links the interceptor.
#include <filesystem>
#include <string_view>

std::string_view interrupt_at;
static bool stop_after(const std::filesystem::path& from, const std::filesystem::path& to)
{
    if (interrupt_at == "interrupt")
        return from.filename() == "a.html" && to.parent_path().filename() == "previous";
    if (interrupt_at == "interrupt_add")
        return to.filename() == "first.html" && to.parent_path().filename() == "nested";
    return interrupt_at == "interrupt_commit" && to.filename() == ".public.folio-manifest.json";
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
    if (result && !interrupt_at.empty() && stop_after(from, to))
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
    if (flags != 0 && std::filesystem::path(to).filename() == "new-a.html")
    {
        if (interrupt_at == "link_race")
        {
            // A user claims the name after preflight, just before our exclusive install.
            const int file = open(to, O_WRONLY | O_CREAT | O_EXCL, 0600);
            if (file < 0 || write(file, "mine", 4) != 4 || close(file) != 0)
                _exit(1);
        }
        if (interrupt_at == "interrupt_link" || interrupt_at.starts_with("link_"))
        {
            errno = EOPNOTSUPP;
            return -1;
        }
    }
    const auto result = __real_renameat2(oldfd, from, newfd, to, flags);
    if (result == 0 && !interrupt_at.empty() && stop_after(from, to))
        kill(getpid(), SIGKILL);
    return result;
}

extern "C" int __wrap_link(const char* from, const char* to)
{
    const int result = __real_link(from, to);
    if (result == 0 && !interrupt_at.empty())
    {
        if (interrupt_at == "interrupt_link" && std::filesystem::path(to).filename() == "new-a.html")
            kill(getpid(), SIGKILL);
        stop_after_unlink = stop_after(from, to);
    }
    return result;
}

extern "C" int __wrap_unlink(const char* path)
{
    const std::filesystem::path name(path);
    if (name.filename() == "new-a.html" &&
        (interrupt_at == "link_stuck" || (interrupt_at == "link_undo" && name.parent_path().filename() == "current")))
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
