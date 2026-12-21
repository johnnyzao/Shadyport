"""Static inventory of the Basement. Does not open Unreal or write to the project."""
import json
import re
from pathlib import Path


def audit(root):
    farm = root / "Assets/Environments/Farm"
    packages = root / "Content/Shadyport/Environments/Farm"
    catalog = json.loads((farm / "catalog.json").read_text(encoding="utf-8-sig"))
    if not isinstance(catalog, dict) or not catalog:
        raise ValueError("Basement catalogue empty or in an unknown format")
    source = root / "Source/Shadyport/Gameplay/Farm/ShadyportBunker.cpp"
    refresh = source.read_text(encoding="utf-8-sig").partition("FShadyportBunker::Refresh(")[2]
    before, marker, suffix = refresh.partition('"Coca/SM_Coca_"')
    arrays = re.findall(r'Names\s*\[\s*\]\s*=\s*\{([^}]+)\}', before)
    if not marker or not arrays or not re.match(r'\s*\)+\s*\+\s*Names\[Stage\]', suffix):
        raise ValueError("Review how the vase paths are built in Refresh")
    stages = re.findall(r'TEXT\("(\w+)"\)', arrays[-1])
    if not stages or len(stages) != len(set(stages)):
        raise ValueError("Missing or duplicated phases")
    expected = [farm / "Meshes" / (name + ext) for name in catalog for ext in (".glb", ".fbx")]
    expected.extend(packages / (name + ".uasset") for name in catalog)
    pots = {packages / "Coca" / f"SM_Coca_{stage}.uasset" for stage in stages}
    expected.extend(sorted(pots))
    print(f"{len(catalog)} catalogue models | {len(expected)} expected files")
    print("Vasos em Refresh:", ", ".join(stages))
    for path in sorted(set((packages / "Coca").glob("SM_Coca_*.uasset")) - pots):
        print("Outside this sequence:", path.name)
    issues = []
    for path in expected:
        if not path.is_file():
            issues.append(f"Em falta: {path.relative_to(root)}")
            continue
        with path.open("rb") as stream:
            header = stream.read(64)
        if not header or header.startswith(b"version https://git-lfs.github.com/spec/"):
            issues.append(f"Empty or LFS pointer: {path.relative_to(root)}")
    return issues


if __name__ == "__main__":
    problems = audit(Path(__file__).resolve().parents[4])
    for problem in problems:
        print(problem)
    if problems:
        raise SystemExit(1)
    print("Local presence confirmed. Loading and snap-fits still to be tested in Unreal.")
