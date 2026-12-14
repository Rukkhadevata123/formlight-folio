"""Assemble the same documentation site for local previews and GitHub Pages."""

from argparse import ArgumentParser
from pathlib import Path
import re
import shutil
from urllib.parse import quote


HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
REPOSITORY = "https://github.com/Rukkhadevata123/formlight-folio"

# Only these Markdown files join the guides as searchable, non-article pages.
PAGES = {
    "examples/reference/README.md": ("theme.md", "配置主题与编辑器提示"),
    "examples/reference/theme_reference.generated.md": ("theme_reference.generated.md", "theme.toml 配置参考"),
    "examples/styles/README.md": ("styles.md", "用 CSS 定制内置主题"),
    "src/theme/default/styles/README.md": ("css-variables.md", "默认主题的样式变量"),
    "docs-site/themes/beacon/README.md": ("beacon.md", "文档站的灯塔样式包"),
    "examples/themes/mist/README.md": ("mist.md", "青岚样式包"),
    "examples/themes/index/README.md": ("index-pack.md", "索引样式包"),
    "docs-site/README.md": ("docs-site.md", "构建官方文档站"),
    "tools/theme_schema_compiler/README.md": ("theme-compiler.md", "内置主题的配置 Schema"),
}
FILES = {
    "examples/reference/theme.schema.json": "theme.schema.json",
    "examples/reference/theme_example.generated.toml": "theme_example.generated.toml",
    "docs-site/themes/beacon/static/images/coast.svg": "coast.svg",
    "examples/themes/mist/preview.png": "mist.png",
    "examples/themes/index/preview.png": "index.png",
}


def guide_text(source: Path) -> str:
    def field_name(match: re.Match) -> str:
        # Allow wrapping at separators without adding spaces to copied TOML keys.
        key = match[1].replace(".", ".<wbr>").replace("_", "_<wbr>")
        return f"| <code>{key}</code>"

    # The selected READMEs use inline links. Leave fenced samples exactly as written.
    def link(match: re.Match) -> str:
        path, _, fragment = match[1].partition("#")
        if not path or ":" in path:
            return match[0]
        target = (source.parent / path).resolve(strict=True)
        key = target.relative_to(ROOT).as_posix()
        if key in PAGES:
            url = PAGES[key][0]
        elif key in FILES:
            url = FILES[key]
        elif key == "docs-site/about.md":
            url = "../about.md"
        else:
            kind = "tree" if target.is_dir() else "blob"
            url = f"{REPOSITORY}/{kind}/main/{quote(key)}"
        return f"]({url}{'#' + fragment if fragment else ''})"

    lines = source.read_text(encoding="utf-8").splitlines(keepends=True)
    fenced = False
    for i, line in enumerate(lines):
        if line.startswith("```"):
            fenced = not fenced
        elif not fenced:
            lines[i] = re.sub(r"\]\(([^)\s]+)\)", link, line)
            if source.name == "theme_reference.generated.md":
                lines[i] = re.sub(r"^\| `([a-z_]+\.[a-z_]+)`", field_name, lines[i])
    return "".join(lines)


def prepare(site: Path) -> None:
    docs = ROOT / "docs"
    site = site.resolve()
    if any(source in site.parents for source in (docs, HERE, ROOT / "examples")):
        raise ValueError("Choose a new output folder outside docs/, docs-site/ and examples/")
    site.mkdir(parents=True, exist_ok=False)
    for config in ("folio.toml", "theme.toml"):
        shutil.copyfile(HERE / config, site / config)
    shutil.copytree(docs / "content", site / "content")
    shutil.copyfile(HERE / "about.md", site / "content/about.md")
    shutil.copytree(docs / "static", site / "static")
    shutil.copytree(HERE / "themes/beacon", site / "themes/beacon")

    guides = site / "content/guides"
    for source, (page, title) in PAGES.items():
        with (guides / page).open("x", encoding="utf-8", newline="\n") as output:
            output.write(f'+++\ntitle = "{title}"\narticle = false\n+++\n\n')
            output.write(guide_text(ROOT / source))

    downloads = site / "static/guides"
    downloads.mkdir(exist_ok=True)
    for source, name in FILES.items():
        shutil.copyfile(ROOT / source, downloads / name)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path, help="A new site directory outside the input trees")
    args = parser.parse_args()
    prepare(args.directory)
