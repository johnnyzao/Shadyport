"""Blender steps of game_car.py. blender -b --factory-startup -P atlas_blender.py -- unwrap|bake FOLDER SIZE

unwrap reads chart.npz (v, f, weight) and writes uv.npy. bake reads it with block.npz (other solids) and writes shade.npy.
"""
import sys

import bpy
import numpy as np

mode, folder, size, *angle = sys.argv[sys.argv.index("--") + 1:]
size = int(size)
d = np.load(folder + "/chart.npz")
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene


def solid(name, v, f):
    me = bpy.data.meshes.new(name)
    me.vertices.add(len(v))
    me.vertices.foreach_set("co", (v * .01).astype("f4").ravel())
    me.loops.add(len(f) * 3)
    me.loops.foreach_set("vertex_index", f.astype("i4").ravel())
    me.polygons.add(len(f))
    me.polygons.foreach_set("loop_start", np.arange(0, len(f) * 3, 3, dtype="i4"))
    me.update(calc_edges=True)
    o = bpy.data.objects.new(name, me)
    scene.collection.objects.link(o)
    return o


o = solid("car", d["v"], d["f"][:, ::-1])  # the game winds faces the other way
layer = o.data.uv_layers.new(name="UV")
bpy.context.view_layer.objects.active = o
o.select_set(True)
if mode == "unwrap":
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=np.radians(float(angle[0]) if angle else 72), island_margin=0, area_weight=.3, correct_aspect=False, scale_to_bounds=False)
    bpy.ops.uv.average_islands_scale()
    bpy.ops.object.mode_set(mode="OBJECT")
    layer = o.data.uv_layers.active
    uv = np.empty(len(layer.data) * 2, "f4")
    layer.data.foreach_get("uv", uv)
    # pieces of one kind get the same density, whatever the island they share
    uv = uv.reshape(-1, 3, 2) * d["weight"][:, None, None]
    layer.data.foreach_set("uv", uv.astype("f4").ravel())
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.select_all(action="SELECT")
    bpy.ops.uv.pack_islands(rotate=True, rotate_method="CARDINAL", scale=True, margin_method="FRACTION", margin=2.5 / size, shape_method="CONCAVE")
    bpy.ops.object.mode_set(mode="OBJECT")
    layer = o.data.uv_layers.active
    uv = np.empty(len(layer.data) * 2, "f4")
    layer.data.foreach_get("uv", uv)
    np.save(folder + "/uv.npy", uv.reshape(-1, 3, 2)[:, ::-1])
else:
    layer.data.foreach_set("uv", np.load(folder + "/uv.npy")[:, ::-1].astype("f4").ravel())
    b = np.load(folder + "/block.npz")
    solid("other", b["v"], b["f"][:, ::-1])
    # the light lining may touch the skin from behind, which would stain it: it casts no shade and gets a flat one
    bpy.ops.object.mode_set(mode="OBJECT")
    import bmesh
    mesh = bmesh.new()
    mesh.from_mesh(o.data)
    mesh.faces.ensure_lookup_table()
    bmesh.ops.delete(mesh, geom=[mesh.faces[i] for i in np.flatnonzero(b["bare"])], context="FACES")
    mesh.to_mesh(o.data)
    mesh.free()
    m = bpy.data.materials.new("bake")
    m.use_nodes = True
    n = m.node_tree.nodes.new("ShaderNodeTexImage")
    n.image = bpy.data.images.new("shade", size, size, float_buffer=True)
    m.node_tree.nodes.active = n
    o.data.materials.append(m)
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 48
    scene.world = bpy.data.worlds.new("w")
    scene.world.light_settings.distance = .45
    bpy.ops.object.bake(type="AO", margin=4, use_clear=True)
    out = np.empty(size * size * 4, "f4")
    n.image.pixels.foreach_get(out)
    np.save(folder + "/shade.npy", out.reshape(size, size, 4)[::-1, :, 0])
print("ATLAS PASS", mode)
