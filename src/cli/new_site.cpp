module formlight.folio.commands;
import std;

namespace formlight::folio
{
namespace
{
namespace fs = std::filesystem;

constexpr std::string_view site_config = R"([site]
title = "Formlight Folio"
language = "zh-CN"
page_size = 20

# To use a local pack, copy it to themes/mist/ first.
# [theme]
# name = "mist"
)";

constexpr std::string_view theme_config = R"(# For editor hints, place theme.schema.json next to this file
# and put this directive on the first line: #:schema ./theme.schema.json

# Uncomment a table header together with the fields you want to override.
# [brand]
# text = "Formlight Folio"

# [layout]
# preset = "docs"
# max_width = 1440

# [appearance]
# default_palette = "forest"

# Paths are relative to static/. Only list scripts you trust.
# Root custom.css is added automatically after these stylesheets.
# [assets]
# stylesheets = ["styles/fonts.css", "styles/colors.css"]
# scripts = ["scripts/custom.js"]
)";

constexpr std::string_view first_article = R"(+++
title = "你好，Formlight Folio"
+++

# 你好，Formlight Folio

这是你的第一篇文章。
)";

void prepare_directory(const fs::path& directory, std::vector<fs::path>& created)
{
    auto path = directory.root_path();
    for (const auto& part : directory.relative_path())
    {
        path /= part;
        const auto status = fs::symlink_status(path);
        if (!fs::exists(status) && fs::create_directory(path))
            created.push_back(path);
        else if (!fs::is_directory(status))
            throw fs::filesystem_error("Expected a directory without links", path,
                                       std::make_error_code(std::errc::not_a_directory));
    }
    if (!fs::is_empty(directory))
        throw std::runtime_error("new requires an empty directory");
}
}

void create_site(const fs::path& directory)
{
    const auto root = fs::absolute(directory).lexically_normal();
    std::vector<fs::path> created;
    try
    {
        prepare_directory(root, created);
        for (const auto name : {"content", "static"})
        {
            auto path = root / name;
            if (!fs::create_directory(path))
                throw std::runtime_error("new requires an empty directory");
            created.push_back(std::move(path));
        }
        const auto write = [&](const char* name, std::string_view bytes) {
            auto path = root / name;
            std::ofstream file(path, std::ios::binary | std::ios::noreplace);
            if (!file)
                throw std::runtime_error(std::format("could not create {}", name));
            created.push_back(std::move(path));
            file << bytes;
            file.close();
            if (!file)
                throw std::runtime_error(std::format("could not write {}", name));
        };
        write("folio.toml", site_config);
        write("theme.toml", theme_config);
        write(".gitignore", "/public/\n/.public.folio-manifest.json*\n/.folio/\n");
        write("content/hello.md", first_article);
    }
    catch (...)
    {
        // Undo only entries we created. A directory with someone else's files survives.
        for (const auto& path : created | std::views::reverse)
        {
            std::error_code error;
            fs::remove(path, error);
            if (error)
                std::cerr << "folio: could not clean up " << path.string() << ": " << error.message() << '\n';
        }
        throw;
    }
    std::println("Created site. Run folio build in the site directory.");
}
}
