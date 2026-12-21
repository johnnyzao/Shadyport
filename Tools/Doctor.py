"""Read-only local diagnostics. No fetch, build or Unreal launch."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import subprocess
import tempfile

from Context import ROOT, changes, git


def stamp(path):
    if path.is_file():
        return datetime.fromtimestamp(path.stat().st_mtime, timezone.utc).isoformat()


def version():
    ahead, behind = git("rev-list", "--left-right", "--count", "HEAD...origin/main").split()
    return dict(branch=git("branch", "--show-current").strip(), head=git("rev-parse", "HEAD").strip(),
                origin_cached=git("rev-parse", "origin/main").strip(), ahead=int(ahead), behind=int(behind),
                changed=len(changes()))


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def bulk():
    db = ROOT / "Intermediate/BuildQueue/bulk.sqlite"
    if not db.exists():
        return {}
    import sqlite3
    conn = sqlite3.connect(db.as_uri() + "?mode=ro", uri=True, timeout=2)
    try:
        conn.row_factory = sqlite3.Row
        return {name: [dict(row) for row in conn.execute("SELECT * FROM " + name)]
                for name in ("sessions", "build")}
    finally:
        conn.close()


def queue():
    tickets = []
    for path in (Path(tempfile.gettempdir()) / "Shadyport-TestQueue").glob("*.json"):
        try:
            row = read_json(path)
            tickets.append({key: row.get(key) for key in ("pid", "running", "n")})
        except (OSError, ValueError):
            tickets.append({"unreadable": path.name})
    return tickets


def sessions():
    script = ". ./Tools/Atelier/Mcp.ps1; ConvertTo-Json -Compress -InputObject @(Get-ShadyportSession)"
    return json.loads(subprocess.check_output(["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass",
                                              "-Command", "$ErrorActionPreference='Stop'; " + script],
                                             cwd=ROOT, timeout=20))


PACKAGE = "Builds/Shadyport/Windows/Shadyport/Binaries/Win64/Shadyport.exe"
MANIFEST = "Binaries/Win64/UnrealEditor.modules"


def module_status():
    manifest = ROOT / MANIFEST
    if not manifest.is_file():
        return "missing UnrealEditor.modules"
    try:
        dll = read_json(manifest)["Modules"]["Shadyport"]
        return "available" if (manifest.parent / dll).is_file() else "missing " + dll
    except (OSError, KeyError, TypeError, ValueError):
        return "invalid UnrealEditor.modules"


def binaries():
    files = ("Binaries/Win64/UnrealEditor-Shadyport.dll", MANIFEST, PACKAGE)
    return {p: stamp(ROOT / p) for p in files}


def latest():
    path = max((ROOT / "output/qa").glob("*/result.json"), key=lambda p: p.stat().st_mtime, default=None)
    if path:
        return {"report": str(path.relative_to(ROOT)), "status": read_json(path)["status"]}


def diagnose():
    data = {}
    for key, fn in [("git", version), ("engine", lambda: read_json(ROOT / "Shadyport.uproject")["EngineAssociation"]),
                    ("binaries_utc", binaries), ("editor_module", module_status), ("bulk", bulk), ("queue_tickets", queue),
                    ("sessions", sessions), ("last_qa", latest)]:
        try:
            data[key] = fn()
        except Exception as exc:
            data[key] = {"error": str(exc)}
    return data


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args()
    state = diagnose()
    if args.json:
        print(json.dumps(state, indent=2))
    else:
        for key, value in state.items():
            print(key, json.dumps(value, ensure_ascii=False))
    raise SystemExit(int(any(isinstance(v, dict) and "error" in v for v in state.values())))
