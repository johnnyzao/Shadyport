"""Checks the files needed for preparation, without running the game."""

import argparse
from pathlib import Path


ROOT = Path(__file__).resolve().parents[4]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--unreal", action="store_true", help="Verificar o projeto e a fila de testes")
    parser.add_argument("--require", action="append", default=[], metavar="FILE",
                        help="Required file, absolute or relative to the root. Can be repeated.")
    args = parser.parse_args()
    files = ["AGENTS.md", "Docs/Rules/Studio.md", "Docs/Rules/Animation.md",
             "Docs/Rules/Assets.md"]
    if args.unreal:
        files.extend(["Shadyport.uproject", "Docs/Rules/Development.md",
                      "Docs/Rules/Bulk.md", "Docs/Rules/Game.md", "Tools/RunTest.py"])
    files = list(dict.fromkeys(files + args.require))
    missing = [name for name in files if not (ROOT / name).is_file()]
    for name in missing:
        print(f"Missing file: {name}")
    print(f"Files present: {len(files) - len(missing)}/{len(files)}")
    return int(bool(missing))


if __name__ == "__main__":
    raise SystemExit(main())
