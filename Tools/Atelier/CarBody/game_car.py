"""The light game version of a drawn car: python -B Tools/Atelier/CarBody/game_car.py <car> [--from mesh|unwrap|bake|paint|files|install] [--install] [--work FOLDER]

Reads the undressed files in Assets/Vehicles/<Car>/Plain, so the approved shape stays the source. Works in output/<car>-light:
mesh    hidden faces out, lamps in, light LOD0 (light.py)
unwrap  one atlas for the whole car, mirrored halves share it (atlas_blender.py)
bake    shade from the car itself, and the fine shape of the full wheels
paint   the drawn textures of this car (cars/<car>/drawing.py)
files   LOD1 to LOD3 and the FVC files the game reads
--install looks for holes from outside and through the windows, runs Tests/car_light.py and only then copies the eight files to Content/Shadyport/Fleet.
The textures reach the game with import_atlas.ps1 <car>.
--work writes everything to another folder, textures too: python -B Tools/Atelier/CarBody/game_car.py lambo --work output/<car>-light/lambo --same proves that a change to the shared tools left the Lambo as it is.
At most three runs work at once on this machine; the others wait.
cars/<car>/look.py holds what differs in each car. Needs NumPy, SciPy, Pillow, Blender and Node with meshoptimizer.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
import time

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE))
import light as L  # noqa: E402
from fvc import read, write  # noqa: E402

STAGES = ("mesh", "unwrap", "bake", "paint", "files")


def full(car, look, work):
    """Every face of the dressed full car in car space, with its finish, in the parts the game moves."""
    subprocess.run([sys.executable, "-B", str(ROOT / "Assets/Vehicles/Surface/dress.py"), car, "--out", str(work / "dressed")], check=True, capture_output=True)
    slots, parts, pivots, out = [], [], {}, []
    for file, mark in ((car, ""), (car + "Bay", "Bay.")):
        for n, (pivot, sections) in read(work / f"dressed/{file}.fvc").items():
            pivots[mark + n] = pivot
            parts.append(mark + n)
            for slot, v in sections:
                v = v.reshape(-1, 3, 8).astype(float)
                finish = np.where(v[:, 0, 6] >= 100, v[:, 0, 6] // 100 - 1, -1)
                p, turns = look.fit(mark + n, slot, v[..., :3], pivot)
                for mask, name in ((~turns, slot), (turns, look.STEERING)):
                    if mask.any():
                        if name not in slots:
                            slots.append(name)
                        k = int(mask.sum())
                        # the finish travels in uv until the car is unwrapped, with the colour of the wheel parts
                        uv = np.repeat(np.c_[finish[mask], np.full(k, slots.index(slot) if slot in slots else 0)][:, None], 3, 1)
                        out.append(dict(p=p[mask] + pivot, n=v[mask][..., 3:6], uv=uv, slot=np.full(k, slots.index(name)), part=np.full(k, len(parts) - 1)))
    return L.outward(L.join(out)), slots, parts, pivots


def make_mesh(car, look, work):
    m, slots, parts, pivots = full(car, look, work)
    before = len(m["p"])
    at = lambda *names: np.isin(m["part"], [parts.index(n) for n in names])
    named = lambda *names: np.isin(m["slot"], [slots.index(n) for n in names if n in slots])
    y = m["p"][..., 1].mean(1)
    # the mirrors open with the doors
    for door in look.DOORS:
        m["part"][named("Bay192138") & (np.sign(y) == np.sign(pivots[door][1]))] = parts.index(door)
    # lamps. LAMP_PARTS in look.py lets a lid carry some: build then gets the part of each face, and a piece ends with the name of its part
    carriers = getattr(look, "LAMP_PARTS", ("Body",))
    whose = lambda t: (np.array(parts)[t["part"]],) if hasattr(look, "LAMP_PARTS") else ()
    body = at(*carriers) & (y < 0)
    ids = np.flatnonzero(body)
    gone, pieces = look.lamps.build(m["p"][ids], m["n"][ids], np.array(slots)[m["slot"][ids]], *whose(L.take(m, ids)))
    away = np.zeros(before, bool)
    away[ids[gone]] = True
    other = at(*carriers) & (y >= 0)
    ids = np.flatnonzero(other)
    flip = L.mirrored(L.take(m, ids))
    away[ids[look.lamps.build(flip["p"], flip["n"], np.array(slots)[flip["slot"]], *whose(flip))[0]]] = True
    if hasattr(look, "steady"):
        print("normals made steady", look.steady(m, slots, parts))
    np.savez(work / "full.npz", **m, slots=slots, parts=parts, pivots=[pivots[p] for p in parts])
    m = L.take(m, ~away)
    fresh = []
    for slot, p, n, *home in pieces:
        if slot not in slots:
            slots.append(slot)
        k = len(p)
        fresh.append(dict(p=p, n=n, uv=np.full((k, 3, 2), float(slots.index(slot))), slot=np.full(k, slots.index(slot)), part=np.full(k, parts.index(home[0] if home else "Body"))))
    fresh = L.outward(L.join(fresh))
    m = L.join([m, fresh, L.mirrored(fresh)])
    # wheels drawn again
    m = L.take(m, ~np.isin(m["part"], [parts.index(n) for n in parts if n.startswith("Roda_")]))
    for name, pieces in look.wheels.WHEELS.items():
        for slot, p, n in pieces:
            if slot not in slots:
                slots.append(slot)
            k = len(p)
            left = dict(p=p + pivots[name], n=n, uv=np.zeros((k, 3, 2)), slot=np.full(k, slots.index(slot)), part=np.full(k, parts.index(name)))
            right = L.mirrored(left)
            right["part"][:] = parts.index(next(a for a, b in look.COPIES.items() if b == name))
            m = L.join([m, left, right])
    seen = work / "seen.npz"
    inside = np.isin(m["slot"], [slots.index(k) for k in (*look.LINING, *look.CABIN) if k in slots])
    stamp = float(m["p"].sum() + len(m["p"]) + look.BELT + 4)
    if seen.exists() and np.load(seen)["stamp"] == stamp:
        keep, plain = (np.load(seen)[k] for k in ("keep", "plain"))
    else:
        wins = L.seen(m, slots, parts, 1., look.HINGED, 128)
        plain = wins >= 12  # in full view, so never taken for something shut away
        keep = L.beside(m, wins > 0)  # a face seen by a hair falls between two directions
        keep |= np.isin(m["part"], [k for k, p in enumerate(parts) if p.startswith("Roda_")])  # drawn light already
        keep |= inside & (m["p"][..., 2].min(1) > look.BELT)
        np.savez(seen, keep=keep, plain=plain, stamp=stamp)
    if getattr(look, "KEEP_LAMPS", False):  # a groove narrower than the 1 cm grid of seen() loses its floor
        keep |= np.char.startswith(np.array(slots), "Lamp")[m["slot"]]
    for part, slot in getattr(look, "STAYS", ()):  # the same for the back of a grille seen through a narrow slit
        keep |= (m["part"] == parts.index(part)) & (m["slot"] == slots.index(slot))
    print("faces", before, "seen", int(keep.sum()), flush=True)
    m = L.take(m, keep)
    np.savez(work / "kept.npz", **m, slots=slots, parts=parts)
    of = lambda names: np.isin(m["slot"], [slots.index(k) for k in names if k in slots])
    shut = of(look.LINING) & ~plain[keep]
    open_ = L.take(m, of(look.LINING) & plain[keep])
    shut[shut] = L.boxed_in(m["p"][shut], m["p"][of(look.OUTSIDE)])
    print("shut inside a sheet", int(shut.sum()))
    m = L.take(m, ~shut)
    L.sink(m, of(look.BEHIND), of(look.OUTSIDE), look.SINK)
    # one side of whatever is the same on both
    copies = np.isin(m["part"], [parts.index(c) for c in look.COPIES])
    m = L.take(m, ~copies)
    whole = np.isin(m["part"], [parts.index(p) for p in look.COPIES.values()])
    half, alone = L.twins(m, slots, parts)
    if hasattr(look, "alone"):  # skin beside a plate or flap that only one side has: a shared texture would show its shade on the other side
        single = look.alone(m, slots, parts)
        half, alone = half & ~single, alone | single
    twin = whole | half
    m = L.take(m, twin | alone)
    twin = twin[twin | alone]
    keys = [look.budget(parts[p], slots[s]) for p, s in zip(m["part"], m["slot"])]
    kind = np.array([k[0] for k in keys])
    jobs = []
    for t in (True, False):
        for p in range(len(parts)):
            for key in sorted(set(keys), key=str):
                mask = (twin == t) & (m["part"] == p) & np.array([k == key for k in keys])
                if mask.any():
                    jobs.append((t, mask, *key[1:]))
    done = []
    for t in (True, False):
        mine = [(mask[twin == t], *rest) for side, mask, *rest in jobs if side == t]
        r = L.simplify(L.take(m, twin == t), mine, (1., 1., 1., 0., 0.))
        r["twin"] = np.full(len(r["p"]), t)
        done.append(r)
    m = L.join(done)
    of = lambda names: np.isin(m["slot"], [slots.index(k) for k in names if k in slots])
    L.sink(m, of(look.BEHIND), of(look.OUTSIDE), look.SINK)  # whatever the simplifier brought back to the front
    shut = of(look.LINING)
    shut[shut] = L.boxed_in(m["p"][shut], m["p"][of(look.OUTSIDE)]) & ~L.lies_on(m["p"][shut], open_["p"])
    print("shut inside after", int(shut.sum()))
    m = L.take(m, ~shut)
    np.savez(work / "low.npz", **m, slots=slots, parts=parts, pivots=[pivots[p] for p in parts])
    kind = np.array([look.budget(parts[p], slots[s])[0] for p, s in zip(m["part"], m["slot"])])
    count = {str(k): int((kind == k).sum() + ((kind == k) & m["twin"]).sum()) for k in np.unique(kind)}
    print("LOD0", len(m["p"]) + int(m["twin"].sum()), count)
    make_named(car, look, work)


def blender(mode, work, size):
    r = subprocess.run([shutil.which("blender"), "-b", "--factory-startup", "-P", str(HERE / "atlas_blender.py"), "--", mode, str(work), str(size)], capture_output=True, text=True, errors="replace")
    if "ATLAS PASS" not in r.stdout:
        raise SystemExit(r.stdout[-2500:] + r.stderr[-2500:])


def welded(m):
    """Corners joined inside each sheet and finish. The two sides of a plate stay apart, and so do two colours: their border is then
    the edge of the faces, always sharp, and not a staircase of texels."""
    ids = np.unique(m["p"].reshape(-1, 3).round(2), axis=0, return_inverse=True)[1].reshape(-1, 3)
    rows = np.c_[m["p"].reshape(-1, 3).round(2), np.repeat(L.sheets(ids, L.normals(m["p"])), 3), np.repeat(m["slot"], 3)]
    v, f = np.unique(rows, axis=0, return_inverse=True)
    return v[:, :3], f.reshape(-1, 3)


def low(work, name="low"):
    d = np.load(work / f"{name}.npz")
    lists = [d[k].tolist() if k != "pivots" else d[k] for k in ("slots", "parts", "pivots")]
    return {k: d[k] for k in d.files if k not in ("slots", "parts", "pivots")}, *lists


def drawn(m, slots):
    return ~np.isin(m["slot"], [slots.index(s) for s in L.GLASS])


def own_texels(uv, t, size):
    """A face thinner than a texel reads whatever lies beside it. It takes a point of the nearest face of its own finish instead."""
    from scipy.spatial import cKDTree
    from raster import Sheet
    owner = Sheet(uv * [1, -1] + [0, 1], t["p"], t["n"], size).face
    x, y = ((uv.mean(1) * [1, -1] + [0, 1]) * size).astype(int).clip(0, size - 1).T
    who = owner[y, x]
    kind = np.c_[t["slot"], t["part"]]
    good = (who >= 0) & (kind[np.maximum(who, 0)] == kind).all(1)
    middle, small = t["p"].mean(1), np.array([[0, 0], [.3, 0], [0, .3]]) / size
    lost = 0
    for k in np.unique(kind[~good], axis=0):
        same = (kind == k).all(1)
        a, b = np.flatnonzero(same & ~good), np.flatnonzero(same & good)
        if not len(b):
            lost += len(a)
            continue
        uv[a] = uv[b[cKDTree(middle[b]).query(middle[a])[1]]].mean(1, keepdims=True) + small
    print("faces without a texel", int((~good).sum()), "left", lost)
    return uv


def make_unwrap(car, look, work):
    m, slots, parts, _ = low(work)
    t = L.take(m, drawn(m, slots))
    v, f = welded(t)
    kinds = [look.budget(parts[p], slots[s])[0] for p, s in zip(t["part"], t["slot"])]
    np.savez(work / "chart.npz", v=v, f=f, weight=np.array([look.DENSITY[k] for k in kinds]))
    blender("unwrap", work, look.SIZE)
    uv = own_texels(np.load(work / "uv.npy"), t, look.SIZE)
    np.save(work / "uv.npy", uv)
    e, g = uv[:, 1] - uv[:, 0], uv[:, 2] - uv[:, 0]
    flat = np.abs(e[:, 0] * g[:, 1] - e[:, 1] * g[:, 0]) / 2
    real = np.linalg.norm(np.cross(t["p"][:, 1] - t["p"][:, 0], t["p"][:, 2] - t["p"][:, 0]), axis=1) / 2
    kinds = np.array(kinds)
    print("filled", round(float(flat.sum()), 3), "cm per texel", {str(k): round(float(np.sqrt(real[kinds == k].sum() / max(flat[kinds == k].sum(), 1e-12)) / look.SIZE), 2) for k in np.unique(kinds)})


def make_bake(car, look, work):
    m, slots, parts, _ = low(work)
    t = L.take(m, drawn(m, slots))
    inner = np.isin(t["slot"], [slots.index(s) for s in look.LINING if s in slots])
    v, f = welded(L.mirrored(L.take(t, t["twin"] & ~inner)))
    np.savez(work / "block.npz", v=v, f=f, bare=inner)
    blender("bake", work, look.SIZE)


def make_paint(car, look, work):
    from PIL import Image
    from scipy.ndimage import gaussian_filter
    from raster import Sheet, srgb
    m, slots, parts, pivots = low(work)
    t = L.take(m, drawn(m, slots))
    s = Sheet(np.load(work / "uv.npy") * [1, -1] + [0, 1], t["p"], t["n"], look.SIZE)
    of = lambda values: np.asarray(values)[np.maximum(s.face, 0)]
    slot = np.array(slots)[t["slot"]]
    d = look.drawing.draw(s, of(slot), of(np.array(slots)[t["uv"][:, 0, 1].round().astype(int).clip(0, len(slots) - 1)]), of(t["uv"][:, 0, 0].round().astype(int)),
                          of(np.array(parts)[t["part"]]), dict(zip(parts, pivots)))
    shade = np.load(work / "shade.npy").clip(0, 1)
    weight = gaussian_filter(s.own.astype(float), 1)
    shade = np.where(s.own, gaussian_filter(shade * s.own, 1) / np.maximum(weight, 1e-3), 1)
    inner = np.isin(of(t["slot"]), [slots.index(x) for x in look.LINING if x in slots])
    shade = np.where(inner, .45, .12 + .88 * shade)
    shade = np.where(d["lamp"], .5 + .5 * shade, shade)
    colour = d["colour"] * (.45 + .55 * shade)[..., None]
    colour = np.where(d["paint"][..., None] > .5, d["colour"] * (.7 + .3 * shade)[..., None], colour)
    normal = s.relief(d["height"]) * .5 + .5
    out = ROOT / f"Assets/Vehicles/{car.capitalize()}/Atlas" if work == ROOT / f"output/{car}-light" else work / "Atlas"
    out.mkdir(exist_ok=True)
    save = lambda name, a: Image.fromarray((s.spread(np.clip(a, 0, 1)) * 255 + .5).astype("u1")).save(out / f"T_{car.capitalize()}_{name}.png")
    save("Base", np.dstack([srgb(colour), d["paint"]]))
    save("Normal", normal)
    save("Mask", np.dstack([shade, d["rough"], d["metal"], d["lacquer"]]))


KEPT = ("window", "glass", "rubber", "LampRun", "LampHead", "LampTail", "LampBrake", "LampReverse")  # slots the game tells apart


def whole(m, slots, parts, look):
    """Both sides of the car. The mirrored half wears the same piece of the atlas."""
    # a left part gives its image to the right one: struts are not in COPIES and still come in pairs
    other = {p: p[:-2] + "1" for p in parts if p.endswith("-1") and p[:-2] + "1" in parts} | {b: a for a, b in look.COPIES.items()}
    r = L.mirrored(L.take(m, m["twin"]))
    r["part"] = np.array([parts.index(other.get(p, p)) for p in parts])[r["part"]]
    m = L.join([m, r])
    del m["twin"]
    return m


def make_files(car, look, work):
    m, slots, parts, pivots = low(work)
    glass = ~drawn(m, slots)
    m["uv"] = np.zeros((len(m["p"]), 3, 2))
    m["uv"][~glass] = np.load(work / "uv.npy") * [1, -1] + [0, 1]
    m["uv"][glass] = -1
    m = whole(m, slots, parts, look)
    names = ["paint", *KEPT, look.STEERING]
    lamp = np.char.startswith(np.array(slots), "Lamp")[m["slot"]]
    m["lamp"] = lamp
    turning = np.char.startswith(np.array(parts), "Roda_")
    m["inner"] = np.isin(m["slot"], [slots.index(s) for s in (*look.LINING, *look.CABIN) if s in slots]) & ~turning[m["part"]]
    m["back"] = np.zeros(len(m["p"]), bool)  # FAR_STAYS, as STAYS: what closes a grille or an arch from behind in the two far levels
    for part, slot in getattr(look, "FAR_STAYS", ()):
        m["back"] |= (m["part"] == parts.index(part)) & (m["slot"] == slots.index(slot))
    m["slot"] = np.array([names.index(s) if s in names else 0 for s in slots])[m["slot"]]
    levels = {"": m}
    for name, share, error, normal, cell, least in look.LEVELS:
        t = m
        if cell:  # far enough for the doors to be closed: only what shows from outside, through the glass
            # OPEN_FAR: moving parts of a load space that is also seen open from far away
            t = L.take(m, L.cull(m, names, parts, cell, least, getattr(look, "OPEN_FAR", []), 48) | m["lamp"] | m["back"] | turning[m["part"]])
            if getattr(look, "FAR_SINK", 0):  # a pale lining behind large flat sides comes through once both are coarse
                L.sink(t, t["inner"], ~(t["inner"] | t["lamp"] | turning[t["part"]]), look.FAR_SINK)
        # lamps and wheels show what a car is from far away
        jobs = [(t["lamp"] & (t["slot"] > 0), min(1, share * 4), error * .2, False, None), (t["lamp"], min(1, share * 3), error * .25, False, None)]
        if not cell:  # still near enough to look in: a sheet of the inside that loses its border opens a hole to the other side
            jobs += [(t["inner"] & (t["part"] == p), share, error * .6, True, None) for p in range(len(parts))]
        # PANES_APART, near only: glass that shares its edge with a flat frame let the frame slide over it, since neither had a border of its own
        if not cell and getattr(look, "PANES_APART", False):
            jobs += [((t["slot"] == names.index("window")) & (t["part"] == p), share, error * .4, False, None) for p in range(len(parts))]
        jobs += [(t["part"] == p, share * (1.4 if turning[p] else 1), error * (.5 if turning[p] else 1), False, None) for p in range(len(parts))]
        levels[name] = L.simplify(t, jobs, (normal, normal, normal, look.STRETCH * error ** .5, look.STRETCH * error ** .5), loose=True)
    out = work / "fleet"
    out.mkdir(exist_ok=True)
    np.savez(work / "levels.npz", **{f"{k or 'LOD0'}_{f}": v[f] for k, v in levels.items() for f in ("p", "n", "uv", "slot", "part")}, names=names, parts=parts, pivots=pivots)
    for name, t in levels.items():
        for mark, file in (("", car), ("Bay.", car + "Bay")):
            wanted = [i for i, p in enumerate(parts) if p.startswith("Bay.") == bool(mark)]
            result = {}
            for i in wanted:
                sections = []
                for k, slot in enumerate(names):
                    f = (t["part"] == i) & (t["slot"] == k)
                    if f.any():
                        sections.append((slot, np.concatenate([t["p"][f] - pivots[i], t["n"][f], t["uv"][f]], 2).reshape(-1, 8)))
                if not sections:  # a hidden part still needs a face for the loader
                    f = np.flatnonzero(m["part"] == i)[:1]
                    sections = [(names[m["slot"][f[0]]], np.concatenate([m["p"][f] - pivots[i], m["n"][f], m["uv"][f]], 2).reshape(-1, 8))]
                result[parts[i][len(mark):]] = (pivots[i], sections)
            write(out / f"{file}{name}.fvc", result)
        print(name or "LOD0", len(t["p"]), {parts[i]: int((t["part"] == i).sum()) for i in range(len(parts)) if (t["part"] == i).sum() > 30})


def make_named(car, look, work):
    """LOD0 with the finishes of the full car as slots, for look_for_holes.py: the game files keep them only in the texture."""
    m, slots, parts, pivots = low(work)
    m["uv"] = np.zeros((len(m["p"]), 3, 2))
    m = whole(m, slots, parts, look)
    out = work / "named"
    out.mkdir(exist_ok=True)
    for mark, file in (("", car), ("Bay.", car + "Bay")):
        result = {}
        for i, p in enumerate(parts):
            if p.startswith("Bay.") != bool(mark):
                continue
            of = ((s, (m["part"] == i) & (m["slot"] == k)) for k, s in enumerate(slots))
            result[p[len(mark):]] = (pivots[i], [(s, np.concatenate([m["p"][f] - pivots[i], m["n"][f], m["uv"][f]], 2).reshape(-1, 8)) for s, f in of if f.any()])
        write(out / f"{file}.fvc", result)
    return out


def install(car, look, work):
    skill = ROOT / ".agents/skills/shadyport-vehicles/scripts/look_for_holes.py"
    checks = [[str(skill), car, "--fleet", str(make_named(car, look, work)), "--out", str(work / "holes"), "--known", str(HERE / f"cars/{car}/known_light.txt")],
              [str(ROOT / "Tests/car_light.py"), car, "--fleet", str(work / "fleet")],
              [str(HERE / "see_through.py"), car]]
    runs = [subprocess.Popen([sys.executable, "-B", *c], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True) for c in checks]
    said = [r.communicate()[0] for r in runs]
    print("\n".join(said))
    if any(r.returncode for r in runs):
        raise SystemExit(f"not installed: fix the findings, or accept a place with its reason in cars/{car}/known_light.txt")
    for file in sorted((work / "fleet").glob("*.fvc")):
        shutil.copy2(file, ROOT / "Content/Shadyport/Fleet")
    print("installed", car)


def same(car, work):
    """Whether the files made in another folder are the installed ones."""
    name = car.capitalize()
    pairs = [(f, ROOT / "Content/Shadyport/Fleet" / f.name) for f in sorted((work / "fleet").glob("*.fvc"))]
    pairs += [(f, ROOT / f"Assets/Vehicles/{name}/Atlas" / f.name) for f in sorted((work / "Atlas").glob("*.png"))]
    other = [f.name for f, now in pairs if f.read_bytes() != now.read_bytes()]
    print("SAME" if not other else "NOT SAME", len(pairs), "files", *other)
    raise SystemExit(bool(other))


def turn():
    """One of three places on this machine, given back when the program ends."""
    import msvcrt
    import tempfile
    said = False
    while True:
        for k in range(3):
            f = open(Path(tempfile.gettempdir()) / f"Shadyport-game-car-{k}.lock", "w")
            try:
                msvcrt.locking(f.fileno(), msvcrt.LK_NBLCK, 1)
                return f
            except OSError:
                f.close()
        if not said:
            print("waiting for a place", flush=True)
        said = True
        time.sleep(2)


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("car")
    a.add_argument("--from", dest="first", choices=(*STAGES, "install"), default="mesh")
    a.add_argument("--to", dest="last", choices=STAGES, default="files")
    a.add_argument("--install", action="store_true")
    a.add_argument("--work", type=Path)
    a.add_argument("--same", action="store_true")
    a = a.parse_args()
    assert not a.work or not (a.install or a.first == "install"), "--work never installs"
    place = turn()  # noqa: F841, held until the end
    sys.path.insert(0, str(HERE / "cars" / a.car))
    import look
    work = a.work.resolve() if a.work else ROOT / f"output/{a.car}-light"
    work.mkdir(parents=True, exist_ok=True)
    for stage in () if a.first == "install" else STAGES[STAGES.index(a.first):STAGES.index(a.last) + 1]:
        t = time.time()
        globals()["make_" + stage](a.car, look, work)
        print(stage, round(time.time() - t, 1), "s", flush=True)
    if a.install or a.first == "install":
        install(a.car, look, work)
    if a.same:
        same(a.car, work)


if __name__ == "__main__":
    main()
