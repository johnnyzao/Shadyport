"""Final furniture meshes against their sources, without Unreal: python Tests/furniture_meshes.py

Every row of ShadyportFurnitureMeshes.h must match the prop.json, the exported FBX and the block kit, every borrowed
sheet must exist and every decoration of the TestZone town must have the size reserved for it in the plan.
"""
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ENV = ROOT / "Assets/Environments"
fails = []


def check(ok, *what):
    if not ok:
        fails.append(" ".join(map(str, what)))


def close(a, b):
    return all(abs(x - y) < .06 for x, y in zip(a, b))


number = r"-?[\d.]+"
vector = rf"FVector\(({number}),({number}),({number})\)"
source = (ROOT / "Source/Shadyport/Gameplay/ShadyportFurnitureMeshes.h").read_text(encoding="utf-8")
kit = (ROOT / "Source/Shadyport/Gameplay/Heists/HouseBlocks.inl").read_text(encoding="utf-8")
names = {int(n) - 1: name for n, name in re.findall(r"^\| (\d\d) \|.*?Interiors/(\w+)/",
         (ROOT / "Docs/Bay-Interiors-Inventory.md").read_text(encoding="utf-8"), re.M)}
props = {p.parent.parent.name: p for p in ENV.glob("*/*/final/prop.json")}

rows = re.findall(r'\{(\d+),TEXT\("(\w+)"\),(nullptr|TEXT\("\w+"\)),(true|false),\{(.*?)\}\},?\n(?=\s*(?:\{\d|\}))', source, re.S)
check(len(rows) == 27, "rows read:", len(rows))
for model, name, body, closed, moves in rows:
    model = int(model)
    check(names[model] == name, model, name, "is", names[model], "in the inventory")
    found = re.findall(rf'\{{TEXT\("(\w+)"\),{vector},{vector},({number}),({number})(,true)?\}}', moves)
    if name == "DrawerChest":
        for suffix, *_ in found:
            check((ENV / f"Interiors/DrawerChest/final/fbx/SM_DrawerChest{suffix}_L0.fbx").exists(), name, suffix)
        continue
    prop = json.loads(props[name].read_text(encoding="utf-8"))
    extras = re.findall(rf'\{{TEXT\("(\w+)"\),{vector},{vector},({number}),({number}),({number}),({number})(,true)?\}}', moves)
    wanted = ([""] if closed == "true" else []) + ([body[6:-2]] if body != "nullptr" else []) + [m[0] for m in found + extras]
    check(sorted(wanted) == sorted(prop["meshes"]), name, "meshes", wanted, list(prop["meshes"]))
    block = re.search(rf"if \(Model=={model}\)\s*\{{(.*?)\n\}}", kit, re.S)[1]
    pivots = []
    for line in block.splitlines():
        part = re.findall(vector, line)
        turn = re.search(rf"\),({number}),({number}),(?:true|false)", line)
        if part and (any(float(v) for v in part[3]) or float(turn[1]) or float(turn[2])):
            key = tuple(map(float, part[2])), float(turn[1]), float(turn[2])
            if key not in pivots:
                pivots.append(key)
    for i, (suffix, px, py, pz, sx, sy, sz, yaw, pitch, lifts) in enumerate(found):
        rule = prop["meshes"][suffix]
        move = next(v for k, v in prop["moves"].items() if [k] == rule["parts"])
        check(close(map(float, (px, py, pz)), rule.get("pivot_cm") or (0, 0, 0)), name, suffix, "pivot")
        if lifts:
            continue
        check(close(map(float, (sx, sy, sz)), move.get("offset_cm", (0, 0, 0))), name, suffix, "slide")
        check((float(yaw), float(pitch)) == (move.get("yaw", 0), move.get("pitch", 0)), name, suffix, "angle")
        # Same hinge side as the blocks. The final angle is the one checked in the prop.json.
        check(all((float(a) > 0) == (b > 0) and (float(a) < 0) == (b < 0) for a, b in zip((yaw, pitch), pivots[i][1:])),
              name, suffix, "group", i, "turns the other way in the kit")
    for suffix, px, py, pz, sx, sy, sz, roll, of, start, end, always in extras:
        rule = prop["meshes"][suffix]
        move = prop["moves"].get(rule["parts"][0], {})
        parent = move.get("parent")
        carrier = found[int(of)][0] if int(of) >= 0 else None
        check((prop["meshes"][carrier]["parts"] == [parent]) if carrier else parent is None, name, suffix, "rides on the wrong part")
        check(close(map(float, (px, py, pz)), rule.get("pivot_cm") or (0, 0, 0)), name, suffix, "pivot")
        check(close(map(float, (sx, sy, sz)), move.get("offset_cm", (0, 0, 0))), name, suffix, "slide")
        check(float(roll) == move.get("roll", 0), name, suffix, "roll")
        # In the source the lock takes the first 42% of the whole opening. In the game it has its own time.
        first, last = move.get("phase", (0, 0))
        check(close((float(start), float(end)), (first / .42, last / .42)), name, suffix, "time")
        # Glass left out of the closed mesh has to be drawn with it, unless a solid door hides it.
        check(bool(always) == (rule.get("glass") is not None and name != "Fridge"), name, suffix, "drawn closed")
goods = (ROOT / "Source/Shadyport/Visuals/Characters/ShadyportLootGesture.cpp").read_text(encoding="utf-8")
bottles = re.search(r"Bottles\[\]=\{(.*?)\};", goods)[1]
shown = re.findall(r'TEXT\("(\w+)"\)', bottles) + re.findall(r"SM_ShelfGoods_(\w+)\"", goods)
check(len(shown) == 8, "goods read:", shown)
for name in shown:
    check((ENV / f"Interiors/ShelfGoods/final/fbx/SM_ShelfGoods_{name}_L0.fbx").exists(), "ShelfGoods", name)

for name, path in props.items():
    prop, folder = json.loads(path.read_text(encoding="utf-8")), path.parent
    check(prop["id"] == name and prop["content"] == "Interiors", name, "id or content")
    for tag in ("BaseColor", "Normal", "ORM"):
        check((folder / prop["sheet"] / f"T_{prop['family']}_{tag}.png").exists(), name, "sheet", tag)
    triangles = json.loads((folder / "fbx/triangles.json").read_text())
    for suffix in prop["meshes"]:
        for lod in range(3):
            mesh = f"SM_{name}{suffix}_L{lod}"
            check(mesh in triangles and (folder / f"fbx/{mesh}.fbx").exists(), "missing", mesh)

plan = (ROOT / "Source/Shadyport/Visuals/ShadyportTestTownPlan.inl").read_text(encoding="utf-8")
town = set(re.findall(rf"^TOWN_PROP\((\w+),{number},{number},{number},({number}),({number}),({number}),", plan, re.M))
for name, *size in town:
    check(name in props, name, "has no model")
    if name in props:
        real = json.loads(props[name].read_text(encoding="utf-8"))["size_cm"]
        check(close(map(float, size), real), name, "is", real, "and the plan reserves", size)

if fails:
    raise SystemExit("\n".join("FAIL " + f for f in fails))
print(f"PASS {len(rows)} rows, {len(props)} pieces, {len(town)} decorations of the town")
