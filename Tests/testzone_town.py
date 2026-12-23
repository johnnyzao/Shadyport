"""Static check of the TestZone town plan, without Unreal: python Tests/testzone_town.py [plan.inl] [--draw out.png]

Buildings, cover and decoration must leave the entrance, desks, delivery bays, targets, ramps, run-over lanes
and every position used by the TestZone tests free, must not overlap each other, and doors must be passable.
"""
import ast
import json
import math
import re
import sys
from pathlib import Path

ROOT = next(p for p in Path(__file__).resolve().parents if (p / "Shadyport.uproject").exists())
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / "Assets/Environments/TownBuildings"))
import houses  # noqa: E402
sys.path.insert(0, str(ROOT / "Assets/Environments/TownInteriors"))
import rooms as interiors  # noqa: E402

args = sys.argv[1:]
draw = args.pop(args.index("--draw") + 1) if "--draw" in args else None
args = [a for a in args if a != "--draw"]
PLAN = Path(args[0]) if args else ROOT / "Source/Shadyport/Visuals/ShadyportTestTownPlan.inl"
WALL, HEAD, PLAYER = 20, 240, 90
TABLE = (154, 58, 78)   # SM_CashTable: width, depth, height

# x0, y0, x1, y1 that solids must not enter.
RESERVED = {
    "entrance": (-5760, -780, -4760, 780),
    "walk from the entrance to the bays": (-5120, -150, -1700, 150),
    "weapons table": (-4060, 420, -3580, 1230),
    "turntable": (-4230, -1130, -3580, -520),
    "in front of the kiosk": (-4480, -885, -4350, -765),
    "delivery bays": (-2950, -1650, -1700, 1650),
    "apron and driving line": (-1700, -1650, 5700, 1650),
    "target access": (5700, -330, 6900, 330),
    "targets": (6960, -1720, 10100, 1720),
    "target wall": (9400, -2320, 10080, 2320),
    "south ramps and approach": (-7100, -5300, 6000, -3150),
    "north ramp": (-200, -3200, 6000, -2030),
    # Cars leave the last ramp at full speed and roll on: distances from TestRamps.
    "south ramps, landing": (6000, -5300, 9500, -3900),
    "north ramp, landing": (6000, -3300, 7900, -1900),
    "run-over lanes": (-9320, -4660, 960, -2540),
    "slalom": (-9760, 3500, -3850, 4640),
    "impact walls": (2050, 4100, 8800, 5900),
    "ring road": (-15000, 6900, 15000, 9800),
    "team probe car": (-3800, -1930, -3200, -1670),
}
# The south ramps and the run-over lanes start right beside the avenue, which is only paint.
EDGE = (-12050, -6900, 12500, 6900)   # inside the ring road and its lines
failures = []


def fail(*what):
    failures.append(" ".join(map(str, what)))


sizes = {}
order = re.findall(r"^\| (\d\d) \|.*?Interiors/(\w+)/", (ROOT / "Docs/Bay-Interiors-Inventory.md").read_text(encoding="utf-8"), re.M)
for number, name in order:
    sizes[int(number) - 1] = (name, json.loads((ROOT / f"Assets/Environments/Interiors/{name}/boxes.json").read_text(encoding="utf-8"))["size"])

# Rows of the shelves that open: standing on the board, inside the case and under the next board.
for name in interiors.ROWS:
    half, high = (43.5, 31.7) if name.startswith("Books") else (52, 33.4)
    for level, faces in enumerate(interiors.build(name)):
        at = [[v for data in faces.values() for v in data[i::6]] for i in range(3)]
        if not at[0] or max(map(abs, at[1])) > half or min(at[2]) < 0 or max(at[2]) > high or min(at[0]) < -14.5 or max(at[0]) > 23:
            fail("shelf row", name, level, [(round(min(v), 1), round(max(v), 1)) for v in at if v])

entries = []
for line in PLAN.read_text(encoding="utf-8").splitlines():
    m = re.match(r"TOWN_(\w+)\((.*)\)\s*$", line)
    if m:
        entries.append((m[1], [v if v.startswith('"') else v for v in re.findall(r'"[^"]*"|[^,]+', m[2])]))


def rect(x, y, w, d, yaw=0):
    c, s = abs(math.cos(math.radians(yaw))), abs(math.sin(math.radians(yaw)))
    a, b = w * c + d * s, w * s + d * c
    return x - a / 2, y - b / 2, x + a / 2, y + b / 2


def room(v):
    """Wall boxes at floor level, the same split as Room() in ShadyportTestTown.cpp."""
    x, y, w, d, h = map(float, v[1:6])
    side, gaps = int(v[6]), {int(v[6]): float(v[7]), (int(v[6]) + 2) % 4: float(v[8])}
    out = []
    for s in range(4):
        along = d if s % 2 == 0 else w - 2 * WALL
        sign = 1 if s < 2 else -1
        px, py = (x + sign * (w - WALL) / 2, y) if s % 2 == 0 else (x, y + sign * (d - WALL) / 2)
        gap = gaps.get(s, 0)
        if gap and not 110 <= gap < along:
            fail("door", v[0], gap)
        spans = [(-along / 2, along / 2)] if not gap else [(-along / 2, -gap / 2), (gap / 2, along / 2)]
        for a, b in spans:
            m, n = (a + b) / 2, b - a
            out.append(rect(px, py + m, WALL, n) if s % 2 == 0 else rect(px + m, py, n, WALL))
    return out, (x, y, w, d, side, gaps)


def hit(a, b, slack=0.5):
    return min(a[2], b[2]) - max(a[0], b[0]) > slack and min(a[3], b[3]) - max(a[1], b[1]) > slack


blocks = {}   # building type: solid boxes at walking height
for line in (PLAN.parent / "ShadyportTestTownBuildings.inl").read_text(encoding="utf-8").splitlines():
    m = re.match(r"CITY_BOX\((\w+),(\d),(\w+),(\d),(.*)\)$", line)
    if m:
        blocks.setdefault(m[1], [])
        x, y, z, w, d, h, yaw, pitch, roll = map(float, m[5].split(","))
        if m[4] == "1":
            blocks[m[1]].append((x, y, z - h / 2, w, d, h, yaw))

# The town works before and after the models are imported, so both sets of collision must fit. Between them, only the
# same building may overlap. Relief is what stands out
# of a model without collision, up to the top of a street lamp: awnings, sills, porches, balconies.
models = {name: houses.solids(name) for name in houses.TYPES}
relief = {}
for name in houses.TYPES:
    if name.startswith("Over"):
        continue
    mesh, parts = houses.Mesh(0), set()
    houses.TYPES[name](mesh)
    for data in mesh.faces.values():
        for i in range(0, len(data), 18):
            xs, ys, zs = data[i:i + 18:6], data[i + 1:i + 18:6], data[i + 2:i + 18:6]
            if min(zs) < 520 and min(ys) < min(b[1] for b in models[name]) + 200:
                parts.add((round(min(xs)), round(min(ys)), round(max(xs)), round(max(ys)), min(zs), max(zs)))
    relief[name] = parts


def seen(name, box):
    """Every outer side of a collision box a player can touch needs a visible wall facing out, at most a shop door behind it."""
    x0, y0, base, x1, y1, top = box
    z = max(base + 8.3, min(top - 1, 121.7))
    if base > 190 or top < 100 or min(x1 - x0, y1 - y0) < 100:
        return
    sides = [(1, x0, -1), (1, x1, 1), (0, y0, -1), (0, y1, 1)]   # axis the side runs along, its place, outwards
    for along, place, out in sides:
        across, (a, b) = 1 - along, ((y0, y1) if along else (x0, x1))
        for k in range(1, 12):
            u = a + (b - a) * k / 12 + .37
            p = (place + out, u) if along else (u, place + out)
            if any(q[0] < p[0] < q[3] and q[1] < p[1] < q[4] and q[2] < z < q[5] for q in models[name]):
                continue
            for t in walls[name]:
                n = t[0][3 + across] * out
                if n < .5:
                    continue
                (d1, e1, f1), (d2, e2, f2), (d3, e3, f3) = [(c[across], c[along], c[2]) for c in t]
                den = (f2 - f3) * (e1 - e3) + (e3 - e2) * (f1 - f3)
                if abs(den) < 1e-6:
                    continue
                g = ((f2 - f3) * (u - e3) + (e3 - e2) * (z - f3)) / den
                h = ((f3 - f1) * (u - e3) + (e1 - e3) * (z - f3)) / den
                if g > -.001 and h > -.001 and g + h < 1.001 and abs(g * d1 + h * d2 + (1 - g - h) * d3 - place) < 85:
                    break
            else:
                fail(name, "has collision without a wall at", *[round(v) for v in p])


walls = {}
for name in relief:
    walls[name] = []
    for data in houses.build(name)[0].values():
        for i in range(0, len(data), 18):
            if min(data[i + 2:i + 18:6]) < 125 and max(data[i + 2:i + 18:6]) > 8:
                walls[name].append((data[i:i + 6], data[i + 6:i + 12], data[i + 12:i + 18]))
    for box in models[name]:
        seen(name, box)
missing = set(blocks) ^ {name for name in models if models[name]}
if missing:
    fail("blocks and models differ:", sorted(missing))

dressed, lamps, guns, hung = [], [], [], []
solids, rooms, ground, buildings, skirts, obstacles = [], [], [], [], [], []   # name, rect, base, top
for kind, v in entries:
    if kind == "GROUND":
        ground.append((rect(*map(float, v[:4])), v[4]))
    elif kind == "ROOM":
        walls, info = room(v)
        rooms.append((v[0], info))
        solids += [(f"room {v[0]} {info[0]:.0f},{info[1]:.0f}", r, 0, float(v[5])) for r in walls]
    elif kind == "SOLID":
        x, y, base, w, d, h = map(float, v[:6])
        solids.append((f"solid {x:.0f},{y:.0f}", rect(x, y, w, d), base, base + h))
    elif kind == "PIECE":
        model, x, y, base, yaw = int(v[0]), *map(float, v[1:])
        name, (w, d, h) = sizes[model]
        solids.append((f"piece {name} {x:.0f},{y:.0f}", rect(x, y, d, w, yaw), base, base + h))
        obstacles.append(solids[-1])
    elif kind == "CASH":
        x, y, yaw = map(float, v)
        solids.append((f"cash table {x:.0f},{y:.0f}", rect(x, y, TABLE[1], TABLE[0], yaw), 0, TABLE[2]))
        obstacles.append(solids[-1])
    elif kind == "BUILDING":
        x, y, yaw = map(float, v[1:])
        name = f"building {v[0]} {x:.0f},{y:.0f}"
        if yaw % 90 or v[0] not in models:
            fail(name, "has an odd angle or no model")
            continue
        buildings.append(name)
        c, s = round(math.cos(math.radians(yaw))), round(math.sin(math.radians(yaw)))
        for bx, by, base, w, d, h, turn in blocks.get(v[0], []):
            if base + h > 1:
                solids.append((name, rect(x + bx * c - by * s, y + bx * s + by * c, w, d, yaw + turn), base, base + h))
        for x0, y0, base, x1, y1, top in models[v[0]]:
            bx, by = (x0 + x1) / 2, (y0 + y1) / 2
            solids.append((name, rect(x + bx * c - by * s, y + bx * s + by * c, x1 - x0, y1 - y0, yaw), base, top))
        for x0, y0, x1, y1, base, top in relief.get(v[0], ()):
            bx, by = (x0 + x1) / 2, (y0 + y1) / 2
            skirts.append((name, rect(x + bx * c - by * s, y + bx * s + by * c, x1 - x0, y1 - y0, yaw), base, top))
    elif kind == "INTERIOR":
        dressed.append((v[0], float(v[1]), float(v[2])))
    elif kind == "LAMP":
        lamps.append(tuple(map(float, v[:3])))
    elif kind == "GUN":
        guns.append((v[0], float(v[1]), float(v[2])))
    elif kind == "HUNG":
        hung.append((v[0], *map(float, v[1:])))
    elif kind == "PROP":
        x, y, yaw, w, d, h = map(float, v[1:7])
        solids.append((f"prop {v[0]} {x:.0f},{y:.0f}", rect(x, y, d, w, yaw), 0, h))
        if h > 400:
            # A lamp is a post at the back of its footprint, with the arm over the street
            back, turn = d / 2 - 10, math.radians(yaw)
            obstacles.append((solids[-1][0], rect(x - math.cos(turn) * back, y - math.sin(turn) * back, 16, 16), 0, h))
        else:
            obstacles.append(solids[-1])

for name, r, base, top in solids:
    if base >= HEAD:
        continue
    if not (EDGE[0] < r[0] and r[2] < EDGE[2] and EDGE[1] < r[1] and r[3] < EDGE[3]):
        fail("outside the area:", name)
    for zone, z in RESERVED.items():
        if hit(r, z):
            fail(name, "stands in", zone)

for i, (a, r, b0, t0) in enumerate(solids):
    for b, q, b1, t1 in solids[i + 1:]:
        if hit(r, q, 1) and min(t0, t1) - max(b0, b1) > 1 and a != b and not (a.startswith("solid") and b.startswith("solid")):
            fail(a, "overlaps", b)

streets = [q for q, finish in ground if finish == "road"]
clashes = set()
for name, r, low, high in skirts:
    for other, q, base, top in obstacles:
        if low < top and base < high and hit(r, q, -1):
            clashes.add(f"front of {name} runs into {other}")
    clashes |= {f"front of {name} stands on the road" for q in streets if low < 190 and hit(r, q, 1)}
for clash in sorted(clashes):
    fail(clash)

for name, (x, y, w, d, side, gaps) in rooms:
    for s, gap in gaps.items():
        if not gap:
            continue
        sign = 1 if s < 2 else -1
        path = rect(x + sign * w / 2, y, 2 * PLAYER + 60, min(gap, 110)) if s % 2 == 0 else rect(x, y + sign * d / 2, min(gap, 110), 2 * PLAYER + 60)
        for other, r, base, top in solids:
            if base < 200 and hit(r, path):
                fail("door of", name or f"{x:.0f},{y:.0f}", "blocked by", other)

# Everything that opens needs room for the player in front of it.
for kind, v in entries:
    if kind != "PIECE" or int(v[0]) >= 26 or float(v[3]):
        continue
    name, (w, d, h) = sizes[int(v[0])]
    x, y, yaw = float(v[1]), float(v[2]), math.radians(float(v[4]))
    reach = d / 2 + 45
    spot = rect(x + math.cos(yaw) * reach, y + math.sin(yaw) * reach, 70, 70)
    for other, r, base, top in solids:
        if base < 180 and hit(r, spot):
            fail("no room to open", name, v[1], v[2], "because of", other)

# The loot test corner: one table and one chest of drawers, in the same room, with the whole front of the table free for the player.
tables = [tuple(map(float, v)) for kind, v in entries if kind == "CASH"]
chests = [(float(v[1]), float(v[2])) for kind, v in entries if kind == "PIECE" and v[0] == "0"]
if len(tables) != 1 or len(chests) != 1:
    fail("the loot corner needs one cash table and one chest of drawers")
else:
    x, y, yaw = tables[0]
    turn = math.radians(yaw)
    reach = TABLE[1] / 2 + 45
    front = rect(x + math.cos(turn) * reach, y + math.sin(turn) * reach, 80, TABLE[0], yaw)
    for other, r, base, top in solids:
        if base < 180 and hit(r, front):
            fail("no room before the cash table because of", other)
    inside = lambda px, py: [i for i, (_, q) in enumerate(rooms) if abs(px - q[0]) < q[2] / 2 and abs(py - q[1]) < q[3] / 2]
    if not inside(x, y) or inside(x, y) != inside(*chests[0]):
        fail("the cash table and the chest of drawers are not in the same room")
    # Before the chest the key must open it, not take money: the pickup reaches 87 cm to each side of the table
    aside = abs((chests[0][1] - y) * math.cos(turn) - (chests[0][0] - x) * math.sin(turn))
    if aside < 87 + 40:
        fail("the cash table takes the key in front of the chest of drawers")

# The dressing: every room has its own, and it leaves the furniture that opens, the doors and the kiosk free.
if {name for name, _, _ in dressed} != set(interiors.TYPES):
    fail("rooms without dressing:", sorted(set(interiors.TYPES) ^ {name for name, _, _ in dressed}))
for name, X, Y in dressed:
    place = [info for _, info in rooms if info[:2] == (X, Y)]
    if not place:
        fail("dressing outside a room:", name)
        continue
    x, y, w, d, side, gaps = place[0]
    boxes = [(rect(X + (a + p) / 2, Y + (b + q) / 2, p - a, q - b), c, e) for a, b, c, p, q, e in interiors.solids(name)]
    for r, base, top in boxes:
        for px, py, turn in tables:
            reach = math.radians(turn)
            front = rect(px + math.cos(reach) * 45, py + math.sin(reach) * 45, TABLE[1] + 90, TABLE[0], turn)
            if base < 180 and hit(r, front):
                fail(name, "dressing runs into the cash table", *[round(q) for q in r])
        for kind, v in entries:
            if kind != "PIECE":
                continue
            piece, (pw, pd, ph) = sizes[int(v[0])]
            px, py, pz, yaw = map(float, v[1:])
            if hit(r, rect(px, py, pd, pw, yaw), 3) and min(top, pz + ph) - max(base, pz) > 3:
                fail(name, "dressing runs into", piece, *[round(q) for q in r])
            # The chair of the desk belongs in front of it
            reach, turn = pd / 2 + 40, math.radians(yaw)
            sx, sy = px + math.cos(turn) * reach, py + math.sin(turn) * reach
            if int(v[0]) < 26 and piece != "Desk" and base < 150 and top > 30 and r[0] < sx < r[2] and r[1] < sy < r[3]:
                fail(name, "dressing blocks", piece, *[round(q) for q in r])
        for s, gap in gaps.items():
            sign = 1 if s < 2 else -1
            path = rect(x + sign * (w / 2 - 55), y, 110, min(gap, 200)) if s % 2 == 0 else rect(x, y + sign * (d / 2 - 55), min(gap, 200), 110)
            if gap and base < 180 and hit(r, path):
                fail(name, "dressing blocks a door", *[round(q) for q in r])
        if base < 180 and hit(r, RESERVED["in front of the kiosk"]):
            fail(name, "dressing blocks the kiosk")
for x, y, z in lamps:
    if not any(abs(x - q[0]) < q[2] / 2 and abs(y - q[1]) < q[3] / 2 for _, q in rooms):
        fail("lamp outside a room", x, y)
if sorted(g[0] for g in guns) != sorted(g[0] for g in interiors.GUNS):
    fail("the table does not hold the nine weapons")

# The boards: the weapons of the plan stand on the face of the board where rooms.py puts their pegs, inside it and apart.
shop = next((info for name, info in rooms if name.strip(chr(34)) == "GUN SHOP"), None)
if not shop or not hung:
    fail("the gun shop or its wall weapons are missing")
else:
    face = [shop[2] / 2 - 24, shop[3] / 2 - 24]   # wall 20, dressing 1, board 3
    place = {0: lambda a: (face[0], a, -90), 1: lambda a: (a, face[1], 0), 3: lambda a: (a, -face[1], 180)}
    want = [(n, shop[0] + place[s](a)[0], shop[1] + place[s](a)[1], z, place[s](a)[2]) for n, s, a, z in interiors.HUNG]
    if sorted(hung) != sorted(want):
        fail("wall weapons differ between the plan and rooms.py", sorted(set(hung) ^ set(want)))
    if sorted(n for n, s, _, _ in interiors.HUNG if s == 0) != sorted(g[0] for g in interiors.GUNS):
        fail("the large board does not show the nine weapons")
    for side, (along, base, w, h) in interiors.BOARDS.items():
        spots = [(n, (a - interiors.HELD[n][0] / 2, z - interiors.HELD[n][1] / 2, a + interiors.HELD[n][0] / 2, z + interiors.HELD[n][1] / 2))
                 for n, s, a, z in interiors.HUNG if s == side]
        for i, (n, r) in enumerate(spots):
            if r[0] < along - w / 2 + 3 or r[2] > along + w / 2 - 3 or r[1] < base + 3 or r[3] > base + h - 3:
                fail(n, "hangs out of its board", *[round(q, 1) for q in r])
            # Nothing solid of the shop, such as the shelves under the boards, reaches the weapon
            a, deep = (r[0] + r[2]) / 2, interiors.HELD[n][2] + 3
            x, y, turn = place[side](a)
            x, y = (x - deep / 2, y) if side == 0 else (x, y - math.copysign(deep / 2, y))
            spot = rect(shop[0] + x, shop[1] + y, interiors.HELD[n][0], deep, turn)
            inside = [("dressing", rect(shop[0] + (b[0] + b[3]) / 2, shop[1] + (b[1] + b[4]) / 2, b[3] - b[0], b[4] - b[1]), b[2], b[5]) for b in interiors.solids("Guns")]
            for other, q, low, high in inside + [o for o in solids if not o[0].startswith(("room", "building"))]:
                if low < r[3] and high > r[1] and hit(spot, q):
                    fail(n, "on the board runs into", other)
            # The EQUIPMENT plate of ShadyportBlockScene.cpp starts at 345.5
            if side == 0 and r[3] > 342:
                fail(n, "runs under the sign")
            for other, q in spots[i + 1:]:
                if hit(r, q, -3):
                    fail(n, "is too close to", other, "on the board")

steps = sorted(top for n, r, b, top in solids if n.startswith("solid -9510") and b == 0)
if any(b - a > 45 for a, b in zip([0] + steps, steps)):
    fail("stairs too steep", steps)

if draw:
    from PIL import Image, ImageDraw
    k = 1 / 14
    at = lambda r: [(r[0] + 12500) * k, (r[1] + 7000) * k, (r[2] + 12500) * k, (r[3] + 7000) * k]
    im = Image.new("RGB", (int(25000 * k), int(14000 * k)), "#e9dfc9")
    p = ImageDraw.Draw(im)
    tone = {"road": "#5c6470", "paving": "#c9c2b4", "floor": "#d8cdb8", "foam": "#ffffff"}
    for r, finish in ground:
        p.rectangle(at(r), fill=tone.get(finish, "#cccccc"))
    for zone, z in RESERVED.items():
        p.rectangle(at(z), outline="#c0504d")
        p.text((at(z)[0] + 3, at(z)[1] + 2), zone, fill="#a03030")
    for name, r, base, top in solids:
        if base < HEAD:
            p.rectangle(at(r), fill={"room": "#22324f", "soli": "#7a5534", "piec": "#d9822b", "buil": "#8f6fa8", "prop": "#2f7d6b", "cash": "#4f9d45"}[name[:4]])
    im.save(draw)

if failures:
    print("\n".join("FAIL " + f for f in failures))
    sys.exit(1)
print(f"PASS TestZone town: {len(buildings)} city buildings, {len(rooms)} rooms, {len(solids)} solids, {sum(k == 'PIECE' for k, _ in entries)} pieces, {len(RESERVED)} reserved zones clear")
