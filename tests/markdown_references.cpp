import std;
import formlight.folio.markdown_references;

namespace
{
using namespace formlight::folio;

bool matches(std::string_view source, std::size_t body_offset, std::span<const MarkdownReference> expected)
{
    const auto actual = read_markdown_references(source, body_offset);
    if (actual.size() != expected.size())
    {
        std::cerr << "Expected " << expected.size() << " references, found " << actual.size() << '\n';
        return false;
    }
    for (std::size_t i = 0; i < expected.size(); ++i)
    {
        const auto& found = actual[i];
        const auto& wanted = expected[i];
        if (found.kind != wanted.kind || found.target != wanted.target || found.byte_offset != wanted.byte_offset ||
            found.line != wanted.line || found.column != wanted.column)
        {
            auto describe = [](const MarkdownReference& ref) {
                return std::format("{} '{}' at byte {} ({},{})", ref.kind == ReferenceKind::image ? "image" : "link",
                                   ref.target, ref.byte_offset, ref.line, ref.column);
            };
            std::cerr << "Reference " << i << ": expected " << describe(wanted) << ", found " << describe(found) << '\n';
            return false;
        }
    }
    return true;
}

bool check_document(std::string_view newline)
{
    constexpr std::string_view header = "+++\ntitle = '[skip](x)'\n+++\n";
    constexpr std::string_view body =
        "\u4e2d\U0001f600 [a][id] [a][id]\n"
        "[![cat](p.png)](post.md)\n\n"
        "| link |\n| --- |\n| [cell][id] |\n\n"
        "[two\nlines][id]\n\n"
        "`[code](x)` and \\[escaped](y)\n\n"
        "```md\n[fenced](z)\n```\n\n"
        "<https://example.org> www.example.com\n\n"
        "[id]: ref.md\n";
    std::string source;
    for (auto part : {header, body})
    {
        for (char c : part)
        {
            if (c == '\n')
                source += newline;
            else
                source += c;
        }
    }

    using enum ReferenceKind;
    MarkdownReference expected[] = {
        {link, "ref.md", 36, 4, 5}, {link, "ref.md", 44, 4, 13},
        {link, "post.md", 52, 5, 1}, {image, "p.png", 53, 5, 2},
        {link, "ref.md", 97, 9, 3}, {link, "ref.md", 111, 11, 1},
        {link, "https://example.org", 182, 20, 1}, {link, "http://www.example.com", 204, 20, 23}
    };
    const auto extra = newline.size() - 1;
    for (auto& reference : expected)
        reference.byte_offset += extra * (reference.line - 1);
    return matches(source, header.size() + extra * 3, expected);
}
}

int main()
{
    using namespace formlight::folio;
    if (!check_document("\n") || !check_document("\r\n") || !check_document("\r"))
        return 1;
    constexpr std::string_view footnote = "[^n]: [early](a)\n\n[later](b)[^n]\n";
    const MarkdownReference expected[] = {
        {ReferenceKind::link, "a", 6, 1, 7},
        {ReferenceKind::link, "b", 18, 3, 1}
    };
    if (!matches(footnote, 0, expected))
        return 1;
    const MarkdownReference empty_link[] = {{ReferenceKind::link, "", 0, 1, 1}};
    return matches("[here]()", 0, empty_link) && matches({}, 0, {}) ? 0 : 1;
}
