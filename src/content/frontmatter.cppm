export module formlight.folio.frontmatter;

import std;

namespace formlight::folio
{
export struct UnspecifiedLicense {};
export struct HiddenLicense {};
export struct NamedLicense
{
    std::string name;
    std::optional<std::string> url;
};

export using ArticleLicense = std::variant<UnspecifiedLicense, HiddenLicense, NamedLicense>;

export struct ArticleFrontmatter
{
    std::string title;
    std::string output_path;
    std::size_t body_offset; // Byte offset in the original UTF-8 file, including any BOM.
    std::optional<std::chrono::year_month_day> date{};
    std::optional<std::chrono::year_month_day> updated{};
    std::vector<std::string> tags{};
    std::vector<std::string> categories{};
    bool article = true;
    bool draft = false;
    bool star = false;
    std::vector<std::string> aliases{};
    std::optional<std::string> description;
    std::optional<std::string> share_image;
    ArticleLicense license{};
};

export struct FrontmatterError
{
    std::string source_path;
    std::size_t line;
    std::size_t column; // One-based UTF-16 code units.
    std::string message;
};

// source_path is a normalized, content-relative Markdown filename.
export std::expected<ArticleFrontmatter, FrontmatterError>
read_frontmatter(std::string_view source_path, std::string_view source);
}
