from pathlib import Path
import subprocess
import tempfile
from urllib.parse import quote

from http_fixture import cli, free_port, request, serve


def check_file(port, path, file, mime, status=200):
    expected = file.read_bytes()
    for method in ("GET", "HEAD"):
        code, headers, body = request(port, path, method)
        assert code == status, (method, path, code)
        assert headers.get_content_type() == mime, (path, headers)
        assert int(headers["Content-Length"]) == len(expected), path
        assert body == (expected if method == "GET" else b""), (method, path)


def check_preview(site):
    port = free_port()
    (site / "content").mkdir(parents=True)
    (site / "folio.toml").write_text(f"[site]\nurl='https://example.org/blog/'\n[server]\nport={port}")
    post = site / "content/星 图.md"
    post.write_text("# Article")
    styles = site / "static/样 式"
    styles.mkdir(parents=True)
    (styles / "a.css").write_bytes(b"abc")
    (styles / "b.js").write_bytes(b"abc")
    (site / "theme.toml").write_text("[assets]\nstylesheets = ['样 式/a.css']\nscripts = ['样 式/b.js']", encoding="utf-8")
    subprocess.run([cli, "build", "--site", site], check=True)
    post.write_text("+++\ndraft=42\n+++")
    (styles / "b.js").unlink()
    out = site / "public"
    with serve("preview", site, port):
        for prefix in ("/", "/blog/"):
            check_file(port, prefix, out / "index.html", "text/html")
            check_file(port, prefix + quote("星 图.html"), out / "星 图.html", "text/html")
            check_file(port, prefix + "search-index.json", out / "search-index.json", "application/json")
            for name, mime in [("a.ba7816bf8f01cfea.css", "text/css"), ("b.ba7816bf8f01cfea.js", "text/javascript")]:
                relative = "样 式/" + name
                check_file(port, prefix + quote(relative), out / relative, mime)
            check_file(port, prefix + "absent/deep/page", out / "404.html", "text/html", 404)
        code, headers, _ = request(port, "/blog?q=1")
        assert code == 302 and headers["Location"] == "/blog/?q=1"
        assert request(port, "/%2e%2e/folio.toml")[0] >= 400
        busy = subprocess.run([cli, "preview"], cwd=site, timeout=5)
        assert busy.returncode == 1

    out.rename(site / "release")
    port = free_port()
    with serve("preview", site, port, "--directory", "release", "--port", str(port), "--url", "https://example.org/站/"):
        check_file(port, "/" + quote("站") + "/", site / "release/index.html", "text/html")
    for args, code in [([], 1), (["--port", "65536"], 2), (["--directory"], 2)]:
        assert subprocess.run([cli, "preview", *args], cwd=site, timeout=5).returncode == code


with tempfile.TemporaryDirectory() as tmp:
    check_preview(Path(tmp) / "站点 files")
