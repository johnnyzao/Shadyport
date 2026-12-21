"""Local character workspaces and evidence checks. Never contacts a provider."""

import argparse
import hashlib
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
OUT = (ROOT / "output").resolve()
RUA = ROOT / "Assets/Characters/Models/Street"


def images(folder):
    from PIL import Image

    if not folder.is_dir():
        raise ValueError(f"Missing directory {folder}")
    items = {}
    for path in sorted(folder.iterdir()):
        if path.suffix.lower() not in {".jpg", ".jpeg", ".png", ".webp"}:
            continue
        key = path.stem.casefold()
        if key in items:
            raise ValueError(f"Ambiguous view {key}")
        with Image.open(path) as im:
            size = im.size
            im.verify()
        items[key] = {
            "file": str(path.resolve()),
            "size": size,
            "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
        }
    if not items:
        raise ValueError("No reference images")
    return items


def init(args):
    if not re.fullmatch("[A-Za-z][A-Za-z0-9_]{0,47}", args.id):
        raise ValueError("Invalid character ID")
    refs = images(args.refs) if args.refs else {}
    record = {
        "id": args.id,
        "civilName": args.name,
        "alias": args.alias,
        "rig": args.rig,
        "references": refs,
        "distribution": "private-local-only",
        "existingIdentity": (RUA / (args.id + ".json")).is_file(),
        "rigAvailable": (RUA / f"fbx/SK_Rua_{args.rig}.fbx").is_file(),
        "approvals": {},
        "evidence": {},
    }
    job = OUT / args.run
    job.mkdir(parents=True, exist_ok=False)
    (job / "job.json").write_text(
        json.dumps(record, indent=2, ensure_ascii=False), encoding="utf-8"
    )
    print(
        job,
        "views",
        len(refs),
        "existingIdentity",
        record["existingIdentity"],
        "rigAvailable",
        record["rigAvailable"],
    )


def compare(args):
    job = (OUT / args.run).resolve()
    if job.parent != OUT:
        raise ValueError("Invalid job")
    data = json.loads((job / "job.json").read_text(encoding="utf-8-sig"))
    refs = data["references"]
    shots = images(args.shots)
    if not refs:
        raise ValueError("No registered references")
    pairs = {}
    for key, ref in refs.items():
        path = Path(ref["file"])
        if hashlib.sha256(path.read_bytes()).hexdigest() != ref["sha256"]:
            raise ValueError(f"Reference changed: {key}")
        if key not in shots:
            raise ValueError(f"Missing view: {key}")
        if ref["sha256"] == shots[key]["sha256"]:
            raise ValueError(f"Identical reference and capture: {key}")
        pairs[key] = {"reference": ref, "capture": shots[key]}
    with (job / "pairs.json").open("x", encoding="utf-8") as f:
        json.dump(pairs, f, indent=2)
    print("Pairs for visual review:", len(pairs))


def logs(args):
    ward, match = [
        p.read_text(encoding="utf-8", errors="replace") for p in (args.ward, args.match)
    ]
    checks = {
        "wardrobe": bool(re.search(r"STREET_PROBE PASS steps=\d+ failures=0\b", ward)),
        "player": "SHADYPORT_STREET local=1 bot=0" in match,
        "appearance": args.identity in match,
        "equipment": args.equipment in match,
        "pose": "SHADYPORT_TEST PASS pose_motion" in match,
        "clean": not re.search(
            r"STREET_PROBE FAIL|SHADYPORT_TEST FAIL|Fatal error:|Assertion failed:",
            ward + match,
        ),
    }
    print(json.dumps(checks))
    if not all(checks.values()):
        raise SystemExit(1)


parser = argparse.ArgumentParser()
commands = parser.add_subparsers(required=True)
for command in (init, compare, logs):
    p = commands.add_parser(command.__name__)
    p.set_defaults(action=command)
    if command != logs:
        p.add_argument("run")
    if command == init:
        p.add_argument("--id", required=True)
        p.add_argument("--name", required=True)
        p.add_argument("--alias", default="")
        p.add_argument("--rig", choices=["M", "F"], required=True)
        p.add_argument("--refs", type=Path)
    elif command == compare:
        p.add_argument("shots", type=Path)
    else:
        p.add_argument("ward", type=Path)
        p.add_argument("match", type=Path)
        p.add_argument("--identity", required=True)
        p.add_argument("--equipment", required=True)
args = parser.parse_args()
if hasattr(args, "run") and not re.fullmatch(
    "[A-Za-z0-9][A-Za-z0-9_-]{0,79}", args.run
):
    parser.error("Use a new run name under output/")
if args.action == logs and not (args.identity.strip() and args.equipment.strip()):
    parser.error("Explicit log markers required")
args.action(args)
