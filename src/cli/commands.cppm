export module formlight.folio.commands;
import std;
import formlight.folio.site_config;

namespace formlight::folio
{
export void create_site(const std::filesystem::path& directory);
export void build_site(std::span<const std::string> args);
export void preview_site(std::span<const std::string> args);
export void dev_site(std::span<const std::string> args);

inline constexpr char dev_directory[] = ".folio/dev";

// HTML and its revision must change together, even for requests racing a publication.
struct DevPages
{
    std::uint64_t revision;
    std::map<std::string, std::string, std::less<>> html;
};
using LivePages = std::atomic<std::shared_ptr<const DevPages>>;

void publish_drafts(const std::filesystem::path& directory, DevPages& next);
void serve_directory(const std::filesystem::path& directory, std::string_view root, std::uint16_t port,
                     const LivePages* live = nullptr);

// Option names and values borrow the command line for the duration of parsing.
class Arguments
{
  public:
    explicit Arguments(std::span<const std::string> args) : remaining_(args) {}
    bool empty() const { return remaining_.empty(); }

    std::string_view option()
    {
        const auto key = take();
        if (!seen_.insert(key).second)
            throw std::invalid_argument(std::format("duplicate option: {}", key));
        return key;
    }

    std::string_view value(std::string_view key)
    {
        if (empty() || remaining_.front().empty() || remaining_.front().starts_with('-'))
            throw std::invalid_argument(std::format("missing value for {}", key));
        return take();
    }

  private:
    std::string_view take()
    {
        const auto& token = remaining_.front();
        remaining_ = remaining_.subspan(1);
        return token;
    }

    std::span<const std::string> remaining_;
    std::set<std::string_view> seen_;
};

std::uint16_t port_argument(std::string_view text)
{
    std::uint16_t port{};
    const auto* end = text.data() + text.size();
    const auto [next, error] = std::from_chars(text.data(), end, port);
    if (error != std::errc{} || next != end || port == 0)
        throw std::invalid_argument("--port must be an integer between 1 and 65535");
    return port;
}

std::string url_argument(std::string_view value)
{
    auto url = normalize_site_url(value);
    if (!url)
        throw std::invalid_argument(std::format("--url {}", url.error()));
    return std::move(*url);
}

std::string config_message(const SiteConfigError& error)
{
    const auto path = error.source_path.generic_u8string();
    return std::format("{}({},{}): {}", std::string(path.begin(), path.end()), error.line, error.column, error.message);
}

export std::filesystem::path directory_argument(std::string_view value)
{
    if (value.starts_with('-') || value.find_first_not_of(" \t\r\n") == value.npos)
        throw std::invalid_argument("expected a directory name");
    return std::filesystem::path(std::u8string(value.begin(), value.end()));
}
}
