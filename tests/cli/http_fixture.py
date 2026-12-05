from contextlib import contextmanager
from http.client import HTTPConnection
from pathlib import Path
import socket
import subprocess
import sys
import time


cli = Path(sys.argv[1]).resolve()


def free_port():
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        return probe.getsockname()[1]


@contextmanager
def serve(command, site, port, *args, log=None, **process_options):
    process = subprocess.Popen([cli, command, "--site", site, *args], stdout=log, stderr=log, **process_options)
    try:
        deadline = time.monotonic() + 10
        while process.poll() is None and time.monotonic() < deadline:
            try:
                socket.create_connection(("127.0.0.1", port), timeout=1).close()
                break
            except OSError:
                time.sleep(0.05)
        else:
            raise RuntimeError(f"{command} did not start")
        yield process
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
