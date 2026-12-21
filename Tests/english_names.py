"""Track the move to English folder, file and code names, and catch references broken on the way.

  python -B Tests/english_names.py report            names still in Portuguese, per scope
  python -B Tests/english_names.py check             fail on broken references not in the baseline
  python -B Tests/english_names.py check --update    rewrite the baseline (only after a reviewed phase)
  python -B Tests/english_names.py propose <folder>  proposed English names under a folder

The map is Tools/rename_map.json. Docs text and the PT-PT translation table stay in Portuguese.
"""
import argparse
import json
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MAP = ROOT / "Tools/rename_map.json"
BASELINE = ROOT / "Tests/Fixtures/english_names_baseline.json"
TOKEN = re.compile(r"[A-Z]?[a-z]+|[A-Z]+(?![a-z])")
CODE_SUFFIXES = {".py", ".ps1", ".cjs", ".mjs", ".js", ".json", ".cpp", ".h", ".inl", ".cs", ".md", ".ini", ".yaml"}
PATH_REF = re.compile(r"(?<![\w/.-])((?:Assets|Docs|Tools|Tests)/[\w./-]*[\w])")
GAME_REF = re.compile(r"/Game/Shadyport(?:/[\w]+)+")
LINK = re.compile(r"\]\(([^)\s]+)\)")


def load_map():
    data = json.loads(MAP.read_text(encoding="utf-8"))
    keep = {n.lower() for n in data["keep"]["names"]}
    words = {k.lower(): v for k, v in data["terms"].items() if k != "note"}
    for name, entry in data["decisions"].items():
        if name != "note" and re.fullmatch(r"[A-Za-z]+", name):
            words[name.lower()] = entry["en"]
    for name in keep:
        words.pop(name, None)
    return data, words, keep


def tokens(name):
    stem = name.split(".")[0] if not name.startswith(".") else name
    out = []
    for part in re.split(r"[^A-Za-z]+", stem):
        out += TOKEN.findall(part)
    return [t.lower() for t in out]


def portuguese(name, words):
    return [t for t in tokens(name) if t in words]


def walk(data, scope):
    skip = set(data["skip_dirs"])
    base = ROOT / scope
    if not base.exists():
        return
    stack = [base]
    while stack:
        folder = stack.pop()
        for path in sorted(folder.iterdir()):
            if path.is_dir():
                if path.name in skip or (path / "Shadyport.uproject").exists() and path != ROOT:
                    continue
                yield path
                stack.append(path)
            else:
                yield path


def rel(path):
    return path.relative_to(ROOT).as_posix()


def report(data, words):
    excluded = set(data["excluded_files"])
    summary = {}
    for scope in data["scopes"]:
        dirs = files = 0
        seen = Counter()
        for path in walk(data, scope):
            if rel(path) in excluded:
                continue
            hits = portuguese(path.name, words)
            if not hits:
                continue
            seen.update(hits)
            if path.is_dir():
                dirs += 1
            else:
                files += 1
        summary[scope] = {"folders": dirs, "files": files}
        top = ", ".join(f"{t} {n}" for t, n in seen.most_common(8))
        print(f"{scope}: {dirs} folders, {files} files in Portuguese. {top}")
    idents = code_identifiers(words, excluded)
    summary["identifiers"] = {"distinct": len(idents), "uses": sum(idents.values())}
    print(f"C++ identifiers in Portuguese: {len(idents)} distinct, {sum(idents.values())} uses. "
          + ", ".join(f"{k} {v}" for k, v in idents.most_common(10)))
    return summary


def code_identifiers(words, excluded):
    found = Counter()
    strip = re.compile(r'"(?:[^"\\\n]|\\.)*"|//[^\n]*|/\*.*?\*/', re.S)
    for path in (ROOT / "Source/Shadyport").rglob("*"):
        if path.suffix not in (".h", ".cpp", ".inl", ".cs") or rel(path) in excluded:
            continue
        source = strip.sub("", path.read_text(encoding="utf-8", errors="ignore"))
        for name in re.findall(r"\b[A-Za-z_]\w{2,}\b", source):
            if any(t in words for t in (x.lower() for x in TOKEN.findall(name))):
                found[name] += 1
    return found


def text_files(folders):
    for folder in folders:
        base = ROOT / folder
        if base.is_file():
            yield base
            continue
        if not base.exists():
            continue
        for path in base.rglob("*"):
            parts = set(path.relative_to(ROOT).parts)
            if parts & {"node_modules", "__pycache__", "Binaries", "Intermediate", "Saved", "DerivedDataCache", "Content"}:
                continue
            if path.is_file() and path.suffix.lower() in CODE_SUFFIXES:
                yield path


def broken_references():
    broken = set()
    # Markdown links, relative to the page.
    for path in text_files(["AGENTS.md", "CLAUDE.md", "README.md", "RESOURCE_INDEX.md", "Docs", ".agents/skills", "Assets", "Tools", "Tests"]):
        if path.suffix != ".md":
            continue
        for link in LINK.findall(path.read_text(encoding="utf-8", errors="ignore")):
            target = link.split("#")[0].strip("<>")
            if not target or re.match(r"[a-z]+:", target) or target.startswith(("/", "../AGENTS.md")):
                continue
            target = re.sub(r"%20", " ", target)
            if not (path.parent / target).exists():
                broken.add(f"link {rel(path)} -> {target}")
    # Repository paths written in code, scripts and instructions.
    for path in text_files(["AGENTS.md", "CLAUDE.md", "Tools", "Tests", "Source/Shadyport", ".agents/skills", ".claude", "Config"]):
        if path.suffix == ".md" and path.parts[-2:] != ("Shadyport", path.name) and "skills" not in path.parts and path.name not in ("AGENTS.md", "CLAUDE.md"):
            continue
        if path == MAP or path == BASELINE:
            continue
        text = path.read_text(encoding="utf-8", errors="ignore").replace("\\\\", "/").replace("\\", "/")
        for ref in set(PATH_REF.findall(text)):
            if re.search(r"[*<>{}$%]|\.\.\.", ref) or ref.endswith((".", "/")):
                continue
            if not (ROOT / ref).exists() and not _prefix_exists(ref):
                broken.add(f"path {rel(path)} -> {ref}")
        # Redirects name the old path on purpose: private assets still ask for it.
        text = re.sub(r"\bOldName=\"[^\"]*\"", "", text)
        if "Tools/Caldera" in rel(path):
            continue
        for ref in set(GAME_REF.findall(text)):
            local = ROOT / "Content" / ref[len("/Game/"):]
            if local.is_dir() or local.with_suffix(".uasset").exists() or local.with_suffix(".umap").exists():
                continue
            # Object paths and folders still being built in code: accept a package one level up.
            parent = local.parent
            if parent.with_suffix(".uasset").exists() or parent.with_suffix(".umap").exists():
                continue
            if parent.is_dir() and any(p.name.startswith(local.name) for p in parent.iterdir()):
                continue
            broken.add(f"asset {rel(path)} -> {ref}")
    return broken


def _prefix_exists(ref):
    # A path written as a prefix in code, joined to a name later, counts when a sibling starts with it.
    target = ROOT / ref
    parent = target.parent
    return parent.is_dir() and any(p.name.startswith(target.name) for p in parent.iterdir())


def english_name(name, words):
    """Swap each Portuguese token for its English word, keeping the case style and everything else."""
    out, last = [], 0
    for match in TOKEN.finditer(name):
        part = match.group()
        swap = words.get(part.lower())
        if swap is None:
            continue
        if part.isupper() and len(part) > 1:
            swap = swap.upper()
        elif part[0].isupper():
            swap = swap[0].upper() + swap[1:]
        else:
            swap = swap.lower()
        out += [name[last:match.start()], swap]
        last = match.end()
    return "".join(out) + name[last:]


def propose(words, folder):
    base = ROOT / folder
    if not base.exists():
        sys.exit(f"Missing folder: {folder}")
    for path in sorted([base, *base.rglob("*")]):
        if set(path.relative_to(ROOT).parts) & {"node_modules", "__pycache__"}:
            continue
        if portuguese(path.name, words):
            print(f"{rel(path)}  ->  {english_name(path.name, words)}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("action", choices=("report", "check", "propose"), nargs="?", default="report")
    parser.add_argument("folder", nargs="?")
    parser.add_argument("--update", action="store_true", help="rewrite the baseline")
    args = parser.parse_args()
    data, words, keep = load_map()
    for name, entry in data["decisions"].items():
        if name != "note" and not entry.get("en"):
            sys.exit(f"Decision without an English name: {name}")
    if args.action == "report":
        report(data, words)
        return 0
    if args.action == "propose":
        if not args.folder:
            sys.exit("propose needs a folder, e.g. Tools")
        propose(words, args.folder)
        return 0
    broken = broken_references()
    if args.update or not BASELINE.exists():
        BASELINE.parent.mkdir(parents=True, exist_ok=True)
        payload = {"note": "Broken references that predate the English rename. Only shrink this list.",
                   "broken": sorted(broken)}
        BASELINE.write_text(json.dumps(payload, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
        print(f"Baseline written: {len(broken)} broken references.")
        return 0
    known = set(json.loads(BASELINE.read_text(encoding="utf-8"))["broken"])
    new = sorted(broken - known)
    fixed = len(known - broken)
    for line in new:
        print("NEW", line)
    print(f"{len(broken)} broken references, {len(new)} new, {fixed} fixed since the baseline.")
    return 1 if new else 0


if __name__ == "__main__":
    sys.exit(main())
