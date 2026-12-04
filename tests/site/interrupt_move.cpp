// Intercept the worker's real native rename, after the filesystem has applied it.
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
#include <signal.h>
#include <unistd.h>
extern "C" int __real_renameat2(int, const char*, int, const char*, unsigned);
extern "C" int __wrap_renameat2(int oldfd, const char* from, int newfd, const char* to, unsigned flags)
{
    const auto result = __real_renameat2(oldfd, from, newfd, to, flags);
    if (result == 0 && !interrupt_at.empty() && stop_after(from, to))
        kill(getpid(), SIGKILL);
    return result;
}
#endif
