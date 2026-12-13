module formlight.folio.file_io;
import std;

namespace formlight::folio
{
std::expected<std::string, FileReadError> read_binary_file(const std::filesystem::path& path)
{
    std::ifstream input(path, std::ios::binary);
    if (!input)
        return std::unexpected(FileReadError::open);

    std::string bytes;
    std::array<char, 8192> buffer{};
    do
    {
        input.read(buffer.data(), buffer.size());
        bytes.append(buffer.data(), static_cast<std::size_t>(input.gcount()));
    } while (input);
    if (input.bad() || !input.eof())
        return std::unexpected(FileReadError::read);
    return bytes;
}

std::string utf8_path(const std::filesystem::path& path)
{
    const auto bytes = path.generic_u8string();
    return {bytes.begin(), bytes.end()};
}

std::filesystem::path native_path(std::string_view utf8)
{
    std::filesystem::path path(std::u8string(utf8.begin(), utf8.end()));
    path.make_preferred();
    return path;
}
}
