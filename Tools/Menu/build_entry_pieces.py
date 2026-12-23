"""Pieces of the opening (UI/ShadyportIntro.cpp): eight steel letters and the reeded coin that is the O.

    blender -b --factory-startup -P Tools/Menu/build_entry_pieces.py

Metres. X to the right, Z up, front toward -Y; the export turns it to front -X, right +Y in Unreal.
letters.json: outlines in units of the capital height. The letters stand on Z = 0 and are centred on their width.
"""
import json
import math
from pathlib import Path

import bpy
from mathutils import Matrix

FOLDER = Path(__file__).resolve().parents[2] / 'Assets/Interface/Menu/Entry'
HEIGHT, DEPTH, BEVEL = .115, .030, .0014
RADIUS, THICK, REEDS = .55 * HEIGHT, .0085, 240
bpy.ops.wm.read_factory_settings(use_empty=True)
SCENE = bpy.context.scene.collection


def material(name):
    return bpy.data.materials.get(name) or bpy.data.materials.new(name)


def sharp(mesh, degrees):
    """Soft shading that breaks at the edges, as real split vertices."""
    o = bpy.data.objects.new('part', mesh)
    SCENE.objects.link(o)
    for p in mesh.polygons:
        p.use_smooth = True
    e = o.modifiers.new('e', 'EDGE_SPLIT')
    e.split_angle = math.radians(degrees)
    done = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    bpy.data.objects.remove(o)
    return done


def export(name, meshes):
    parts = []
    for m in meshes:
        m.transform(Matrix.Rotation(-math.pi / 2, 4, 'Z'))
        o = bpy.data.objects.new(name, m)
        SCENE.objects.link(o)
        parts.append(o)
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts:
        o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    if len(parts) > 1:
        bpy.ops.object.join()
    o = bpy.context.view_layer.objects.active
    o.name = name
    bpy.ops.export_scene.fbx(filepath=str(FOLDER / f'{name}.fbx'), use_selection=True, object_types={'MESH'},
                             mesh_smooth_type='FACE', use_tspace=False, bake_anim=False, use_triangles=True)
    o.data.calc_loop_triangles()
    print('ENTRY', name, len(o.data.loop_triangles), [m.name for m in o.data.materials], [round(x * 100, 2) for x in o.dimensions])
    bpy.data.objects.remove(o)


def letter(q):
    c = bpy.data.curves.new('letter', 'CURVE')
    c.dimensions, c.fill_mode = '2D', 'BOTH'
    c.extrude, c.bevel_depth, c.offset, c.bevel_resolution = DEPTH / 2 - BEVEL, BEVEL, -BEVEL, 1
    for ring in q['c']:
        ring = ring[:-1] if ring[0] == ring[-1] else ring
        s = c.splines.new('POLY')
        s.points.add(len(ring) - 1)
        for p, (x, y) in zip(s.points, ring):
            p.co = ((x - q['x'] - q['w'] / 2) * HEIGHT, y * HEIGHT, 0, 1)
        s.use_cyclic_u = True
    o = bpy.data.objects.new('letter', c)
    SCENE.objects.link(o)
    m = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    bpy.data.objects.remove(o)
    # The caps and the sides of a filled curve do not share points.
    import bmesh
    b = bmesh.new()
    b.from_mesh(m)
    bmesh.ops.remove_doubles(b, verts=b.verts, dist=1e-6)
    b.to_mesh(m)
    b.free()
    m.transform(Matrix.Rotation(math.pi / 2, 4, 'X'))
    m.materials.clear()
    m.materials.append(material('Steel'))
    m = sharp(m, 20)
    while m.uv_layers:
        m.uv_layers.remove(m.uv_layers[0])
    uv = m.uv_layers.new(name='UVMap')
    for l in m.loops:
        x, y, z = m.vertices[l.vertex_index].co
        uv.data[l.index].uv = (x * 3 + y * 1.7, z * 3 + y * 2.3)
    return m


def coin():
    profile = [(.90, .62), (.925, 1), (.975, 1), (1, .72), (1, -.72), (.975, -1), (0, -1)]
    v, f, at = [], [], {}

    def point(j, i):
        i %= REEDS
        r, d = profile[j]
        if r == 0:
            i = 0
        if (j, i) not in at:
            k = r * RADIUS * (.982 if r > .995 and i % 2 else 1)
            a = 2 * math.pi * i / REEDS
            at[j, i] = len(v)
            v.append((k * math.cos(a), -d * THICK, k * math.sin(a)))
        return at[j, i]
    for j in range(len(profile) - 1):
        for i in range(REEDS):
            q = [point(j, i), point(j, i + 1), point(j + 1, i + 1), point(j + 1, i)]
            f.append([p for n, p in enumerate(q) if p not in q[:n]])
    ring = bpy.data.meshes.new('ring')
    ring.from_pydata(v, [], f)
    ring.materials.append(material('Gold'))
    ring = sharp(ring, 20)
    uv = ring.uv_layers.new(name='UVMap')
    for l in ring.loops:
        x, y, z = ring.vertices[l.vertex_index].co
        uv.data[l.index].uv = (x * 90, z * 90)
    r = RADIUS * .905
    rim = [(r * math.cos(2 * math.pi * i / 96), -THICK * .62, r * math.sin(2 * math.pi * i / 96)) for i in range(96)]
    face = bpy.data.meshes.new('face')
    face.from_pydata([(0, -THICK * .62, 0)] + rim, [], [(0, 1 + i, 1 + (i + 1) % 96) for i in range(96)])
    face.materials.append(material('Face'))
    uv = face.uv_layers.new(name='UVMap')
    for l in face.loops:
        x, y, z = face.vertices[l.vertex_index].co
        uv.data[l.index].uv = (.5 + x / r / 2, .5 + z / r / 2)
    # Outward faces: the ring looks away from its core, the face toward -Y.
    for mesh in (ring, face):
        import bmesh
        b = bmesh.new()
        b.from_mesh(mesh)
        for p in b.faces:
            n, c = p.normal, p.calc_center_median()
            side = n.y < 0 if mesh is face else None
            if side is None:
                d = math.hypot(c.x, c.z)
                if d < RADIUS * .92 and c.y < 0:          # inner wall down to the struck face: looks to the centre and the front
                    side = n.x * c.x + n.z * c.z < 0
                elif abs(n.y) > .6 or d < RADIUS * .9:
                    side = n.y * c.y > 0
                else:
                    side = n.x * c.x + n.z * c.z > 0
            if not side:
                p.normal_flip()
        b.to_mesh(mesh)
        b.free()
    return [ring, face]


record = json.loads((FOLDER / 'letters.json').read_text())
for index, q in enumerate(record['l']):
    if q['c']:
        export(f'SM_EntryLetter{index}', [letter(q)])
export('SM_EntryCoin', coin())
