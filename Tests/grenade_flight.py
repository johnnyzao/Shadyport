"""Check the grenade flight without opening Unreal. Reads the constants from ShadyportCaldera.cpp and
replays the same steps over a flat floor, with and without a wall. python Tests/grenade_flight.py"""
from math import cos, hypot, isclose, radians, sin
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
CODE = (ROOT / "Source/Shadyport/Gameplay/Equipment/ShadyportCaldera.cpp").read_text(encoding="utf-8-sig")
HEAD = (ROOT / "Source/Shadyport/Core/ShadyportCharacter.h").read_text(encoding="utf-8-sig")


def value(name, text=CODE):
    found = re.search(rf"constexpr (?:double|int32) {name}=([\d./]+);", text)
    assert found, name
    top, _, bottom = found[1].partition("/")
    return float(top) / float(bottom or 1)


FORWARD, LIFT, GRAVITY, DRAG = (value(n) for n in ("LaunchForward", "LaunchLift", "FlightGravity", "FlightDrag"))
NORMAL, SLIDE, BOUNCES, STEP, CAP = (value(n) for n in ("BounceNormal", "BounceSlide", "MaxBounces", "FlightStep", "FlightCap"))
FUSES = [float(v) for v in re.search(r"Fuse\[\]=\{([^}]+)\}", CODE)[1].split(",")]
KINDS = {"Mist": 0, "Tremor": 1, "Glare": 2, "Kelp": 5}
HAND = 160.


def launch(pitch):
    p = radians(pitch)
    return max(0., FORWARD * cos(p) - LIFT * sin(p)), FORWARD * sin(p) + LIFT * cos(p)


def fly(kind, pitch, wall=None):
    """Returns distance, height, age, bounces and whether it was lying on the floor."""
    x, z, age, bounces, resting = 0., HAND, 0., 0, False
    vx, vz = launch(pitch)
    while True:
        age += STEP
        landed = resting
        if not resting:
            slowed = max(0., abs(vx) - DRAG * STEP) * (1 if vx >= 0 else -1)
            fall = vz - GRAVITY * STEP
            nx, nz = x + (vx + slowed) * STEP / 2, z + (vz + fall) * STEP / 2
            vx, vz = slowed, fall
            if nz <= 6.:
                z, landed = 7., True
                if bounces < BOUNCES:
                    bounces, vx, vz = bounces + 1, vx * SLIDE, -vz * NORMAL
                else:
                    resting, vx, vz = True, 0., 0.
            elif wall is not None and nx >= wall:
                x = wall - 1
                if bounces < BOUNCES:
                    bounces, vx, vz = bounces + 1, -vx * NORMAL, vz * SLIDE
                else:
                    vx, vz = 0., min(0., vz)
            else:
                x, z = nx, nz
        if age >= FUSES[KINDS[kind]] and (kind not in ("Mist", "Kelp") or landed or age >= CAP):
            return x, z, age, bounces, resting


def main():
    for pitch in range(-89, 90):
        ahead, up = launch(pitch)
        assert ahead >= 0 and hypot(ahead, up) <= hypot(FORWARD, LIFT) + 1e-6, pitch
    table = {}
    for kind, index in KINDS.items():
        for pitch in range(-60, 86, 5):
            x, z, age, bounces, resting = fly(kind, pitch)
            fuse = FUSES[index]
            assert age >= fuse - 1e-9 and bounces <= BOUNCES and age < CAP + STEP, (kind, pitch, age)
            if kind in ("Tremor", "Glare"):
                assert isclose(age, fuse, abs_tol=STEP * 1.01), (kind, pitch, age)
            else:
                assert z <= 7.01, (kind, pitch, "opened in the air", z)
            table[kind, pitch] = x, age
        x, z, *_ = fly(kind, 0, wall=500.)
        assert x < 500 and z < 20, (kind, "wall", x, z)
    # The longest throw stays inside the reach of the blast sound.
    reach = float(re.search(r'TEXT\("Tremor"\),\d,([\d.]+)f', CODE)[1])
    assert max(x for x, _ in table.values()) < reach / 2
    windup, forward, cooldown = (value(n, HEAD) for n in ("ThrowWindup", "ThrowForward", "ThrowCooldown"))
    assert 0 < forward < windup < cooldown
    for kind in KINDS:
        print(kind, " ".join(f"{p}°:{table[kind, p][0] / 100:.1f}m/{table[kind, p][1]:.2f}s" for p in (-30, 0, 15, 30, 45, 60)))
    print("GRENADE_FLIGHT_OK")


if __name__ == "__main__":
    main()
