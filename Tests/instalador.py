"""Installs, updates and removes a small fake game with the real installer.

Uses a local server, a folder under output/, and --no-register, so it leaves the shortcuts,
the registry and any installed copy of Shadyport alone.
Run: python -B Tests/instalador.py
"""
import hashlib
import http.server
import io
import json
import os
import pathlib
import shutil
import subprocess
import threading
import time
import uuid
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
WORK = ROOT / "output" / f"installer-test-{uuid.uuid4().hex}"
HOME = WORK / "Jogo de Teste ção"
FILES, ASKED = {}, []
CUT = 0  # Bytes to send before dropping the connection.


class Feed(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        global CUT
        name, wanted = self.path.strip("/"), self.headers.get("Range")
        ASKED.append((name, wanted))
        if name not in FILES:
            return self.send_error(404)
        data, start = FILES[name], 0
        if wanted:
            start = int(wanted.split("=")[1].split("-")[0])
        self.send_response(206 if wanted else 200)
        if wanted:
            self.send_header("Content-Range", f"bytes {start}-{len(data) - 1}/{len(data)}")
        self.send_header("Content-Length", str(len(data) - start))
        self.end_headers()
        body = data[start:]
        if CUT and name.endswith(".zip"):
            body, CUT = body[:CUT], 0
        self.wfile.write(body)

    def log_message(self, *_):
        pass


def publish(version, entries=None, **changes):
    stream = io.BytesIO()
    entries = entries or {"Shadyport/Shadyport/Binaries/Win64/Shadyport.exe": version.encode(), "Shadyport/Shadyport/Content/a.bin": b"a" * 900000,
                          f"Shadyport/only-{version}.txt": b"x"}
    with zipfile.ZipFile(stream, "w") as archive:
        for name, data in entries.items():
            archive.writestr(name, data)
    data, name = stream.getvalue(), f"Shadyport-{version}.zip"
    FILES[name] = data
    feed = dict(version=version, file=name, sha256=hashlib.sha256(data).hexdigest(), size=len(data), unpacked=2000000)
    FILES["latest.json"] = json.dumps({**feed, **changes}).encode()


def run(*options, exe=None):
    command = [str(exe or SETUP), "--silent", "--no-register", "--source", SOURCE]
    command += [] if exe else ["--dir", str(HOME)]
    return subprocess.run(command + list(options), timeout=60).returncode


def installed():
    return (HOME / "version.txt").read_text().strip(), (HOME / "game/Shadyport/Binaries/Win64/Shadyport.exe").read_text()


def check(name, good):
    print(("PASS " if good else "FAIL ") + name)
    if not good:
        raise SystemExit((HOME / "setup.log").read_text(encoding="utf8") if (HOME / "setup.log").exists() else 1)


WORK.mkdir(parents=True)
server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Feed)
SOURCE = f"http://127.0.0.1:{server.server_port}/"
SETUP = WORK / "Shadyport-Setup.exe"
LAUNCHER = HOME / "Shadyport Launcher.exe"
SAVE = HOME / "game/Shadyport/Saved/progress.sav"
try:
    threading.Thread(target=server.serve_forever, daemon=True).start()
    subprocess.run(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(ROOT / "Tools/Installer/Build-Installer.ps1"),
                    "-Repository", "example/example", "-Output", str(SETUP)], check=True)
    check("the installer fits in a Discord message", SETUP.stat().st_size < 2_000_000)

    publish("1.0.0")
    check("first installation", run() == 0 and installed() == ("1.0.0", "1.0.0") and LAUNCHER.exists())
    check("no leftovers", not any((HOME / n).exists() for n in ("old", "next", "download")))

    SAVE.parent.mkdir(parents=True)
    SAVE.write_text("level 7")
    ASKED.clear()
    check("same version downloads nothing", run(exe=LAUNCHER) == 0 and [a[0] for a in ASKED] == ["latest.json"])

    publish("1.0.1")
    CUT = 300000
    ASKED.clear()
    check("update continues after a dropped connection", run(exe=LAUNCHER) == 0 and installed() == ("1.0.1", "1.0.1")
          and any(a[1] and a[1] != "bytes=0-" for a in ASKED))
    check("update keeps the progress", SAVE.read_text() == "level 7")
    check("update removes old files", not (HOME / "game/only-1.0.0.txt").exists())

    publish("1.0.2", sha256="0" * 64)
    check("damaged download keeps the game", run() == 2 and installed() == ("1.0.1", "1.0.1") and SAVE.exists())
    publish("1.0.2", {"Shadyport/Shadyport/Binaries/Win64/Shadyport.exe": b"bad", "Shadyport/../../../escaped.txt": b"bad"})
    check("zip cannot write outside its folder", run() == 2 and installed()[0] == "1.0.1" and not list(WORK.rglob("escaped.txt")))
    publish("1.0.2", {"Shadyport/readme.txt": b"no game"})
    check("zip without the game is refused", run() == 2 and installed()[0] == "1.0.1")
    publish("1.0.2", file="../other.zip")
    check("unsafe file name is refused", run() == 2 and installed()[0] == "1.0.1")
    FILES.pop("latest.json")
    check("no connection keeps the game", run() == 2 and installed()[0] == "1.0.1")

    (HOME / "game").rename(HOME / "old")
    publish("1.0.1")
    check("interrupted swap recovers the game", run() == 0 and installed()[0] == "1.0.1" and SAVE.read_text() == "level 7")

    other = WORK / "fotos"
    (other / "game").mkdir(parents=True)
    (other / "game/ferias.txt").write_text("mine")
    check("a folder with other files is refused and untouched", run("--dir", str(other), exe=SETUP) == 2
          and [p.name for p in other.rglob("*")] == ["game", "ferias.txt"])
    check("a protected folder is refused", run("--dir", str(pathlib.Path(os.environ["WINDIR"]) / "ShadyportTest"), exe=SETUP) == 2)

    (HOME / "my photo.txt").write_text("mine")
    check("uninstall", run("--uninstall", exe=LAUNCHER) == 0 and not (HOME / "game").exists())
    time.sleep(5)
    check("uninstall removes the launcher and nothing else", [p.name for p in HOME.iterdir()] == ["my photo.txt"])
    print("PASS installer")
finally:
    server.shutdown()
    shutil.rmtree(WORK, ignore_errors=True)
