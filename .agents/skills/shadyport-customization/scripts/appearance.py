"""Prepare and compare local appearance snapshots. No Unreal or asset writes."""
import argparse
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
HEADER = ROOT / "Source/Shadyport/Visuals/Characters/ShadyportStreet.h"


def fields():
    body = re.search(r"enum EField\s*:\s*int32\s*\{([^}]+)\}", HEADER.read_text("utf-8"))
    if not body:
        raise ValueError("Rever EField em ShadyportStreet.h")
    fields_text = re.sub(r"//[^\n]*", "", body[1])
    names = [name.strip() for name in fields_text.split(",")]
    if names[-1] != "Count" or len(set(names)) != len(names):
        raise ValueError("Incompatible EField")
    return names[:-1]


def unique(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"Chave repetida: {key}")
        result[key] = value
    return result


def compare(data, names):
    if not isinstance(data, dict) or set(data) != {"target", "before", "after", "undo"}:
        raise ValueError("Esperava target, before, after e undo")
    target = data["target"]
    if target not in names or target == "Sex":
        raise ValueError("Invalid target field")
    for step in ("before", "after", "undo"):
        values = data[step]
        if not isinstance(values, dict) or set(values) != set(names):
            raise ValueError(f"{step}: incomplete or unknown fields")
        for key, value in values.items():
            if not isinstance(value, str) or not re.fullmatch(r"[A-Za-z0-9_.-]+", value):
                raise ValueError(f"{step}.{key}: use a local identifier")
    changed = [key for key in names if data["before"][key] != data["after"][key]]
    if changed != [target]:
        raise ValueError(f"Expected only {target}, but {changed} changed")
    if data["undo"] != data["before"]:
        raise ValueError("Undo did not restore the initial state")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run", help="Name of the run inside output/")
    parser.add_argument("--init", metavar="FIELD", help="Create an empty sheet without overwriting")
    args = parser.parse_args()
    try:
        if not re.fullmatch(r"[a-z0-9][a-z0-9_-]*", args.run):
            raise ValueError("Invalid run name")
        folder = ROOT / "output" / args.run
        path = folder / "appearance.json"
        if path.resolve() != path:
            raise ValueError("Use a local folder without redirects")
        names = fields()
        if args.init is not None:
            if args.init not in names or args.init == "Sex":
                raise ValueError("Escolhe " + ", ".join(names[1:]))
            data = {"target": args.init}
            for step in ("before", "after", "undo"):
                data[step] = dict.fromkeys(names)
            folder.mkdir(parents=True, exist_ok=True)
            with path.open("x", encoding="utf-8") as out:
                json.dump(data, out, indent=2)
            print(path)
        else:
            compare(json.loads(path.read_text("utf-8-sig"), object_pairs_hook=unique), names)
            print("Only the requested field changed and undo restored the recorded values.")
    except (OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
