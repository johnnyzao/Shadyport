"""Takes a few buildings of Porto/Gaia and Marina out of their plans for the TestZone town.

    python Tools/build_testzone_buildings.py

Writes Source/Shadyport/Visuals/ShadyportTestTownBuildings.inl: the same blocks and facade modules the city maps
are built from, in local cm, with the front door facing -Y and the pavement at zero. Runs without Unreal.
"""
import json
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Source/Shadyport/Visuals/ShadyportTestTownBuildings.inl"
PAVEMENT = 4.14
# Name in the TestZone plan: city, building.
TYPES = {
    "HouseSlim": ("PortoGaia", "porto-casa-1"),
    "HouseNarrow": ("PortoGaia", "porto-casa-2"),
    "HouseDeep": ("PortoGaia", "porto-casa-3"),
    "HouseLow": ("Marina", "marina-casa-2"),
    "HouseWide": ("Marina", "marina-casa-3"),
    "BlockSlim": ("PortoGaia", "porto-predio-3"),
    "BlockWide": ("Marina", "marina-predio-1"),
    "BlockLow": ("Marina", "marina-predio-2"),
    "BlockCorner": ("PortoGaia", "porto-predio-de-esquina-1"),
    "Passage": ("PortoGaia", "porto-predio-com-passagem-1"),
    "PassageLow": ("Marina", "marina-predio-com-passagem-1"),
    "Tower": ("Marina", "marina-torre-1"),
    "Workshop": ("PortoGaia", "gaia-oficina-2"),
    "Restaurant": ("PortoGaia", "ilha-do-meio-restaurante-1"),
    "Jeweller": ("PortoGaia", "porto-jewelry-store"),
    "Police": ("Marina", "marina-police-station"),
}
# Upper floors that turn an enterable room of the plan into a house of the city. Width of the front, depth, height of
# the room, storeys, wall, roof (gable or flat), window, width of the entrance.
OVER = {
    "OverGuns": (1000, 1000, 400, 1, "ivory", "tile", 4, 600),
    "OverCars": (1000, 1000, 400, 2, "pearl", None, 3, 600),
    "OverHouseA": (1000, 800, 300, 1, "pink", "tile", 4, 130),
    "OverHouseB": (1000, 800, 300, 2, "sky", "tile", 3, 130),
    "OverHouseC": (1000, 800, 300, 1, "sand", "tile", 4, 130),
    "OverHouseD": (1000, 800, 300, 2, "rose", "shade", 3, 130),
    "OverMarket": (1200, 900, 320, 2, "mint", None, 3, 200),
    "OverWarehouse": (1000, 1400, 450, 0, "shade", "garage", 0, 380),
    "OverPharmacy": (900, 900, 320, 1, "mint", "tile", 4, 200),
    "OverJewelry": (900, 900, 320, 2, "pearl", None, 0, 200),
}
KITS = {"Janela": "Window", "Toldo": "Awning", "Porta": "Door", "Varanda": "Balcony", "Telha": "Rooftile",
        "Correio": "Mailbox", "Barro": "Clay", "Chamine": "Chimney"}
# Drawn by the facade modules or part of the ground, as in Tools/build_porto_gaia.py.
SKIPPED = {"vidro", "toldo", "porta", "via", "ponte"}


def number(value):
    text = f"{value:.1f}".rstrip("0").rstrip(".")
    return "0" if text == "-0" else text


def take(plan, building):
    turn = math.radians(-building["yaw"])
    half = building["w"] / 2 + .9, building["d"] / 2 + .9

    def local(x, y):
        dx, dy = x - building["x"], y - building["y"]
        return dx * math.cos(turn) - dy * math.sin(turn), dx * math.sin(turn) + dy * math.cos(turn)

    boxes, kits = [], []
    for shape, colour, solid, x, y, z, w, d, h, yaw, pitch, roll, label in plan["pecas"]:
        u, v = local(x, y)
        if label in SKIPPED or abs(u) > half[0] or abs(v) > half[1] or z < 3.5 or max(w, d) > max(half) * 2 + 2:
            continue
        if label == "Empena":
            z -= .28
        turned = (yaw - building["yaw"] + 180) % 360 - 180
        boxes.append((shape, {"azul": "azure"}.get(plan["cores"][colour], plan["cores"][colour]), int(bool(solid)), 100 * u, 100 * v, 100 * (z - PAVEMENT),
                      100 * w, 100 * d, 100 * h, turned, pitch, roll))
    for name, x, y, z, w, d, h, yaw in plan["kits"]:
        u, v = local(x, y)
        if abs(u) > half[0] or abs(v) > half[1]:
            continue
        stem = name.rstrip("0123456789")
        turned = (yaw - building["yaw"] + 180) % 360 - 180
        kits.append((KITS.get(stem, stem) + name[len(stem):], 100 * u, 100 * v, 100 * (z - PAVEMENT), w, d, h, turned))
    # A house next door in the city can reach into the search area: keep only what touches this building's own walls.
    walls = [b for b in boxes if b[2] or b[8] >= 200]
    boxes = [b for b in boxes if b[2] or b[5] > 200 or min(gap(b[2:], w) for w in walls) < 60]
    return boxes, [k for k in kits if min(gap(k, w) for w in walls) < 60]


def over(w, d, room, floors, wall, roof, window, door):
    """Same proportions as the houses in the plans: 310 cm storeys, 20 degree roofs and a 60 cm cornice."""
    base, top = room + 20, room + 20 + floors * 310
    boxes, kits = [], []
    if floors:
        boxes.append((0, wall, 1, 0, 0, (base + top) / 2, w, d, top - base, 0, 0, 0))
    if roof:
        half, rise = w / 2, w / 2 * math.tan(math.radians(20))
        for side in (-1, 1):
            boxes.append((0, roof, 1, side * half / 2, 0, top + rise / 2 + 2, half / math.cos(math.radians(20)) + 6, d + 50, 46, 0, -side * 20, 0))
        step = rise * .2857
        for i, part in enumerate((.82, .5, .2)):
            boxes.append((0, "biscuit", 1, 0, 0, top + step * (i + .5), w * part, d - 10, step, 0, 0, 0))
    else:
        boxes.append((0, "ivory", 1, 0, 0, top + 30, w + 50, d + 50, 60, 0, 0, 0))
        boxes.append((0, "cloud", 1, w * .16, d * .08, top + 160, w * .5, d * .5, 200, 0, 0, 0))
    count = round(w / 310)
    for side, turn in ((-1, -180), (1, 0)):
        for floor in range(floors):
            for i in range(count):
                kits.append((f"Window{window}", (i - (count - 1) / 2) * w / count, side * d / 2, base + 155 + floor * 310, .9, 1, .85, turn))
    head = 340 if door > 300 else 240
    number_of = max(1, round(door / 330))
    for i in range(number_of):
        kits.append(("Awning1", (i - (number_of - 1) / 2) * door / number_of, -d / 2, head + 21, max(.7, door / number_of / 320), 1, 1, -180))
    return boxes, kits


def gap(kit, wall):
    turn = math.radians(-wall[9])
    dx, dy = kit[1] - wall[3], kit[2] - wall[4]
    u, v = dx * math.cos(turn) - dy * math.sin(turn), dx * math.sin(turn) + dy * math.cos(turn)
    return math.hypot(max(abs(u) - wall[6] / 2, 0), max(abs(v) - wall[7] / 2, 0), max(abs(kit[3] - wall[5]) - wall[8] / 2, 0))


def main():
    plans = {c: json.loads((ROOT / f"Assets/Maps/{c}/plan.json").read_text(encoding="utf-8")) for c in ("PortoGaia", "Marina")}
    lines = ["// Buildings of the TestZone town, taken from the city plans by Tools/build_testzone_buildings.py. Do not edit.",
             "// Local cm, front door towards -Y, pavement at zero. Scales of the modules and angles are plain numbers.",
             "// CITY_BOX(Type,Shape,Finish,Solid,X,Y,Z,SizeX,SizeY,SizeZ,Yaw,Pitch,Roll)   shape 0 box, 1 cylinder, 2 sphere",
             "// CITY_KIT(Type,Module,X,Y,Z,ScaleX,ScaleY,ScaleZ,Yaw)", "",
             "#ifndef CITY_BOX", "#define CITY_BOX(...)", "#endif", "#ifndef CITY_KIT", "#define CITY_KIT(...)", "#endif", ""]
    made = []
    for name, (city, wanted) in TYPES.items():
        building = next(o for o in plans[city]["objetos"] if o["id"] == wanted)
        made.append((name, *take(plans[city], building)))
    made += [(name, *over(*shape)) for name, shape in OVER.items()]
    for name, boxes, kits in made:
        assert boxes and any(b[2] for b in boxes), name
        for shape, finish, solid, *rest in boxes:
            lines.append(f"CITY_BOX({name},{shape},{finish},{solid},{','.join(map(number, rest))})")
        for module, x, y, z, w, d, h, yaw in kits:
            scale = ",".join(f"{s:.3f}".rstrip("0").rstrip(".") for s in (w, d, h))
            lines.append(f"CITY_KIT({name},{module},{number(x)},{number(y)},{number(z)},{scale},{number(yaw)})")
        lines.append("")
        print(f"{name:14} blocks {len(boxes):3}  modules {len(kits):3}")
    lines += ["#undef CITY_BOX", "#undef CITY_KIT", ""]
    OUT.write_text("\n".join(lines), encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
