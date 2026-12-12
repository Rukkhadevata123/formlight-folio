from contextlib import contextmanager
from http.client import HTTPConnection
from pathlib import Path
import signal
import subprocess
import sys
import tempfile

from http_fixture import free_port, request, serve, wait_for_builds


@contextmanager
def events(port):
    connection = HTTPConnection("127.0.0.1", port, timeout=10)
    try:
        connection.request("GET", "/__folio/events")
        with connection.getresponse() as response:
            assert response.status == 200 and response.headers.get_content_type() == "text/event-stream"
            assert response.headers["Cache-Control"] == "no-store"
            yield response
    finally:
        connection.close()


def revision(response):
    line = response.readline()
    assert line.startswith(b"data: ") and response.readline() == b"\n", line
    return line[6:].strip()


def console_options():
    if sys.platform != "win32":
        return {}
    info = subprocess.STARTUPINFO()
    info.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    return dict(creationflags=subprocess.CREATE_NEW_CONSOLE, startupinfo=info)


def interrupt(process):
    if sys.platform == "win32":
        # Broadcast Ctrl+C only in the server's private console, never in the test runner's.
        sender = """
import ctypes, sys
console = ctypes.windll.kernel32
console.FreeConsole()
assert console.AttachConsole(int(sys.argv[1]))
assert console.SetConsoleCtrlHandler(None, True)
assert console.GenerateConsoleCtrlEvent(0, 0)
"""
        subprocess.run([sys.executable, "-c", sender, str(process.pid)], check=True, timeout=5)
    else:
        process.send_signal(signal.SIGINT)
    assert process.wait(timeout=5) == 0


def check_reload(site):
    port = free_port()
    (site / "content").mkdir()
    post = site / "content/note.md"
    post.write_text("# Before")
    assets = site / "static/ui"
    assets.mkdir(parents=True)
    (site / "theme.toml").write_text("[assets]\nstylesheets = ['ui/a.css']\nscripts = ['ui/b.js']")
    (assets / "a.css").write_bytes(b"abc")
    (assets / "b.js").write_bytes(b"abc")
    log = site / "dev.log"
    with log.open("wb") as stream, serve("dev", site, port, "--port", str(port), log=stream, **console_options()) as server:
        with events(port) as first, events(port) as second:
            initial = revision(first)
            assert initial == revision(second)
            for path, status in [("/", 200), ("/note.html", 200), ("/missing/deep/file", 404)]:
                code, _, body = request(port, path)
                assert code == status and initial in body and body.count(b"/__folio/events") == 1
                assert int(request(port, path, "HEAD")[1]["Content-Length"]) == len(body)
            assert b"/__folio/events" not in (site / ".folio/dev/note.html").read_bytes()
            assert request(port, "/__folio/events", "HEAD")[0] == 405
            assert request(port, "/search-index.json")[0] == 200

            post.write_text("+++\ndraft=42\n+++")
            wait_for_builds(log, 1, 1)
            with events(port) as reconnect:
                assert revision(reconnect) == initial
            post.write_text("# After")
            updated = revision(first)
            assert updated != initial and updated == revision(second)
            with events(port) as reconnect:
                assert revision(reconnect) == updated
            body = request(port, "/note.html")[2]
            assert updated in body and b"After" in body
            assert b"ui/a.ba7816bf8f01cfea.css" in body and b"ui/b.ba7816bf8f01cfea.js" in body

            (assets / "b.js").unlink()
            assert b"assets.scripts[0]" in wait_for_builds(log, 2, 2)
            with events(port) as reconnect:
                assert revision(reconnect) == updated
            assert request(port, "/note.html")[2] == body
            assert request(port, "/ui/b.ba7816bf8f01cfea.js")[2] == b"abc"
            (assets / "b.js").write_bytes(b"")
            repaired = revision(first)
            assert repaired != updated and repaired == revision(second)
            assert b"ui/b.e3b0c44298fc1c14.js" in request(port, "/")[2]
            assert request(port, "/ui/b.ba7816bf8f01cfea.js")[0] == 404
            (assets / "a.css").write_bytes(b"")
            restyled = revision(first)
            assert restyled != repaired and restyled == revision(second)
            assert b"ui/a.e3b0c44298fc1c14.css" in request(port, "/")[2]
            assert request(port, "/ui/a.ba7816bf8f01cfea.css")[0] == 404
            interrupt(server)


with tempfile.TemporaryDirectory() as tmp:
    check_reload(Path(tmp))
