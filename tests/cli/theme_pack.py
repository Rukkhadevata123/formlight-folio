from pathlib import Path
import os
import re
import subprocess
import tempfile

from http_fixture import cli, free_port, request, serve, wait_for_builds


def select(site, name, scripts=False):
    config = f"[theme]\nname = '{name}'\nallow_scripts = {str(scripts).lower()}" if name else ""
    (site / "folio.toml").write_text(config, encoding="utf-8")


def create_pack(site, name):
    pack = site / "themes" / name
    assets = pack / "static"
    assets.mkdir(parents=True)
    (pack / "theme.toml").write_text(f"footer = '{name}'\n[assets]\nstylesheets=['base.css']\nscripts=['add.js']")
    (assets / "base.css").write_text(f"/* {name} */")
    (assets / "add.js").write_text(f"window.pack = '{name}';")
    (assets / "art.svg").write_text("<svg/>")
    return pack


def build(site, error=None):
    result = subprocess.run([cli, "build", "--site", site, "--strict-links"], capture_output=True)
    if error:
        assert result.returncode == 1 and error in result.stderr, (error, result.stderr)
    else:
        assert result.returncode == 0 and not result.stderr, result.stderr


def check_publication(site, first):
    public = site / "public"
    manifest = site / ".public.folio-manifest.json"
    build(site)
    original = (public / "index.html").read_bytes()
    select(site, "bay", scripts=True)
    build(site)
    current = (public / "index.html").read_bytes()
    assert b"assets/themes/bay/add." in current
    previous = manifest.read_bytes()

    def reject(detail):
        build(site, detail)
        assert manifest.read_bytes() == previous and (public / "index.html").read_bytes() == current
        assert (public / "assets/themes/bay/base.css").read_bytes() == b"/* bay */"

    select(site, "missing")
    reject(b"missing")
    select(site, "bay")
    collision = site / "static/assets/themes/bay/base.css"
    collision.parent.mkdir(parents=True)
    collision.write_text("mine")
    reject(b"conflict")
    collision.unlink()
    css = first / "static/base.css"
    css.rename(css.with_name("hidden.css"))
    reject(b"assets.stylesheets[0]")
    css.with_name("hidden.css").rename(css)
    if os.name != "nt":
        link = first / "static/escape"
        link.symlink_to(site / "content", target_is_directory=True)
        reject(b"escape")
        link.unlink()
        config = first / "theme.toml"
        config.rename(first / "saved")
        config.symlink_to(first / "saved")
        reject(b"theme.toml")
        config.unlink()
        (first / "saved").rename(config)
        (site / "themes/alias").symlink_to(first, target_is_directory=True)
        select(site, "alias")
        reject(b"alias")

    select(site, "pine")
    build(site)
    assert b"assets/themes/pine/base." in (public / "index.html").read_bytes()
    assert b"assets/themes/bay/" not in manifest.read_bytes()
    assert not (public / "assets/themes/bay/art.svg").exists()
    assert not (public / "assets/themes/pine/add.js").exists()
    select(site, None)
    build(site)
    assert (public / "index.html").read_bytes() == original
    assert b"assets/themes/" not in manifest.read_bytes()


def check_dev(site, first, second):
    port = free_port()
    log = site / "dev.log"
    select(site, "bay")
    with log.open("wb") as stream, serve("dev", site, port, "--port", str(port), log=stream):
        wait_for_builds(log, 1)
        home = request(port, "/")[2]
        css = re.search(rb"assets/themes/bay/base\.[0-9a-f]+\.css", home).group().decode()
        assert request(port, "/" + css)[2] == b"/* bay */"
        (first / "static/base.css").write_text("/* new */")
        wait_for_builds(log, 2)
        assert request(port, "/" + css)[0] == 404
        (first / "theme.toml").write_text("footer='updated pack'")
        wait_for_builds(log, 3)
        assert b"updated pack" in request(port, "/")[2]

        select(site, "pine")
        wait_for_builds(log, 4)
        good = request(port, "/")[2]
        assert b"assets/themes/pine/base." in good and b"assets/themes/bay/" not in good
        assert request(port, "/assets/themes/bay/art.svg")[0] == 404
        (second / "theme.toml").write_text("layout.max_width=42")
        assert b"layout.max_width" in wait_for_builds(log, 4, 1)
        assert request(port, "/")[2] == good
        (second / "theme.toml").write_text("footer='repaired pack'")
        wait_for_builds(log, 5, 1)
        assert b"repaired pack" in request(port, "/")[2]
        second.rename(site / "stashed")
        wait_for_builds(log, 5, 2)
        assert b"repaired pack" in request(port, "/")[2]
        select(site, "next")
        assert b"next" in wait_for_builds(log, 5, 3)
        create_pack(site, "next")
        wait_for_builds(log, 6, 3)
        assert b"assets/themes/next/base." in request(port, "/")[2]
        select(site, None)
        wait_for_builds(log, 7, 3)
        assert b"assets/themes/" not in request(port, "/")[2]
        assert request(port, "/assets/themes/next/base.css")[0] == 404


with tempfile.TemporaryDirectory() as tmp:
    site = Path(tmp) / "站点"
    (site / "content").mkdir(parents=True)
    (site / "content/read.md").write_text("# Reading")
    first = create_pack(site, "bay")
    second = create_pack(site, "pine")
    check_publication(site, first)
    check_dev(site, first, second)
