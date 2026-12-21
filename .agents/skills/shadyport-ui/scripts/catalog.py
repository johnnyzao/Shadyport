"""Resolves local references without copying or altering the resources."""
import argparse
from pathlib import Path


def project_root():
    for folder in (*Path(__file__).resolve().parents, Path.cwd()):
        if (folder / "Shadyport.uproject").is_file():
            return folder
    raise SystemExit("Executa o script a partir da raiz do Shadyport.")



root = project_root()
docs = root / "Docs/Identity"
ui = root / "Source/Shadyport/UI"
assets = root / "Assets/Interface"
scene = docs / "Haze/InGame/scenes"
icons = assets / "HUD/HazeIcons"
areas = {
    "base": [docs/"Typography.md", docs/"Salt-Cobalt-Palette.md", ui/"ShadyportFonts.h", ui/"ShadyportHaze.h"],
    "entrada": [docs/"Entry.md", docs/"Entry/Drum.jpg", ui/"ShadyportIntro.cpp", ui/"ShadyportMenu.h"],
    "definicoes": [ui/"ShadyportSettingsPanel.cpp", ui/"ShadyportMenu.h", docs/"Entry/Drum.jpg"],
    "hud": [docs/"HUD.md", docs/"HUD-Functions.md", scene/"bay/HUD.png", ui/"ShadyportHazeHUD.cpp"],
    "inventario": [scene/"inventory.png", assets/"Inventory", ui/"ShadyportFieldInventoryUI.cpp", ui/"ShadyportFieldInventoryInput.cpp"],
    "mapa": [ui/"ShadyportWorldMap.cpp", ui/"ShadyportChart.h", docs/"Icons.md", icons/"Cobalt/compass.svg"],
    "icones": [docs/"Icons.md", icons/"Cobalt", icons/"Salt"],
}

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("areas", nargs="*", help=", ".join(areas))
    selection = parser.parse_args().areas
    if not selection:
        print(", ".join(areas))
        raise SystemExit
    missing = False
    for area in dict.fromkeys(["base", *selection]):
        if area not in areas:
            parser.error(f"Unknown {area}. Choose one of {', '.join(areas)}")
        print(f"[{area}]")
        for path in areas[area]:
            if not path.exists():
                missing = True
                print("EM FALTA", path)
            else:
                print(path)
                if path.parent == icons:
                    print("  ", ", ".join(p.name for p in sorted(path.glob("*.svg"))))
    raise SystemExit(int(missing))
