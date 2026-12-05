from hashlib import sha256
from pathlib import Path
import subprocess
import sys
import tempfile
from zipfile import ZipFile


def check_package(archive, work):
    expected = Path(str(archive) + ".sha256").read_text().split()[0]
    assert sha256(archive.read_bytes()).hexdigest() == expected
    with ZipFile(archive) as package:
        package.extractall(work)
    root = work / archive.stem
    folio = root / "folio.exe"
    version = archive.stem.removeprefix("formlight-folio-").removesuffix("-win-x64")
    assert subprocess.check_output([folio, "--version"], text=True).strip() == "Formlight Folio " + version
    assert (root / "LICENSE").stat().st_size and (root / "licenses/katex/OFL.txt").stat().st_size
    imports = subprocess.check_output(["llvm-readobj", "--coff-imports", folio], text=True)
    dlls = [line.strip().lower() for line in imports.splitlines() if line.startswith("  Name:")]
    dynamic_crt = ("msvcp", "vcruntime", "api-ms-win-crt-", "ucrtbase")
    assert dlls and not any(word in dll for dll in dlls for word in dynamic_crt), dlls

    subprocess.run([folio, "new", "site"], cwd=work, check=True)
    subprocess.run([folio, "build", "--site", "site", "--strict-links"], cwd=work, check=True)
    for test in ("preview", "dev", "live_reload"):
        script = Path(__file__).resolve().parents[1] / "cli" / (test + ".py")
        subprocess.run([sys.executable, "-B", script, folio], cwd=work, check=True)


with tempfile.TemporaryDirectory() as temp:
    check_package(Path(sys.argv[1]).resolve(), Path(temp))
