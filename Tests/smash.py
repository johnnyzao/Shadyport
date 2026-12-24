"""Breaking display glass: the clip, the panes against the furniture, the times and the wiring.

python Tests/smash.py
Reads Content/Shadyport/Motion/Smash.bin the way ShadyportSmash.cpp does and compares ShadyportGlass.cpp with the final
furniture. It does not open the game.
"""
import json
import math
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Source/Shadyport"
INTERIORS = ROOT / "Assets/Environments/Interiors"
NAMES = {11: "GlassCase", 12: "JewelryCounter", 17: "PharmacyCabinet"}


def read(path):
    return (SOURCE / path).read_text(encoding="utf-8")


def constants(text):
    return {k: float(v) for k, v in re.findall(r"\b(\w+)=(\d*\.\d*)(?=[,;])", text)}


def glass_box(name, part):
    """Bounds of an intact pane in piece space: X front, Y left, Z up, in cm. The GLB has its front on -X and up on Y."""
    raw = (INTERIORS / f"{name}/final/SM_{name}_LOD0.glb").read_bytes()
    size = struct.unpack_from("<I", raw, 12)[0]
    scene = json.loads(raw[20:20 + size])
    node = next(n for n in scene["nodes"] if n.get("name") == f"SM_{name}{part}_LOD0")
    move = node.get("translation", [0, 0, 0])
    spans = [scene["accessors"][p["attributes"]["POSITION"]] for p in scene["meshes"][node["mesh"]]["primitives"]]
    low = [min(s["min"][i] for s in spans) + move[i] for i in range(3)]
    high = [max(s["max"][i] for s in spans) + move[i] for i in range(3)]
    return (-high[0] * 100, -low[0] * 100), (-high[2] * 100, -low[2] * 100), (low[1] * 100, high[1] * 100)


def takes():
    data = (ROOT / "Content/Shadyport/Motion/Smash.bin").read_bytes()
    assert data == (ROOT / "Assets/Characters/Motion/Smash.bin").read_bytes(), "Bake again"
    magic, version, bones, total, hz = struct.unpack_from("<4sIIIf", data)
    assert (magic, version, hz) == (b"SMSH", 1, 60.0)
    at, names = 20, []
    for _ in range(bones):
        size = struct.unpack_from("<H", data, at)[0]
        names.append(data[at + 2:at + 2 + size].decode("ascii"))
        at += 2 + size
    out = []
    for _ in range(total):
        body, model, low, frames, hold, *blow = struct.unpack_from("<4I4f", data, at)
        at += 32
        width = (bones + 1) * 7
        out.append((body, model, low, hold, blow, frames, struct.unpack_from(f"<{frames * width}h", data, at), width))
        at += frames * width * 2
    assert at == len(data)
    return names, out


def main():
    glass, header, smash = read("Gameplay/ShadyportGlass.cpp"), read("Gameplay/ShadyportGlass.h"), read("Visuals/Characters/ShadyportSmash.cpp")
    time = constants(header) | constants(read("Visuals/Characters/ShadyportSmash.h"))
    assert (time["Last"], time["Again"], time["Aside"]) == (.42, .5, 17.0), time

    # Panes against the meshes they replace.
    number = r"(-?[\d.]+)"
    rows = re.findall(rf"\{{(\d+),{number},FVector\({number},{number},{number}\),\{{{number},{number}\}},\{{{number},{number}\}},{number},{number},(true|false)", glass)
    assert [int(r[0]) for r in rows] == sorted(NAMES), rows
    meshes = read("Gameplay/ShadyportFurnitureMeshes.h")
    for model, *numbers, twin in rows:
        name, values = NAMES[int(model)], list(map(float, numbers))
        x, pivot, left, height = values[0], values[1:4], values[4:6], values[6:8]
        part = "_GlassLeft" if twin == "true" else "_Glass"
        box = glass_box(name, part)
        assert abs(box[0][1] - x) < .5, (name, "plane", x, box)
        for have, real in ((left, box[1]), (height, box[2])):
            assert real[0] - .6 < have[0] < real[0] + 1.3 and real[1] - 1.3 < have[1] < real[1] + .6, (name, have, real)
        block = meshes[meshes.index(f'TEXT("{name}")'):]
        found = re.search(rf'TEXT\("{part}"\),FVector\({number},{number},{number}\)', block)
        assert list(map(float, found.groups())) == pivot, (name, "pivot", pivot, found.groups())

    # The clip: both bodies and postures for every wait, back at rest before the piece opens, and no jump between frames.
    names, clips = takes()
    assert not [n for n in names if n.endswith("_r") or n.startswith(("thigh", "calf", "foot"))], "weapon arm or legs recorded"
    waits = {11: {1.0}, 12: {1.0}, 17: {1.0, 1.5}}
    for body in (0, 1):
        for low in (0, 1):
            for model, wanted in waits.items():
                assert {c[3] for c in clips if c[:3] == (body, model, low)} == wanted, (body, low, model)
    elbow = names.index("lowerarm_l") + 1
    for body, model, low, hold, blow, frames, keys, width in clips:
        where = [[keys[f * width + elbow * 7 + i] / 100 for i in range(3)] for f in range(frames)]
        hit = round((hold - time["Last"]) * 60)
        # The joint stays behind the glass by the skin of the elbow.
        miss = math.dist(where[hit], blow)
        assert frames == round(hold * 60) + 1 and 2 < miss < 6.5, (body, model, low, hold, "elbow", miss)
        assert max(p[1] for p in where) == max(p[1] for p in where[hit - 2:hit + 6]), (model, low, "furthest away from the blow")
        # A blow is fast (about 10 m/s crouched), but its speed builds up over several frames.
        speed = [math.dist(a, b) for a, b in zip(where, where[1:])]
        assert max(speed) < 18 and max(abs(a - b) for a, b in zip(speed, speed[1:])) < 7, (body, model, low, "jump")
        assert math.hypot(*(keys[(frames - 4) * width + i] / 100 for i in range(3))) < .6, (body, model, low, "hips not back")

    # Waits of the furniture: only the pharmacy cabinet is long enough for two blows.
    catalog = read("Gameplay/Heists/HeistCatalog.h")
    assert "case 11: case 12: return 1;" in catalog and "default: return 1.5;" in catalog
    for tier in ("TierTwo.h", "TierThree.h"):
        for model, seconds in re.findall(r"\{(11|12), ?\d+, ?([\d.]+),", read(f"Gameplay/Heists/{tier}")):
            assert time["Shortest"] < float(seconds) < time["Twice"], (tier, model, seconds)

    # The material the panes need, with the parameters and channels the code fills.
    recipe = (INTERIORS / "BrokenGlass/import_glass.py").read_text(encoding="utf-8")
    cache = read("Gameplay/ShadyportFieldCache.cpp")
    for parameter in ("BrokeAt", "Crack"):
        assert f"'{parameter}'" in recipe and f'TEXT("{parameter}")' in cache, parameter
    assert "range(6)" in recipe and "SetNumChannels(6)" in glass
    assert (ROOT / "Content/Shadyport/Environments/Interiors/M_BrokenGlass.uasset").is_file(), "Run BrokenGlass/import.ps1"
    # Both bodies move on the joints of SK_Model_F: every take keeps the length of the same arm.
    pair = [names.index(n) + 1 for n in ("lowerarm_l", "hand_l")]
    arms = {body: math.dist(*([keys[j * 7 + i] / 100 for i in range(3)] for j in pair)) for body, *_, keys, _ in clips}
    assert abs(arms[0] - arms[1]) < .05, ("bodies of the preview instead of the game", arms)
    for cue in ("Crack", "Break"):
        for take in (1, 2, 3):
            assert (ROOT / f"Content/Shadyport/Audio/Glass/Glass_{cue}_{take}.uasset").is_file(), (cue, take)
    assert "ShadyportGlass::Last" in smash and "ShadyportGlass::Last" in cache
    print(f"PASS broken glass: {len(rows)} panes, {len(clips)} takes")


if __name__ == "__main__":
    main()
