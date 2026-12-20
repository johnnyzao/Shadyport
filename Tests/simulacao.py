"""Exercise the legacy simulation fixture directly. The menu now opens Pátio da Foz."""
import hashlib
import re
import tempfile
import time

import baia_aberta as b


def check(pattern, seconds=30):
    latest = ""
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        if b.sessions["thief"].poll() is not None:
            raise RuntimeError("Unreal exited")
        latest = next((s for s in reversed(b.tail("thief")) if "SHADYPORT_BLOCK_STATE " in s), "")
        if re.search(pattern, latest):
            print(latest, flush=True)
            return latest
        time.sleep(.15)
    raise TimeoutError(pattern, latest)


def run():
    if b.args.capture:
        b.args.capture.mkdir(parents=True, exist_ok=True)
    b.start("thief", "/Game/Shadyport/Maps/PortoGaia?Admin?Simulacao?Profile=1", "-multiprocess",
            render=bool(b.args.executable or b.args.capture))
    b.wait("thief", "SHADYPORT_BLOCK bots=8 cars=3", 600)
    check("job=1 ride=0 paused=0")
    b.frame("Doca09")
    b.wait("thief", "SHADYPORT_BLOCK crash=1", 45)
    b.frame("Impacto")
    check(r"falls=[1-9].*reports=[1-9].*arrests=[1-9].*deliveries=[1-9].*hauls=[1-9]", 85)
    def send(cmd):
        b.send("thief", cmd)

    send("block flight")
    b.wait("thief", "SHADYPORT_BLOCK Flight .*Point")
    send("tab on")
    check("tab=1")
    b.frame("Mapa")
    send("tab off")
    check("tab=0")
    send("block flight")
    b.wait("thief", "SHADYPORT_BLOCK Flight off")
    send("block F5")
    check("crashes=0 falls=0")
    send("block P")
    check("paused=1")
    send("panels sample")
    b.wait("thief", "SHADYPORT_PANELS PASS marks=3", 12)
    send("block F8")
    check(r"falls=1 .*:1\]")
    if b.args.capture:
        b.wait("thief", r"SHADYPORT_FALL simulated=1 bot=[1-5]")
    b.frame("Queda")
    send("car on")
    send("car off")
    check("ride=1")
    b.frame("Conducao")
    send("car on")
    send("car off")
    check("ride=0")
    send("block F7")
    check("paused=1 crashes=1")
    send("block P")
    check("paused=0")
    send("block F6")
    check("job=2 ride=0 paused=0 crashes=0")
    send("block F5")
    send("block F6")
    check("job=0 ride=0 paused=0 crashes=0")
    b.frame("Ladrao")
    log = (b.folder / "thief.log").read_text(encoding="utf-8", errors="replace")
    assert all(x not in log for x in ("SHADYPORT_CITY payout=", "Ensure condition failed", "Fatal error:"))
    assert not (b.folder / "thief.cmd.base").exists(), "unexpected training deposit"
    # Attest the module actually loaded, even if another local build has
    # advanced the editor manifest while Doca 09 was running.
    loaded = re.search(r"InternalLoadLibrary: 'Shadyport' \('([^']+\.dll)'\)", log)
    if loaded:
        binary = b.Path(loaded.group(1)).resolve()
        if binary.parent == (b.ROOT / "Binaries/Win64").resolve():
            digest = hashlib.sha256(binary.read_bytes()).hexdigest().upper()
            print(binary.name, digest, flush=True)
            (b.ROOT / "Saved/Doca09-tested.sha256").write_text(digest, encoding="ascii")
    print("PASS Doca 09", flush=True)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="doca09-", dir=b.OUTPUT) as tmp:
        b.folder = b.Path(tmp)
        try:
            run()
        except BaseException:
            lines = b.tail("thief")
            for line in lines:
                if "SHADYPORT_PANELS" in line or "SHADYPORT_GT no usable panel geometry" in line:
                    print(line)
            print("\n".join([s for s in lines if "SHADYPORT_" in s][-8:]+lines[-8:]))
            raise
        finally:
            for process in b.sessions.values():
                if process.poll() is None:
                    process.terminate()
                    process.wait(40)
