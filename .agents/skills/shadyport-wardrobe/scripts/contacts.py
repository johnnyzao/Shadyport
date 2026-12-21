"""Check static face/body combinations of a garment on Rua in Blender."""
import argparse
import csv
from pathlib import Path
import sys
import bpy
import numpy as np
from mathutils.bvhtree import BVHTree


def geometry(obj):
    mat = np.array(obj.matrix_world)
    def world(buf):
        values = np.empty(3 * len(buf), dtype="f")
        buf.foreach_get("co", values)
        return (values.reshape(-1, 3) @ mat[:3, :3].T + mat[:3, 3]) * 100
    keys = obj.data.shape_keys
    base = world(keys.key_blocks[0].data if keys else obj.data.vertices)
    offsets = {k.name: world(k.data) - base for k in keys.key_blocks[1:]} if keys else {}
    obj.data.calc_loop_triangles()
    faces = np.array([list(x.vertices) for x in obj.data.loop_triangles])
    if not len(faces) or not np.isfinite(base).all():
        raise ValueError(obj.name)
    return base, offsets, faces


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--piece", required=True)
    parser.add_argument("--body")
    parser.add_argument("--csv", type=Path, required=True)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    piece = bpy.data.objects[args.piece]
    candidates = [x for x in bpy.context.scene.objects if x.type == "MESH" and x != piece]
    if not args.body and len(candidates) != 1:
        parser.error("Indica --body com o nome da malha do corpo.")
    body = bpy.data.objects[args.body] if args.body else candidates[0]
    a, ak, fa = geometry(body)
    b, bk, fb = geometry(piece)
    if body.find_armature() is None or body.find_armature() != piece.find_armature():
        raise ValueError("As malhas devem partilhar a armadura na pose de ligação.")
    groups = [["base"] + [k for k in ak if k.startswith(prefix)] for prefix in ("Corpo_", "Cara_")]
    if min(map(len, groups)) < 2:
        raise ValueError("Faltam variantes Rua no corpo.")
    count = failed = 0
    with args.csv.open("w", newline="", encoding="utf-8") as file:
        csvout = csv.writer(file)
        csvout.writerow(["piece", "body", "face", "triangle_pairs"])
        for c in groups[0]:
            for f in groups[1]:
                p = a + ak.get(c, 0) + ak.get(f, 0)
                q = b + bk.get(c, 0) + bk.get(f, 0)
                if not np.isfinite(q).all() or not np.isfinite(p).all():
                    raise ValueError((c, f))
                # Cull only triangles fully outside the deformed vertical range.
                z = p[fa, 2]
                subset = fa[(z.min(1) <= q[:, 2].max()) & (z.max(1) >= q[:, 2].min())]
                if not len(subset):
                    raise ValueError("A peça não coincide em altura com o corpo.")
                ids, compact = np.unique(subset, return_inverse=True)
                skin = BVHTree.FromPolygons(p[ids].tolist(), compact.reshape(-1, 3).tolist(), all_triangles=True)
                cloth = BVHTree.FromPolygons(q.tolist(), fb.tolist(), all_triangles=True)
                hits = skin.overlap(cloth)
                csvout.writerow([piece.name, c, f, len(hits)])
                count += 1
                failed += bool(hits)
    print("RUA_STATIC", piece.name, count, "intersections", failed)
    if failed:
        raise ValueError("Inspeciona os contactos assinalados no CSV.")


if __name__ == "__main__":
    main()
