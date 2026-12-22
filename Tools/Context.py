"""Live project index and shared change-to-test mapping."""
import argparse
import json
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
# Match all relevant areas, including shared files. Arguments never come from Git.
AREAS = {
    "vehicles": ("vehicle|veiculo|fleet|frota|drift|maregt|cabin(?!et)|pneu|lugares|lambo|auroch", "drift fleet"),
    "camera": ("camera|shoulder|ombro|aim|mira|crosshair", "shoulder settings languages"),
    "animation": ("anim|pose|locom|carry|pele|skin|amplitude|gesture|gesto|character|personage|medkit|seringa", "locomotion shoulder skin amplitudes"),
    "weapons": ("weapon|arma|equipment|equipamento|estaleiro|damage|impact|caldeira|grenade", "duel languages skin amplitudes"),
    "ui": (r"/ui/|hud|menu|setting|idioma|language|portuguese|interface|bruma|teclas", "languages settings gallery"),
    "inventory": ("inventory|inventario|trade|econom|heist|farm|cash|fieldgrid|loja|commerce", "rules languages testzone network"),
    "network": ("online|network|replic|guild|net[./]|server", "network duel"),
    "world": ("baia|bahia|testzone|foz|/maps/", "rules testzone coast"),
    "audio": ("audio|sound|sfx|ecos", "rules"),
    "tools": (r"^tools/|^tests/|agents\.md|/Rules/|^\.agents/", "qa"),
    "queues": (r"bulk\.py|compilar\.ps1|testar\.py|copia\.py", "bulk queues buildqueue"),
    "launch": (r"queued\.ps1|walkthrough\.ps1|gallery\.ps1|teams\.py|test-shadyport\.ps1", "guard queues"),
    "mcp": (r"atelier/.*\.ps1|mcp\.ps1", "mcp"),
}


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT).decode("utf-8", "replace")


def changes(base="HEAD"):
    tracked = git("diff", "--no-renames", "--name-only", "-z", base, "--")
    others = git("ls-files", "-z", "--others", "--exclude-standard")
    return sorted(set(filter(None, (tracked + others).split("\0"))))


def areas(path):
    path = path.replace("\\", "/").lower()
    return [key for key, (pattern, _) in AREAS.items() if re.search(pattern, path)]


def index(query):
    key = query.lower()
    scopes = [key] if key in AREAS else areas(key)
    files = git("ls-files", "-z", "--cached", "--others", "--exclude-standard",
                "--", "Tools", "Tests", "Source", "Docs", "AGENTS.md", ".agents").split("\0")
    result = {"areas": scopes, "tests": sorted({t for k in scopes for t in AREAS[k][1].split()}),
              "rules": ["AGENTS.md", "Docs/Rules/Studio.md", "Docs/Rules/Development.md"]}
    if set(scopes) - {"tools", "queues", "launch", "mcp"}:
        result["rules"].extend(["Docs/Rules/Game.md", "Docs/Rules/Interface.md"])
    if {"weapons", "animation", "vehicles", "world", "audio"} & set(scopes):
        result["rules"].append("Docs/Rules/Assets.md")
    if {"weapons", "animation"} & set(scopes):
        result["rules"].append("Docs/Rules/Animation.md")
    if {"weapons", "audio"} & set(scopes):
        result["rules"].append("Docs/Rules/Sound.md")
    for path in sorted(set(files)):
        if not path or not (ROOT / path).is_file():
            continue
        if key not in path.lower() and not set(scopes).intersection(areas(path)):
            continue
        group = path.split("/")[0]
        if path.startswith("Source/Shadyport/Tests/"):
            group = "Tests"
        result.setdefault(group, []).append(path)
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("area", nargs="?")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args()
    data = index(args.area) if args.area else {k: v.split() for k, (_, v) in AREAS.items()}
    if args.json:
        print(json.dumps(data, indent=2))
    else:
        for name, items in data.items():
            print(name, *items, sep="\n  " if len(items) > 8 else " ")
