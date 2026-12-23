"""Dress a car with the shared surfaces: same corners, same order, same slots. Only the UVs change, and the rim slot becomes plain colours.

python -B Assets/Vehicles/Surface/dress.py lambo
python -B Assets/Vehicles/Surface/dress.py lambo --check
python -B Assets/Vehicles/Surface/dress.py lambo --out output/lambo-dressed
The finish of each slot is in cars/<car>.json, and "places" changes it for the engine and luggage file (bay), its struts (strut) or the wheels (wheel). Reads every level in Assets/Vehicles/<Car>/Plain, writes Content/Shadyport/Fleet. Never dress a dressed file: the rim colours come from its first UVs.
U holds the finish: U = 100 * (finish + 1) + 50 + u.
"""
import json
import re
import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "Tools/Atelier/CarBody"))
from fvc import plain, read, write

NAMES = ["plastic", "carbon", "suede", "leather", "rubber", "metal", "gloss", "carpet", "tread", "paint"]
PLASTIC, CARBON, SUEDE, LEATHER, RUBBER, METAL, GLOSS, CARPET, TREAD, PAINT = range(10)
TILE = {PLASTIC: 12, CARBON: 18, SUEDE: 16, LEATHER: 8, RUBBER: 12, METAL: 16, GLOSS: 60, PAINT: 60, CARPET: 16}  # centimetres per repeat


def boxed(p, n, tile):
    """Flat projection along the main axis of each face, at real scale."""
    axis = np.abs(n.sum(1)).argmax(1)
    pick = np.array([[1, 2], [0, 2], [0, 1]])[axis]
    uv = np.take_along_axis(p, pick[:, None, :].repeat(3, 1), 2) / tile
    uv[..., 1] *= -1
    return uv


def rolled(p, reach):
    """Round the tyre: a whole number of repeats, so the ring closes."""
    a = np.arctan2(p[..., 2], p[..., 0]) / (2 * np.pi)
    a = a[:, :1] + (a - a[:, :1] + .5) % 1 - .5
    y = p[..., 1]
    return np.stack([a * 36, (y - WIDTH[0]) / (WIDTH[1] - WIDTH[0])], 2)


def whole(p, red):
    """One colour per solid patch: neighbours vote, then small islands take the colour around them. No loose triangles."""
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    n = len(p)
    ids = np.unique(np.round(p.reshape(-1, 3), 2), axis=0, return_inverse=True)[1].ravel().reshape(-1, 3)
    m = coo_matrix((np.ones(n * 3), (np.repeat(np.arange(n), 3), ids.ravel()))).tocsr()
    near = ((m @ m.T) >= 2).astype(float).tocsr()  # shares an edge
    size = np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1) / 2
    for _ in range(12):
        red = near @ (red * size) > .5 * (near @ size)
    for _ in range(4):
        k = near.tocoo()
        keep = red[k.row] == red[k.col]
        _, part = connected_components(coo_matrix((np.ones(keep.sum()), (k.row[keep], k.col[keep])), shape=(n, n)))
        area = np.bincount(part, size)
        # islands that touch the other colour; parts that stand alone keep theirs
        edge = np.bincount(part[k.row[~keep]], minlength=len(area)) > 0
        red = np.where((area[part] < 12) & edge[part], ~red, red)
    return red


def finish_of(name, part, slot):
    """The same colour can be a seat in the cabin and a cover in the engine bay, so a place may have its own finish."""
    place = "wheel" if part.startswith("Roda_") else "strut" if part.startswith(("base", "rod")) else "bay" if "Bay" in name else ""
    return PLACES.get(place, {}).get(slot) or FINISH.get(slot, "metal")


def dress(car, name, part, sections):
    global WIDTH
    out = []
    wheel = part.startswith("Roda_")
    for slot, v in sections:
        t = v.reshape(-1, 3, 8).copy()
        if slot == "window":
            out.append((slot, v))
            continue
        groups = [(slot, np.arange(len(t)), NAMES.index(finish_of(name, part, slot)))]
        if slot == "rim" and PIXELS is not None:
            uv = t[:, :, 6:].mean(1) % 1
            c = PIXELS[(uv[:, 1] * (len(PIXELS) - 1)).astype(int), (uv[:, 0] * (len(PIXELS) - 1)).astype(int)].astype(float)
            red = (c[:, 0] > 1.6 * c[:, 1]) & (c[:, 0] > 60)
            red = whole(t[:, :, :3], red)
            groups = [("Bay8E1418", np.flatnonzero(red), GLOSS), ("Bay26292C", np.flatnonzero(~red), METAL)]
        for key, faces, finish in groups:
            if not len(faces):
                continue
            q = t[faces]
            p = q[:, :, :3].astype(float)
            uv = boxed(p, q[:, :, 3:6], TILE[finish])
            kind = np.full(len(q), finish)
            if wheel and slot == "rubber":
                r = np.hypot(p[..., 0], p[..., 2])
                WIDTH = (p[..., 1].min(), p[..., 1].max())
                road = r.min(1) > .965 * r.max()
                uv[road] = rolled(p[road], r.max())
                kind[road] = TREAD
            assert np.abs(uv).max() < 49
            q[:, :, 6] = 100. * (kind[:, None] + 1) + 50 + uv[..., 0]
            q[:, :, 7] = uv[..., 1]
            out.append((key, q.reshape(-1, 8)))
    return out


def solid(sections):
    return np.sort(np.vstack([v[:, :6] for _, v in sections]).reshape(-1, 18).copy().view("V72").ravel())


def check(car, parts, new):
    """The game files are the undressed ones with a finish in every face but glass."""
    faces = 0
    assert list(parts) == list(new)
    for n, (pivot, sections) in new.items():
        assert np.array_equal(pivot, parts[n][0]) and np.array_equal(solid(parts[n][1]), solid(sections)), f"{n} is not the same solid, dress the car again"
        for slot, v in sections:
            if slot == "window":
                assert np.all(v[:, 6:] == -1), n
                continue
            finish = np.floor(v[:, 6] / 100).reshape(-1, 3).astype(int) - 1
            assert (finish == finish[:, :1]).all() and finish.min() >= 0 and finish.max() <= 9, (n, slot)
            assert slot != "paint" or (finish == PAINT).all(), n
            faces += len(finish)
    return faces


if __name__ == "__main__":
    car = sys.argv[1]
    source, folder = plain(car), ROOT / "Content/Shadyport/Fleet"
    assert source != folder, f"keep the undressed files in Assets/Vehicles/{car.capitalize()}/Plain first"
    files = sorted(p.name for p in source.glob("*.fvc"))
    assert "--out" in sys.argv or not (source.parent / "Atlas").exists(), f"{car} has its own texture: use Tools/Atelier/CarBody/game_car.py"
    missing = {p.name for p in folder.glob("*.fvc") if re.fullmatch(rf"{car}(Bay)?(LOD\d)?\.fvc", p.name)} - set(files)
    assert "--out" in sys.argv or not missing, f"every level must be dressed together, missing in Plain: {missing}"
    if "--check" in sys.argv:
        print("DRESS CHECK PASS", car, sum(check(car, read(source / f), read(folder / f)) for f in files), "dressed triangles in", len(files), "files")
        raise SystemExit
    setup = json.loads((Path(__file__).resolve().parent / f"cars/{car}.json").read_text(encoding="utf-8"))
    FINISH, PLACES = setup["finish"], setup.get("places", {})
    unknown = set(PLACES) - {"wheel", "strut", "bay"} | {v for m in (FINISH, *PLACES.values()) for v in m.values()} - set(NAMES)
    assert not unknown, f"unknown place or finish {sorted(unknown)} in cars/{car}.json"
    PIXELS = np.asarray(Image.open(ROOT / setup["atlas"]).convert("RGB").resize((2048, 2048), Image.LANCZOS)) if "atlas" in setup else None
    dressed = {}
    for name in files:
        parts = read(source / name)
        assert all(v[:, 6].max() < 100 for _, s in parts.values() for _, v in s), "the source is already dressed"
        absent = {k for _, s in parts.values() for k, _ in s} - set(FINISH) - {"window"} - ({"rim"} if "atlas" in setup else set())
        assert not absent, f"no finish for {sorted(absent)} in cars/{car}.json"
        new = dressed[name] = {n: (pv, dress(car, name, n, s)) for n, (pv, s) in parts.items()}
        check(car, parts, new)
        for n in parts:
            if not n.startswith("Roda_"):  # the game finds the steering wheel and the seats by face number
                assert np.array_equal(*(np.vstack([v for _, v in x[n][1]])[:, :6] for x in (parts, new))), n
        after = sum(len({k if k in ("window", "paint") else "skin" for k, _ in s}) for _, s in new.values())
        print(name, "sections", sum(len(s) for _, s in parts.values()), "->", after, "surfaces, panes apart")
    if "--out" in sys.argv:  # look before installing
        folder = Path(sys.argv[sys.argv.index("--out") + 1])
        folder.mkdir(parents=True, exist_ok=True)
    for name, new in dressed.items():
        write(folder / name, new)
    print("DRESS PASS", car)
