"""Assemble a standalone documentation site without changing the deployed inputs."""

from argparse import ArgumentParser
from pathlib import Path
import shutil


def prepare(site: Path) -> None:
    here = Path(__file__).resolve().parent
    examples = here.parent
    docs = examples.parent / "docs"
    reference = examples / "reference"
    site = site.resolve()
    if any(source in site.parents for source in (docs, examples)):
        raise ValueError("Choose a new output folder outside docs/ and examples/")
    site.mkdir(parents=True, exist_ok=False)
    for config in ("folio.toml", "theme.toml"):
        shutil.copyfile(here / config, site / config)
    shutil.copytree(docs / "content", site / "content")
    shutil.copyfile(here / "about.md", site / "content/about.md")
    shutil.copytree(docs / "static", site / "static")
    shutil.copytree(examples / "themes/beacon", site / "themes/beacon")

    # Reference pages remain searchable without joining the chronological guide list.
    guides = site / "content/guides"
    for source, page, title in (
        ("README.md", "theme.md", "配置主题与编辑器提示"),
        ("theme_reference.generated.md", "theme_reference.generated.md", "theme.toml 配置参考"),
    ):
        with (guides / page).open("x", encoding="utf-8", newline="\n") as output:
            output.write(f'+++\ntitle = "{title}"\narticle = false\n+++\n\n')
            output.write((reference / source).read_text(encoding="utf-8"))

    downloads = site / "static/guides"
    downloads.mkdir(exist_ok=True)
    for name in ("theme.schema.json", "theme_example.generated.toml"):
        shutil.copyfile(reference / name, downloads / name)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path, help="A new site directory outside the input trees")
    args = parser.parse_args()
    prepare(args.directory)
