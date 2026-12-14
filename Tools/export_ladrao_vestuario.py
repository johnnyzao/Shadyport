"""Split the approved FBX into dye regions and export face and hair morphs."""

import argparse
from pathlib import Path
import sys

import bpy
import bmesh
from mathutils import Vector
import numpy as np


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'Assets/Personagens/Modelos/Ladrao1024'


def interpolate(value):
    weight = np.clip(value, 0, 1)
    return weight * weight * (3 - 2 * weight)


def add_face_morphs(mesh, coords, is_head):
    x, y, z = coords.T
    def field(center, width, vertical, height):
        return (np.exp(-((x - center) / width)**2 - ((z - vertical) / height)**2)
                * interpolate((-y - 1) / 5) * is_head)

    jaw = field(0, 9.0, 155.3, 3.3)
    cheek = field(0, 8.5, 159.5, 4)
    nose = field(0, 2.45, 161.4, 2.4)
    chin = field(0, 4.4, 154.7, 1.85)
    forehead = field(0, 5.2, 168.0, 3.0)
    whole_face = interpolate((z - 151) / 7) * (1 - interpolate((z - 168) / 4)) * is_head
    zeros = np.zeros(len(x))

    def shape(name, dx=zeros, dy=zeros, dz=zeros):
        delta = np.stack((dx, dy, dz), axis=-1)
        deform = mesh.shape_key_add(name=name)
        deform.data.foreach_set('co', ((coords + delta) / 100).ravel())

    shape('Rosto01', .19 * x * jaw, -.49 * cheek, -.22 * chin)
    shape('Rosto02', -.17 * x * jaw, -.52 * nose, -.60 * chin)
    shape('Rosto03', .14 * x * cheek, .44 * nose, .45 * chin)
    shape('Rosto04', -.14 * x * cheek, -.39 * chin, .55 * forehead)
    shape('Rosto05', .08 * x * whole_face, -.72 * nose, -.32 * forehead)
    shape('Rosto07', -.15 * x * whole_face, .37 * nose, -.43 * chin)
    shape('Rosto08', .17 * x * cheek, -.25 * nose, .57 * chin)

    # Each deformation reaches zero at the roots to keep the surface closed.
    root = 171 - 4 * interpolate((y + 4) / 12)
    hair = interpolate((z - root) / 7) * is_head
    shape('Cabelo01', -.08 * x * hair, .25 * hair, -2.35 * hair)
    shape('Cabelo02', .095 * x * hair, -.45 * hair, 1.4 * hair)
    shape('Cabelo03', 1.64 * hair, .90 * hair, -.54 * hair)


def rebuild_back(mesh):
    """Excise the scanned satchel, then reconstruct a weighted jacket panel in bind space."""
    bm = bmesh.new()
    bm.from_mesh(mesh.data)
    removed = []
    for v in bm.verts:
        x, y, z = v.co * 100
        depth = max(10 if x < -20 and z > 113 else 5, 11.4 - .019*x*x)
        if (90 < z < 140 and y > depth and -32 < x < 12 and
                (z < 123 or abs(x) < 8) and (z < 130 or y > 12)):
            removed.append(v)
    bmesh.ops.delete(bm, geom=removed, context='VERTS')
    rim = {e for e in bm.edges if e.is_boundary and all(v.co.z < 1.45 for v in e.verts)}
    assert len(rim) == 249, 'Different scan or unexpected sleeve boundary'
    edge = next(iter(rim))
    loop = edge.link_loops[0]
    ring = [loop.link_loop_next.vert, loop.vert]
    rim.remove(edge)
    while rim:
        edge = next(e for e in ring[-1].link_edges if e in rim)
        rim.remove(edge)
        ring.append(edge.other_vert(ring[-1]))
    assert ring.pop() == ring[0]
    uv = bm.loops.layers.uv.active
    deform = bm.verts.layers.deform.active
    cloth = mesh.data.materials.find('Corpo')
    assert cloth >= 0
    def vertex(point):
        v = bm.verts.new(point / 100)
        remaining = 1.
        for name, lo, hi in [('pelvis',94,104),('spine_01',103,111),('spine_02',110,118),
                             ('spine_03',118,128),('spine_04',128,139),('spine_05',145,154)]:
            nxt = remaining * interpolate((point.z-lo)/(hi-lo))
            if remaining > nxt:
                v[deform][mesh.vertex_groups[name].index] = float(remaining-nxt)
            remaining = nxt
        return v
    def panel(verts):
        face = bm.faces.new(verts)
        face.material_index = cloth
        face.smooth = True
        for loop in face.loops:
            x, _, z = loop.vert.co * 100
            loop[uv].uv = ((280 + 1.3*x)/768, 1-(158 + 1.65*(z-85))/768)
    center = Vector((-2, 13, 111))
    outer = [v.co * 100 for v in ring]
    # Smooth the scan boundary progressively toward the panel centre. Keeping
    # the outer loop untouched retains the original sleeve and waist seams.
    for step in range(1, 21):
        for _ in range(4):
            outer = [(outer[i-1]+2*pt+outer[(i+1)%len(outer)])/4 for i,pt in enumerate(outer)]
        inner = []
        t = step/21
        for point in outer:
            q = point.lerp(center, t)
            depth = 13.65 - .021*q.x*q.x - .0015*(q.z-115)**2
            q.y += (depth-q.y)*min(t*5,1)
            inner.append(vertex(q))
        for i,v in enumerate(ring):
            panel((ring[i-1],v,inner[i],inner[i-1]))
        ring = inner
    center.y = 13.54
    tip = vertex(center)
    for i,v in enumerate(ring):
        panel((ring[i-1],v,tip))
    bmesh.ops.triangulate(bm,faces=[f for f in bm.faces if len(f.verts)>3])
    assert not any(e.is_boundary and e.verts[0].co.z < 1.45 for e in bm.edges)
    # Relax the raised scan of the strap without touching the sleeves.
    strap = []
    for v in bm.verts:
        x, y, z = v.co*100
        if 93 < z < 144 and y < -4 and abs(x - .57*(z-121)) < 4.7 and abs(x)<17:
            strap.append(v)
    for _ in range(8):
        bmesh.ops.smooth_vert(bm, verts=strap, factor=.48, use_axis_x=False, use_axis_y=True, use_axis_z=False)
    # Match the shoulder line on both sides after removing the raised webbing.
    shoulder = []
    for v in bm.verts:
        x, y, z = v.co*100
        if 9.5 < x < 20 and 134 < z < 153 and all(f.material_index==cloth for f in v.link_faces):
            w = interpolate((x-9.5)/2.7)*interpolate((20-x)/3.5)*interpolate((z-134)/8)
            v.co.z -= .021*w
            shoulder.append(v)
    for _ in range(5):
        bmesh.ops.smooth_vert(bm, verts=shoulder, factor=.48, use_axis_x=True, use_axis_y=True, use_axis_z=True)
    bm.normal_update()
    bm.to_mesh(mesh.data)
    bm.free()
    mesh.data.update()
    print('CAIS_BACK',len(removed),len(mesh.data.polygons))


def export(destination):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(SOURCE / 'SK_Ladrao.fbx'), use_image_search=False, use_anim=False)
    mesh = next(obj for obj in bpy.context.scene.objects if obj.type == 'MESH')
    assert np.allclose(mesh.matrix_world, np.eye(4), atol=1e-5)
    rebuild_back(mesh)
    faces = mesh.data.polygons
    material_ids = np.empty(len(faces), dtype=np.int32)
    loop_offsets = np.empty(len(faces), dtype=np.int32)
    faces.foreach_get('material_index', material_ids)
    faces.foreach_get('loop_start', loop_offsets)
    assert len(mesh.data.loops) == len(faces) * 3
    loops = np.empty(len(mesh.data.loops), dtype=np.int32)
    mesh.data.loops.foreach_get('vertex_index', loops)
    coords = np.empty(len(mesh.data.vertices) * 3, dtype=np.float32)
    mesh.data.vertices.foreach_get('co', coords)
    coords = coords.reshape((-1, 3)) * 100
    # Two draw sections. All pigments are selected per pixel in bind space.
    triangles = loop_offsets[:, None] + np.arange(3)
    head_vertices = np.zeros(len(coords), dtype=bool)
    head_vertices[loops[triangles[material_ids==mesh.data.materials.find('Cabeca')]].ravel()] = True
    assert head_vertices.any() and not head_vertices.all()
    mesh.shape_key_add(name='Basis')
    # Rosto06 is the sculpt as delivered and is represented by zero morph weight.
    add_face_morphs(mesh, coords, head_vertices)
    bpy.ops.export_scene.fbx(filepath=str(destination), object_types={'ARMATURE', 'MESH'},
                             add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE',
                             use_armature_deform_only=False, use_mesh_modifiers=False,
                             axis_forward='-Z', axis_up='Y', path_mode='STRIP')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('fbx', type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index('--') + 1:])
    export(args.fbx.resolve())
