"""Checks that the key table in ShadyportKeys.cpp follows EShadyportAction.

The table is indexed by the enum, so one entry out of place hands every later
action the key of its neighbour (Hotbar 1 answered to 2 after 18 Dec 2026).
Run: python Tests/teclas.py
"""
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parent.parent
core = root / "Source" / "Shadyport" / "Core"
header = (core / "ShadyportKeys.h").read_text(encoding="utf-8")
source = (core / "ShadyportKeys.cpp").read_text(encoding="utf-8")

body = re.search(r"enum class EShadyportAction\s*:\s*uint8\s*\{(.*?)\bCount\b", header, re.S).group(1)
actions = [name.strip() for name in body.split(",") if name.strip()]
table = re.search(r"static const FAction Actions\[[^\]]*\]=\{(.*?)\n\s*\};", source, re.S).group(1)
ids = re.findall(r'\{TEXT\("(\w+)"\),TEXT\(', table)

errors = []
if len(actions) != len(ids):
    errors.append(f"enum has {len(actions)} actions, table has {len(ids)} entries")
for index, (action, entry) in enumerate(zip(actions, ids)):
    if action != entry:
        errors.append(f"position {index}: enum {action}, table {entry}")
        break

if errors:
    print("Key table out of step with EShadyportAction:")
    for error in errors:
        print("  " + error)
    sys.exit(1)
print(f"Key table OK ({len(actions)} actions).")
