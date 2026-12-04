module;
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

module formlight.folio.output_path;
import std;

namespace formlight::folio
{
int compare_output_paths(const std::filesystem::path& left, const std::filesystem::path& right)
{
#ifdef _WIN32
    return CompareStringOrdinal(left.c_str(), -1, right.c_str(), -1, TRUE) - CSTR_EQUAL;
#else
    return left.compare(right);
#endif
}

bool is_windows_device_name(std::string_view segment)
{
    // Windows device names are reserved even when followed by a file extension.
    auto base = segment.substr(0, segment.find('.'));
    while (base.ends_with(' '))
        base.remove_suffix(1);
    std::string stem(base);
    std::ranges::transform(stem, stem.begin(), [](char c) {
        return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c;
    });
    if (stem == "con" || stem == "prn" || stem == "aux" || stem == "nul" || stem == "conin$" || stem == "conout$")
        return true;
    if (!stem.starts_with("com") && !stem.starts_with("lpt"))
        return false;
    const auto number = std::string_view(stem).substr(3);
    return (number.size() == 1 && number.front() >= '1' && number.front() <= '9') ||
           number == "\xc2\xb9" || number == "\xc2\xb2" || number == "\xc2\xb3";
}
}
