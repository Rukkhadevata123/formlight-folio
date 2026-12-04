export module formlight.folio.output_path;
import std;

namespace formlight::folio
{
export int compare_output_paths(const std::filesystem::path& left, const std::filesystem::path& right);

export struct OutputPathLess
{
    bool operator()(const std::filesystem::path& left, const std::filesystem::path& right) const
    {
        return compare_output_paths(left, right) < 0;
    }
};

export bool is_windows_device_name(std::string_view segment);
}
