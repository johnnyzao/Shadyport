"""Plan with 'affected', execute with 'affected --run' or 'run NAME ...'."""
import argparse
import hashlib
from dataclasses import dataclass
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time
import uuid

from Context import AREAS, ROOT, areas, changes
from Doctor import binaries, version, module_status, PACKAGE
from Testar import command


@dataclass(frozen=True)
class Check:
    script: str
    marker: str
    slots: int = 0


CHECKS = {
    "qa": Check("qa_tools.py", r"^OK$"),
    "idiomas": Check("idiomas.py", r"^PASS \d+ texts, 0 problems"),
    "rules": Check("check.ps1", r"C\+\+ rules OK"),
    "queues": Check("filas.py", "hook PASS"),
    "bulk": Check("Bulk.py", "Bulk checks passed"),
    "buildqueue": Check("Compilar.ps1", "Build queue checks passed"),
    "mcp": Check("Mcp.ps1", "SHADYPORT_TEST PASS MCP"),
    "guard": Check("QueueGuard.ps1", "SHADYPORT_TEST PASS queue guard"),
    "pele": Check("pele.py", "SHADYPORT_TEST PASS pele"),
    "amplitudes": Check("amplitudes.py", "SHADYPORT_TEST PASS amplitudes"),
    "gallery": Check("Gallery.ps1", "GALLERY_TEST PASS", 1),
}
for name, scenario in {
    "testzone": "Pass", "range": "Range", "drift": "Drift", "coast": "Coast",
    "settings": "Settings", "shoulder": "ShoulderTest -Render -NoCapture",
    "locomotion": "LocomotionTest -Render -NoCapture", "duel": "Duel -Pair",
    "fleet": "FleetNet -Pair -Render -NoCapture", "network": "Varanda -Pair -LagMs 40",
}.items():
    CHECKS[name] = Check("Walkthrough.ps1 -Scenario " + scenario, "SHADYPORT_TEST PASS",
                         2 if "-Pair" in scenario else 1)


def affected(paths):
    selected = {}
    unknown = []
    for path in paths:
        path = path.replace("\\", "/").removeprefix("./")
        tags = areas(path)
        matches = {k for k, c in CHECKS.items() if path.lower() == "tests/" + c.script.split()[0].lower()}
        for tag in tags:
            matches.update(AREAS[tag][1].split())
        if not matches and not path.lower().endswith(".md"):
            matches.update(("rules", "testzone", "network"))
            unknown.append(path)
        if path.lower().startswith("source/"):
            matches.add("idiomas")
        for name in sorted(matches):
            selected.setdefault(name, []).append(path)
    return selected, unknown


def classify(code, log, check):
    if "SHADYPORT_TEST FAIL amplitudes (sem fotogramas)" in log:
        return "INCOMPLETE"
    if re.search(r"(?:SHADYPORT_TEST|GALLERY_TEST) FAIL|^FAIL \d+ texts|^FAILED \(", log, re.M):
        return "FAIL"
    if "SHADYPORT_TEST INCOMPLETE" in log:
        return "INCOMPLETE"
    if code:
        if "AssertionError" in log:
            return "FAIL"
        if re.search(r"Traceback |not recognized|FileNotFound|Missing |Timed out|Cannot find|CommandNotFound|exited before confirmation|could not be found", log):
            return "ERROR"
        return "FAIL" if code == 1 else "ERROR"
    if re.search(r"^SHADYPORT_TEST SKIP\b|^OK \(skipped=", log, re.M):
        return "SKIP"
    if not re.search(check.marker, log, re.M):
        return "INCOMPLETE"
    if check.slots == 2 and not all(re.search("^" + role + " SHADYPORT_TEST PASS", log, re.M)
                                    for role in ("host", "client")):
        return "INCOMPLETE"
    return "PASS"


def execute(name, folder, capture=None, offline=False, releases=(), package=False):
    check = CHECKS[name]
    args = ("Tests/" + check.script).split()
    if name in ("pele", "amplitudes"):
        if not capture or not all((capture / f).is_file() for f in ("skin.bin", "skin_topology.txt")):
            return dict(test=name, status="INCOMPLETE", reason="--capture needs skin.bin and skin_topology.txt")
        args.append(str(capture))
        if name == "pele":
            for interval in releases:
                args.extend(["--release", interval])
    if check.slots:
        if offline:
            return dict(test=name, status="SKIP", reason="--offline")
        if package:
            args.extend(["-Executable", str(ROOT / PACKAGE)])
        else:
            state = module_status()
            if state != "available":
                return dict(test=name, status="ERROR", reason=state + " (check Doctor.py and Bulk.py estado)")
        args = ["Tools/Testar.py", "-n", str(check.slots), "--", *args]
    cmd = command(args)
    start = time.monotonic()
    path = folder / (name + ".log")
    row = dict(test=name, command=cmd, log=path.name)
    try:
        with path.open("wb") as stream:
            code = subprocess.call(cmd, cwd=ROOT, stdout=stream, stderr=subprocess.STDOUT,
                                   env={**os.environ, "PYTHONUTF8": "1", "SHADYPORT_QA_DIR": str(folder)})
        log = path.read_text(encoding="utf-8", errors="replace")
        row.update(exit_code=code, status=classify(code, log, check))
    except OSError as exc:
        row.update(status="ERROR", reason=str(exc))
    row["seconds"] = round(time.monotonic() - start, 3)
    return row


def save(folder, data):
    tmp = folder / "result.tmp"
    tmp.write_text(json.dumps(data, indent=2), encoding="utf-8")
    tmp.replace(folder / "result.json")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=["affected", "run", "list"])
    parser.add_argument("names", nargs="*")
    parser.add_argument("--base", default="HEAD")
    parser.add_argument("--run", action="store_true")
    parser.add_argument("--offline", action="store_true", help="skip Unreal, leaving the report incomplete")
    parser.add_argument("--package", action="store_true", help="use the packaged game instead of the editor")
    parser.add_argument("--capture", type=Path)
    parser.add_argument("--release", action="append", default=[], metavar="CASE:START:END")
    opt = parser.parse_args()
    if opt.action == "list":
        for name, check in CHECKS.items():
            print(name, check.slots, check.script)
        return 0
    unknown = []
    if opt.action == "affected":
        selected, unknown = affected(opt.names or changes(opt.base))
        for name, reasons in sorted(selected.items()):
            print(name, reasons[0], "+" + str(len(reasons)-1) if len(reasons) > 1 else "")
        if unknown:
            print("Manual review needed:", len(unknown), "unmapped paths, e.g.", unknown[0])
        if not selected:
            print("No matching tests")
        if not opt.run:
            return 0
    else:
        selected = dict.fromkeys(opt.names, [])
        if not selected or not set(selected).issubset(CHECKS):
            parser.error("Choose tests from QA.py list")
    folder = ROOT / "output/qa" / (datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ-") + uuid.uuid4().hex[:8])
    folder.mkdir(parents=True)
    print(folder, flush=True)
    packaged = opt.package and not opt.offline and any(CHECKS[n].slots for n in selected)
    if packaged and not (ROOT / PACKAGE).is_file():
        parser.error("Missing packaged executable")
    data = dict(status="INCOMPLETE", git=version(), binaries_utc=binaries(), selected=selected,
                invocation=[sys.executable, "-B", "Tools/QA.py", *sys.argv[1:]], cwd=str(Path.cwd()),
                unmapped=unknown, results=[])
    if packaged:
        data["package_sha256"] = package_hash()
    save(folder, data)
    for name in sorted(selected, key=lambda k: CHECKS[k].slots):
        row = execute(name, folder, opt.capture.resolve() if opt.capture else None, opt.offline, opt.release, packaged)
        data["results"].append(row)
        save(folder, data)
        print(name, row["status"], row.get("reason", ""), flush=True)
    states = {row["status"] for row in data["results"]}
    if packaged and data["package_sha256"] != package_hash():
        data["error"] = "Package changed during execution"
        states.add("ERROR")
    if unknown or not states or "SKIP" in states:
        states.add("INCOMPLETE")
    data["status"] = next(s for s in ("ERROR", "FAIL", "INCOMPLETE", "PASS") if s in states)
    save(folder, data)
    print(data["status"])
    return {"PASS": 0, "FAIL": 1, "ERROR": 2, "INCOMPLETE": 3}[data["status"]]


def package_hash():
    with (ROOT / PACKAGE).open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


if __name__ == "__main__":
    sys.exit(main())
