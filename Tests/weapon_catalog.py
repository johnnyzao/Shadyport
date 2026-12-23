"""Check weapon IDs, public names, prices and links to the Unreal packages."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Source/Shadyport"
CONTENT = ROOT / "Content/Shadyport"
# Order is persisted in profiles and replicated by design index.
MODELS = [
    ("MK4-A", 3), ("PX9-S", 0),
    ("R-880", 0), ("AWX", 4),
    ("KA-47", 3), ("MX7", 0),
    ("GR-12", 0), ("VX-9", 0),
    ("Desert Hawk", 0),
]


def read(path):
    return (SOURCE / path).read_text(encoding="utf-8-sig")


def main():
    designs = read("Gameplay/Equipment/ShadyportShipyard.h").split("Designs[]={", 1)[1].split("};", 1)[0]
    rows = re.findall(r'\{TEXT\("([^"]+)"\),TEXT\("([^"]+)"\)', designs)
    prices = re.findall(r'\{TEXT\("([^"]+)"\),\{[0-9,]+\}\}', read("Gameplay/ShadyportShops.cpp"))
    translations = read("Core/ShadyportPortuguese.inl")
    assert len(rows) == len(MODELS)
    assert sorted(prices) == sorted(model[0] for model in MODELS)
    cards = 0
    for row, (name, minimum) in zip(rows, MODELS):
        model_id = re.sub("[- ]", "", name)
        assert row == (model_id, name), row
        assert f'{{TEXT("{name}"),' not in translations, name
        assert (CONTENT / f"Art/HUD/Hotbar/V3Adaptive/T_Hotbar_{model_id}.uasset").is_file(), name
        for rarity in range(minimum, 6):
            path = CONTENT / f"Art/Clay/HUD/Inventory/Weapons/V3Adaptive/T_Weapon_{model_id}_{rarity}.uasset"
            assert path.is_file(), path
            cards += 1
    for package in re.findall(r'"/Game/Shadyport/([^"]+)"', designs):
        assert (CONTENT / (package + ".uasset")).is_file(), package
    cosmetics = re.findall(r'\{\d+, TEXT\("[^"]+"\), TEXT\("([^"]+)"\)', read("Commerce/ShadyportLocalCommerce.cpp"))
    assert cosmetics[:6] == [MODELS[i][0] for i in (0, 3, 8, 4, 5, 2)], cosmetics
    print(f"PASS {len(rows)} models, {cards} cards, 6 finishes, all referenced packages")


if __name__ == "__main__":
    main()
