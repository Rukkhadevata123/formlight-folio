# Third-party sources

| Library | Upstream release archive | Archive SHA-256 | Files used |
| --- | --- | --- | --- |
| MD4C | [v0.6.0](https://github.com/mity/md4c/archive/refs/tags/v0.6.0.tar.gz) | `4d151298125a81da3b2efa2e0eed8bdb7a9318569804e4fa4d7a2375ab83ef70` | `src/md4c.c`, `src/md4c.h`, `src/md4c-html.c`, `src/md4c-html.h`, `src/entity.c`, `src/entity.h`, `LICENSE.md` |
| nlohmann/json | [v3.12.0](https://github.com/nlohmann/json/archive/refs/tags/v3.12.0.tar.gz) | `4b92eb0c06d10683f7447ce9406cb97cd4b453be18d7279320f7b2f025c10187` | `single_include/nlohmann/json.hpp`, `LICENSE.MIT` |
| toml++ | [v3.5.1](https://github.com/marzer/tomlplusplus/archive/refs/tags/v3.5.1.tar.gz) | `4821c769370a6489b6a37814f16f3769eee0f2e733a5c129d5d99e2515a95c2b` | `toml.hpp`, `LICENSE` |

The local MD4C patch exposes `opener_offset` in link and image span callbacks.
Both detail structs share the same prefix. Recheck the `markdown_references` test when updating the parser.
`md_equal_caseless` reuses the Unicode case tables for published path diagnostics.
It compares one codepoint at a time and preserves whitespace. Recheck `link_diagnostics` on parser upgrades.
The entity lookup declaration in `entity.h` uses C linkage for C++ callers.
Heading callbacks expose the first inline content offset to recognize the article title after reference definitions.
Recheck ATX, Setext and container headings with `markdown_headings` and `markdown_html`.
The local `md_html_with_callbacks` entry point lets Folio wrap the HTML renderer's event handlers
for the duration of a parse. Recheck heading markup and title placement with `markdown_html`.

List callbacks report direct task items and whether their checkbox opens a loose paragraph.
The inline text retains spacing after the task marker. Run `markdown_task_lists` on parser upgrades.

The table parser checks header width against the delimiter row before emitting table events.
Run `markdown_tables` when updating it, including headers with escaped pipes and inline spans.

`MD_FLAG_FOLIOMATH` resolves TeX spans on a single line before Markdown links and table separators.
A standalone pair of dollar signs opens a verbatim block using the existing fence/container logic.
Its code-block callback carries `fence_char == '$'` and preserves the TeX indentation.
Run `markdown_math` when updating the parser.

`MD_FLAG_FOLIOCONTAINERS` recognizes colon-fenced `tip`, `warning` and `details` containers during block
parsing. The callbacks expose the original kind and a title attribute. Only this attribute
uses MD4C's code span matcher to distinguish literal code from escaped text and entities.
Child blocks and link offsets still refer to the original input. Recheck `markdown_notices` on upgrades.

`MD_FLAG_FOLIOFOOTNOTES` recognizes full and collapsed footnote references and suppresses citations
inside image descriptions. The parser counts references at emission time and keeps definitions at stable
addresses while following references from other definitions. Recheck `markdown_footnotes` on upgrades.

The SHA-256 implementation comes from Stephan Brumme's [hash-library](https://github.com/stbrumme/hash-library)
under its included zlib license. The source snapshot before the alignment patch has SHA-256
`26cfc68c9e63c900e42d95fcbf79ef7942c626a6dd42bc4a4116f28dce4a46e4` for sha256.cpp and
`345e7b8091b7ffe34cf760ee591ab254c30f74749b522f1c2b2b56c8f804652d` for sha256.h.
The vendored implementation copies input blocks with `memcpy` so they may start at any byte alignment.

The local HTTP server uses the unmodified `httplib.h` and MIT `LICENSE` from
[cpp-httplib v0.69.0](https://github.com/yhirose/cpp-httplib/tree/22a57ffeba9f319d529ae8a1380773eaee591678).
The header SHA-256 is `f2505ecaf6e3148a4dea8be7e4edb5caf47ddfc02cc9edd7c75adca91476d05e`.
