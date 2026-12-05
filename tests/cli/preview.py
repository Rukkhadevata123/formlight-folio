from contextlib import contextmanager
from http.client import HTTPConnection
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import time
from urllib.parse import quote


cli = Path(sys.argv[1]).resolve()


def free_port():
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        return probe.getsockname()[1]


@contextmanager
def preview(site, port, *args):
    process = subprocess.Popen([cli, "preview", "--site", site, *args])
    try:
        deadline = time.monotonic() + 10
        while process.poll() is None and time.monotonic() < deadline:
            try:
                socket.create_connection(("127.0.0.1", port), timeout=1).close()
                break
            except OSError:
                time.sleep(0.05)
        else:
            raise RuntimeError("preview did not start")
        yield
    finally:
        process.terminate()
        process.wait(timeout=5)


def request(port, path, method="GET"):
    connection = HTTPConnection("127.0.0.1", port, timeout=5)
    try:
        connection.request(method, path)
        response = connection.getresponse()
        return response.status, response.headers, response.read()
    finally:
        connection.close()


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
    subprocess.run([cli, "build", "--site", site], check=True)
    post.write_text("+++\ndraft=42\n+++")
    out = site / "public"
    with preview(site, port):
        for prefix in ("/", "/blog/"):
            check_file(port, prefix, out / "index.html", "text/html")
            check_file(port, prefix + quote("星 图.html"), out / "星 图.html", "text/html")
            check_file(port, prefix + "search-index.json", out / "search-index.json", "application/json")
            check_file(port, prefix + "absent/deep/page", out / "404.html", "text/html", 404)
        code, headers, _ = request(port, "/blog?q=1")
        assert code == 302 and headers["Location"] == "/blog/?q=1"
        assert request(port, "/%2e%2e/folio.toml")[0] >= 400
        busy = subprocess.run([cli, "preview"], cwd=site, timeout=5)
        assert busy.returncode == 1

    out.rename(site / "release")
    port = free_port()
    with preview(site, port, "--directory", "release", "--port", str(port), "--url", "https://example.org/站/"):
        check_file(port, "/" + quote("站") + "/", site / "release/index.html", "text/html")
    for args, code in [([], 1), (["--port", "65536"], 2), (["--directory"], 2)]:
        assert subprocess.run([cli, "preview", *args], cwd=site, timeout=5).returncode == code


with tempfile.TemporaryDirectory() as tmp:
    check_preview(Path(tmp) / "站点 files")
