from hashlib import sha256
from pathlib import Path
import subprocess
import tempfile
import time

from http_fixture import cli, free_port, request, serve


def snapshot(directory):
    return {
        p.relative_to(directory): (p.stat().st_mtime_ns, sha256(p.read_bytes()).digest())
        for p in directory.rglob("*") if p.is_file()
    }


def wait_for_builds(log, successes, failures=0):
    deadline = time.monotonic() + 10
    while time.monotonic() < deadline:
        output = log.read_bytes().rpartition(b"\n")[0]
        counts = output.count(b"page(s) in .folio/dev/"), output.count(b"Rebuild failed:")
        if counts == (successes, failures):
            return output
        if counts[0] > successes or counts[1] > failures:
            break
        time.sleep(0.05)
    raise AssertionError((successes, failures, output))


def check_dev(site):
    port = free_port()
    (site / "content/notes").mkdir(parents=True)
    config = site / "folio.toml"
    config.write_text(f"[site]\nurl='https://example.org/blog/'\n[server]\nport={port}")
    draft = site / "content/notes/draft.md"
    source = "+++\ndraft=true\ntitle='Hidden article'\n+++\nRevision "
    draft.write_text(source + "0")
    (site / "content/post.md").write_text("# Published")
    subprocess.run([cli, "build", "--site", site], check=True)
    public = site / "public"
    assert not (public / "notes/draft.html").exists()
    before = snapshot(public)
    manifest = site / ".public.folio-manifest.json"
    original_manifest = manifest.read_bytes()

    dev = site / ".folio/dev"
    log = site / "dev.log"
    with log.open("wb") as stream, serve("dev", site, port, log=stream):
        for path in ("/", "/search-index.json", "/notes/draft.html"):
            code, headers, body = request(port, path)
            assert code == 200 and b"Hidden article" in body, path
            assert headers["Cache-Control"] == "no-store"
        assert (dev / "notes/draft.html").is_file()
        assert request(port, "/sitemap.xml")[0] == 404

        for revision in range(1, 9):
            draft.write_text(source + str(revision))
            time.sleep(0.06)
        wait_for_builds(log, 2)
        assert b"Revision 8" in request(port, "/notes/draft.html")[2]

        good = snapshot(dev)
        draft.write_text("+++\ndraft=42\n+++")
        assert b"notes/draft.md" in wait_for_builds(log, 2, 1)
        assert snapshot(dev) == good
        assert b"Revision 8" in request(port, "/notes/draft.html")[2]
        draft.write_text(source + "9")
        wait_for_builds(log, 3, 1)
        assert b"Revision 9" in request(port, "/notes/draft.html")[2]

        config.write_text("[site]\ntitle='Renamed site'")
        wait_for_builds(log, 4, 1)
        assert b"Renamed site" in request(port, "/")[2]
        (site / "theme.toml").write_text("[hero]\ntitle='New hero'")
        wait_for_builds(log, 5, 1)
        assert b"New hero" in request(port, "/")[2]

        asset = site / "static/nested/a.txt"
        occupied = dev / "nested/a.txt"
        occupied.parent.mkdir()
        occupied.write_bytes(b"Unmanaged")
        good = snapshot(dev)
        asset.parent.mkdir(parents=True)
        asset.write_bytes(b"Blocked")
        assert b"already occupied" in wait_for_builds(log, 5, 2)
        assert snapshot(dev) == good
        occupied.unlink()
        asset.write_bytes(b"New file")
        wait_for_builds(log, 6, 2)
        assert request(port, "/nested/a.txt")[2] == b"New file"
        asset.rename(asset.with_name("b.txt"))
        draft.unlink()
        wait_for_builds(log, 7, 2)
        assert request(port, "/nested/b.txt")[2] == b"New file"
        assert request(port, "/nested/a.txt")[0] == request(port, "/notes/draft.html")[0] == 404
        assert b"Hidden article" not in request(port, "/search-index.json")[2]

    assert snapshot(public) == before
    assert manifest.read_bytes() == original_manifest


with tempfile.TemporaryDirectory() as tmp:
    check_dev(Path(tmp) / "站点 files")
