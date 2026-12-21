"""Checks the routing of the instructions without starting the game."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PAGES = ROOT / "Docs/Rules"


def main():
    source = ROOT / "AGENTS.md"
    body = source.read_text(encoding="utf-8")
    errors = []
    if source.stat().st_size > 24 * 1024:
        print("Warning. Root above 24 KiB. Review the margin for inherited instructions.")
    names = {"Animation", "Assets", "Bulk", "Previews", "Development", "Studio", "Interface", "Game", "Sound"}
    names.update(p.stem for p in PAGES.glob("*.md"))
    for name in sorted(names):
        route = f"Docs/Rules/{name}.md"
        if f"]({route})" not in body or not (ROOT / route).is_file():
            errors.append(f"Page missing or without routing: {route}")
    for path in [source, *PAGES.glob("*.md")]:
        for link in re.findall(r"\]\(([^)]+)\)", path.read_text(encoding="utf-8")):
            target = link.split("#")[0]
            if not target or target.startswith(("http:", "https:", "../AGENTS.md", "../.runtime/")):
                continue
            if not (path.parent / target).exists():
                errors.append(f"{path.name} points to a missing file: {target}")
    if errors:
        raise SystemExit("\n".join(errors))
    print(f"{source.stat().st_size} bytes, {len(names)} local pages routed")


if __name__ == "__main__":
    main()
