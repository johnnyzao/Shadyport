"""Exercise the administrator actions in an isolated Development session."""
import re
import time
import tempfile
from pathlib import Path


def check(ok, *data):
    if not ok:
        raise AssertionError(data)


def main():
    import baia_aberta as bay

    check(bay.args.development and not bay.args.executable and not bay.args.capture, "use --development")
    root = bay.OUTPUT / "loot-bahia" / "admin"
    root.mkdir(parents=True, exist_ok=True)
    bay.folder = Path(tempfile.mkdtemp(dir=root, prefix="k-"))
    print(bay.folder, flush=True)
    who = "admin"
    import heist_network as h
    h.bay = bay
    h.start_checked(who, "/Game/Shadyport/Maps/PortoGaia?Admin?Profile=0",
              "-HeistTest", "-multiprocess", "-NoSaveConfig", "-NoAssetRegistryCacheWrite")
    process = bay.sessions[who]
    try:
        bay.wait(who, r"BAY_STATE job=0 players=1 .* ms=\d{4,}", 120)
        def run(index, pattern, state=r"-?\d+", spawned=r"\d+"):
            bay.send(who, f"testheistadmin {index}")
            until = time.monotonic() + 15
            prefix = f"HEIST_ADMIN index={index} "
            while time.monotonic() < until:
                for line in reversed(bay.tail(who)):
                    if prefix in line:
                        print(line, flush=True)
                        check(re.search(rf"state={state} spawned={spawned} msg={pattern} end=1", line), line)
                        return
                time.sleep(.1)
            raise TimeoutError(prefix)
        run(711100, "Added to the backpack: .+")
        run(713001, "Site updated", 2)
        run(713002, "Site updated", 1)
        run(713000, "Site updated", 0)
        run(714001, "First Night")
        run(715000, "(?!Event unavailable|Action unavailable).+")
        for model in range(42):
            run(712000+model, "Spawned: .+", spawned=model+1)
        print("PASS K authority: tool, alarm, reset, mission, event and 42 pieces")
        bay.send(who, "quit now")
        check(process.wait(30) == 0, "unclean exit", bay.folder)
    finally:
        if process.poll() is None:
            process.terminate()
            process.wait(25)


if __name__ == "__main__":
    main()
