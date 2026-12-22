"""Validate the Auroch FVC2 files actually read by the Unreal fleet loader."""
import argparse
from dataclasses import dataclass
from pathlib import Path
import struct
from runpy import run_path

import numpy as np


ROOT = Path(__file__).resolve().parents[1]
FLEET = ROOT / "Content/Shadyport/Fleet"
WHEELS = ("Roda_DE", "Roda_DD", "Roda_TE", "Roda_TD")
DOORS = ("Front-1", "Front1", "Rear-1", "Rear1")
MAIN = ("Body", *WHEELS, "Hood", *DOORS, "Boot")
BAY = ("Body", "base-1", "rod-1", "base1", "rod1")
CONFIG = ROOT / "Tools/Atelier/AurochConfig.py"


@dataclass
class Part:
    pivot: np.ndarray
    sections: dict[str, np.ndarray]

    def count(self):
        return sum(len(rows) // 3 for rows in self.sections.values())


ATLAS = {"LabPaint", "LabTrim", "LabMetal", "LabGrille", "LabRim", "LabMirror", "LabLights"}

def read_fvc(path, lab=False):
    with path.open("rb") as stream:
        def take(size):
            data = stream.read(size)
            if len(data) != size:
                raise ValueError(f"{path.name}: truncated FVC2")
            return data

        def number():
            return struct.unpack("<I", take(4))[0]

        def label():
            size = number()
            assert 0 < size < 128, size
            return take(size).decode("utf-8")

        assert take(4) == b"FVC2", path
        parts = {}
        part_count = number()
        assert 0 < part_count <= 64, part_count
        for _ in range(part_count):
            name = label()
            assert name not in parts, name
            pivot = np.frombuffer(take(12), dtype="<f4")
            assert np.isfinite(pivot).all(), name
            sections = {}
            section_count = number()
            assert 0 < section_count <= 64, (name, section_count)
            for _ in range(section_count):
                material = label()
                count = number()
                assert count % 3 == 0 and 0 < count <= 225_000, (name, material, count)
                assert material not in sections, (name, material)
                rows = np.frombuffer(take(count * 32), dtype="<f4").reshape(-1, 8)
                assert np.isfinite(rows).all(), (name, material)
                vertices = rows[:, :3].reshape(-1, 3, 3).astype(float)
                area = np.linalg.norm(np.cross(vertices[:, 1] - vertices[:, 0],
                                               vertices[:, 2] - vertices[:, 0]), axis=1)
                assert np.all(area > 0), (name, material, "zero-area triangles")
                uv = rows[:, 6:]
                if lab and material in ATLAS:
                    assert ((uv>=0)&(uv<=1)).all(), (name, material, "atlas out of bounds")
                    assert np.ptp(uv,axis=0).max()>0, (name,material,"missing texture coordinates")
                elif name in WHEELS and material == "rim":
                    assert np.all((uv >= 0) & (uv <= 1)) or np.all(uv == -1), (name, material)
                else:
                    assert np.all(uv == -1), (name, material, "unexpected atlas UV")
                sections[material] = rows
            parts[name] = Part(pivot, sections)
        assert not stream.read(1), f"{path.name}: trailing bytes"
        return parts


def check_glass(parts):
    # Match the pane IDs assigned by FleetPane and the Hatch section in the loader.
    triangles = parts["Body"].sections["window"][:, :3].reshape(-1, 3, 3)
    centers = triangles.mean(axis=1)
    rear = centers[:, 0] < -100
    assert (~rear).any(), "missing windshield"
    assert (rear & (centers[:, 1] < 0)).any(), "missing rear left quarter glass"
    assert (rear & (centers[:, 1] > 0)).any(), "missing rear right quarter glass"
    for name in (*DOORS, "Boot"):
        assert "window" in parts[name].sections, (name, "missing glass")


def triangle_samples(triangles, spacing):
    """Include the vertices and sample the interiors even across long triangles."""
    for triangle in triangles:
        edges = triangle - np.roll(triangle, 1, axis=0)
        divisions = max(1, int(np.ceil(np.linalg.norm(edges, axis=1).max() / spacing)))
        for i in range(divisions + 1):
            j = np.arange(divisions - i + 1)[:, None]
            yield triangle[0] + (i * (triangle[1] - triangle[0])
                                 + j * (triangle[2] - triangle[0])) / divisions


def rubber_profile(part):
    points = part.sections["rubber"][:, :3]
    profile = np.unique(np.round(np.column_stack(
        (points[:, 1], np.hypot(points[:, 0], points[:, 2]))), 2), axis=0)
    # The smallest two rings are the beads and the remaining rings describe
    # the tread and shoulders. Both profiles share the far sidewall extrema.
    bead_radius = profile[:, 1].min()
    beads = profile[profile[:, 1] <= bead_radius + .02]
    shoulders = profile[profile[:, 1] > bead_radius + .02]
    assert len(beads) == 2 and len(shoulders) >= 4, profile
    return np.vstack((profile[0], beads, profile[-1])), shoulders


def check_tyre_clearance(main, bay, level):
    # Include the doors, lower shell, both cavas and the parts from the bay.
    panels = [(f"{name}/{slot}", rows[:, :3].reshape(-1, 3, 3) + part.pivot)
              for group in (main, bay) for name, part in group.items() if name not in WHEELS
              for slot, rows in part.sections.items()]
    # Stay inside the actual tread polygons and ignore contact within half a
    # centimetre of the profile. This is a geometric test at ride height.
    margin = .5
    failures = []
    checked = 0
    for index, name in enumerate(WHEELS):
        wheel = main[name]
        inner, outer = rubber_profile(wheel)
        outer_radius = outer[:, 1].max()
        max_width = max(abs(outer[:, 0]))
        for angle in ((-32, 0, 32) if index < 2 else (0,)):
            cosine, sine = np.cos(np.deg2rad(angle)), np.sin(np.deg2rad(angle))
            for label, triangles in panels:
                # Transform the body into wheel-local coordinates before
                # broad phase. Else the inner shoulders shift asymmetrically.
                local = triangles - wheel.pivot
                x, y = local[:, :, 0].copy(), local[:, :, 1].copy()
                local[:, :, 0] = cosine * x + sine * y
                local[:, :, 1] = -sine * x + cosine * y
                limits = np.array([outer_radius, max_width, outer_radius])
                possible = (local.max(axis=1) > -limits).all(1) & (local.min(axis=1) < limits).all(1)
                if not possible.any():
                    continue
                checked += int(possible.sum())
                samples = np.vstack(list(triangle_samples(local[possible], spacing=1.)))
                axial = samples[:, 1]
                radial = np.hypot(samples[:, 0], samples[:, 2])
                r_min = np.interp(axial, inner[:, 0], inner[:, 1])
                r_max = np.interp(axial, outer[:, 0], outer[:, 1])
                inside = ((axial > outer[0, 0] + margin) &
                          (axial < outer[-1, 0] - margin) &
                          (radial > r_min + margin) & (radial < r_max - margin))
                if inside.any():
                    failures.append(f"{name} {angle:+d} degrees {label} ({inside.sum()} samples)")
    assert checked, "no body triangles near the tyres"
    assert not failures, f"LOD{level} tyre penetration\n" + "\n".join(failures)
    print(f"LOD{level} tyre clearance: eight poses, {checked} candidate triangles")


def validate_level(directory, level, lab=False):
    prefix="lab" if lab else "auroch"
    rim="LabRim" if lab else "rim"
    suffix = f"LOD{level}" if level else ""
    main = read_fvc(directory / f"{prefix}{suffix}.fvc",lab)
    bay = read_fvc(directory / f"{prefix}Bay{suffix}.fvc",lab)
    if lab:
        slots={key for part in main.values() for key in part.sections}
        assert ATLAS <= slots, ATLAS-slots
        for key in sorted(ATLAS):
            print(key, sum(len(part.sections.get(key,()))//3 for part in main.values()))
    assert tuple(main) == MAIN, tuple(main)
    assert tuple(bay) == BAY, tuple(bay)
    for name in DOORS:
        sections = main[name].sections
        assert "window" in sections and len(sections) >= 3, (name, tuple(sections))
    for name in WHEELS:
        sections = main[name].sections
        assert "rubber" in sections and rim in sections, (name, tuple(sections))
        radius = lambda key: np.hypot(sections[key][:, 0], sections[key][:, 2]).max()
        assert radius(rim) + 0.5 < radius("rubber"), name
        assert abs(radius("rubber") - main[name].pivot[2]) <= 2.0, name
    check_glass(main)
    body_sections = main["Body"].sections
    assert {"Bay272A30", "Bay15181C", "Bay242932"} <= body_sections.keys(), "missing wheel, arch or liner"
    assert body_sections["Bay272A30"][:, 1].max() < -14, "steering wheel is not on the driver side"
    hubs = np.array([main[name].pivot for name in WHEELS])
    np.testing.assert_allclose(hubs[0::2, 0], hubs[1::2, 0], atol=0.3)
    np.testing.assert_allclose(hubs[0::2, 1], -hubs[1::2, 1], atol=0.3)
    assert abs(hubs[0, 0] - hubs[2, 0] - 300.3) <= 1.0, hubs
    for negative, positive in (DOORS[:2], DOORS[2:]):
        np.testing.assert_allclose(main[negative].pivot, main[positive].pivot * (1, -1, 1), atol=0.6)
    count = sum(part.count() for part in (*main.values(), *bay.values()))
    print(f"LOD{level}: {count} triangles, {len(main) + len(bay)} pieces")
    check_tyre_clearance(main, bay, level)
    return count, {("main", key): part for key, part in main.items()} | {
        ("bay", key): part for key, part in bay.items()
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fleet", type=Path, default=FLEET)
    parser.add_argument("--lab",action="store_true")
    args = parser.parse_args()
    if args.lab and args.fleet == FLEET:
        args.fleet /= "UrusLab"
    count, parts = validate_level(args.fleet, 0, args.lab)
    assert 35_000 <= count <= 75_000, count
    spec = run_path(str(CONFIG))
    for group, key in (("main", "PIVOTS"), ("bay", "BAY")):
        for name, pivot in spec[key].items():
            np.testing.assert_allclose(parts[group, name].pivot, pivot, atol=0.01, err_msg=name)
    for level in (1, 2):
        next_count, next_parts = validate_level(args.fleet, level, args.lab)
        assert 0 < next_count < count, (level, next_count, count)
        for key, part in parts.items():
            np.testing.assert_allclose(next_parts[key].pivot, part.pivot, atol=0.01, err_msg=str(key))
            extra = next_parts[key].sections.keys() - part.sections.keys()
            assert not extra, (level, key, extra)
        count = next_count
    print("AUROCH_FVC PASS")


if __name__ == "__main__":
    main()
