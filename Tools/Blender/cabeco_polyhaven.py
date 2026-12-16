"""Quay bollard study for the Baía: Poly Haven PBR finish vs Barro mate.

Run with Blender 5.2 in background:
  blender -b --factory-startup -P cabeco_polyhaven.py -- <textures-dir> <output-dir>
The textures directory holds the 1K Poly Haven maps (rusty_metal_04,
brushed_concrete) and the small_harbour_morning HDRI. Units are metres.
"""
import math
import os
import sys

import bmesh
import bpy

args = sys.argv[sys.argv.index("--") + 1:]
TEX, OUT = (os.path.abspath(a) for a in args[:2])
os.makedirs(OUT, exist_ok=True)

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = "METRIC"

# Bollard profile (radius, height) in metres, revolved around Z: a cast-iron
# "mushroom" bollard with a flange, a slightly tapered post and a wide cap.
PROFILE = [
    (0.000, 0.000), (0.235, 0.000), (0.235, 0.035), (0.205, 0.050), (0.160, 0.070),
    (0.150, 0.110), (0.140, 0.380), (0.150, 0.420), (0.200, 0.455), (0.225, 0.480),
    (0.225, 0.515), (0.205, 0.545), (0.150, 0.565), (0.000, 0.575),
]


def revolve(name, profile, segments=48):
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()
    rings = []
    for i in range(segments):
        angle = 2 * math.pi * i / segments
        ring = [bm.verts.new((r * math.cos(angle), r * math.sin(angle), z)) for r, z in profile]
        rings.append(ring)
    # Cylindrical UVs: U goes once around, V follows the profile length, so
    # the texture keeps the same density along the whole silhouette.
    lengths = [0.0]
    for (r0, z0), (r1, z1) in zip(profile, profile[1:]):
        lengths.append(lengths[-1] + math.hypot(r1 - r0, z1 - z0))
    uv = bm.loops.layers.uv.new("UVMap")
    for i in range(segments):
        a, b = rings[i], rings[(i + 1) % segments]
        for j in range(len(profile) - 1):
            quad = [a[j], b[j], b[j + 1], a[j + 1]]
            coords = [(i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)]
            face = bm.faces.new(quad)
            for loop, (ui, vj) in zip(face.loops, coords):
                loop[uv].uv = (ui / segments, lengths[vj] / lengths[-1])
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    scene.collection.objects.link(obj)
    for poly in mesh.polygons:
        poly.use_smooth = True
    return obj


def plinth(name):
    bpy.ops.mesh.primitive_cube_add(size=1)
    obj = bpy.context.active_object
    obj.name = name
    obj.scale = (0.80, 0.80, 0.16)
    obj.location.z = -0.08
    bpy.ops.object.transform_apply(scale=True, location=True)
    bevel = obj.modifiers.new("Bevel", "BEVEL")
    bevel.width = 0.025
    bevel.segments = 3
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    return obj


def unwrap(obj):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=0.02)
    bpy.ops.object.mode_set(mode="OBJECT")


def pbr(name, stem, scale):
    mat = bpy.data.materials.new(name)
    nodes, links = mat.node_tree.nodes, mat.node_tree.links
    bsdf = nodes["Principled BSDF"]
    mapping = nodes.new("ShaderNodeMapping")
    mapping.inputs["Scale"].default_value = (scale, scale, scale)
    links.new(nodes.new("ShaderNodeTexCoord").outputs["UV"], mapping.inputs["Vector"])

    def image(suffix, colour):
        node = nodes.new("ShaderNodeTexImage")
        node.image = bpy.data.images.load(os.path.join(TEX, f"{stem}_{suffix}_1k.jpg"))
        node.image.colorspace_settings.name = "sRGB" if colour else "Non-Color"
        links.new(mapping.outputs["Vector"], node.inputs["Vector"])
        return node

    links.new(image("diff", True).outputs["Color"], bsdf.inputs["Base Color"])
    arm = nodes.new("ShaderNodeSeparateColor")
    links.new(image("arm", False).outputs["Color"], arm.inputs["Color"])
    links.new(arm.outputs["Green"], bsdf.inputs["Roughness"])
    links.new(arm.outputs["Blue"], bsdf.inputs["Metallic"])
    normal = nodes.new("ShaderNodeNormalMap")
    links.new(image("nor_gl", False).outputs["Color"], normal.inputs["Color"])
    links.new(normal.outputs["Normal"], bsdf.inputs["Normal"])
    return mat


def matte(name, hex_colour, roughness=0.92):
    mat = bpy.data.materials.new(name)
    bsdf = mat.node_tree.nodes["Principled BSDF"]
    rgb = [int(hex_colour[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    bsdf.inputs["Base Color"].default_value = (*[c ** 2.2 for c in rgb], 1)
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["Metallic"].default_value = 0.0
    return mat


materials = {
    "PolyHaven": (pbr("M_Cabeco_Ferro_PH", "rusty_metal_04", 1.0),
                  pbr("M_Cabeco_Betao_PH", "brushed_concrete", 1.0)),
    "BarroMate": (matte("M_Cabeco_Ferro_Barro", "#1E2B3C"),
                  matte("M_Cabeco_Betao_Barro", "#A8BDD0", 0.95)),
}

variants = {}
for offset, key in ((-0.6, "PolyHaven"), (0.6, "BarroMate")):
    iron, stone = materials[key]
    post = revolve(f"SM_Cabeco_{key}", PROFILE)
    base = plinth(f"SM_Cabeco_{key}_Base")
    unwrap(base)
    for obj, mat in ((post, iron), (base, stone)):
        obj.data.materials.append(mat)
    post.parent = base
    base.location.x = offset
    variants[key] = (base, post)

# Quay floor, lighting and camera for the side-by-side render.
bpy.ops.mesh.primitive_plane_add(size=6, location=(0, 0, -0.16))
floor = bpy.context.active_object
floor.data.materials.append(matte("M_Cais", "#6E7F90", 0.98))

world = bpy.data.worlds.new("Porto")
scene.world = world
env = world.node_tree.nodes.new("ShaderNodeTexEnvironment")
env.image = bpy.data.images.load(os.path.join(TEX, "small_harbour_morning_1k.hdr"))
world.node_tree.links.new(env.outputs["Color"], world.node_tree.nodes["Background"].inputs["Color"])

cam_data = bpy.data.cameras.new("Camera")
cam_data.lens = 50
cam = bpy.data.objects.new("Camera", cam_data)
scene.collection.objects.link(cam)
cam.location = (0, -3.1, 1.25)
cam.rotation_euler = (math.radians(73), 0, 0)
scene.camera = cam

scene.render.engine = "CYCLES"
scene.cycles.samples = 96
scene.cycles.use_denoising = True
scene.render.resolution_x, scene.render.resolution_y = 1600, 900
scene.render.image_settings.file_format = "PNG"
scene.render.filepath = os.path.join(OUT, "comparacao.png")
bpy.ops.render.render(write_still=True)

bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, "Cabeco_PolyHaven.blend"))

# One importable file per variant: FBX for Unreal (metres in Blender arrive
# as centimetres) and GLB as the portable copy.
for key, (base, post) in variants.items():
    bpy.ops.object.select_all(action="DESELECT")
    base.location.x = 0
    for obj in (base, post):
        obj.select_set(True)
    bpy.context.view_layer.objects.active = base
    stem = os.path.join(OUT, f"SM_Cabeco_{key}")
    bpy.ops.export_scene.fbx(filepath=stem + ".fbx", use_selection=True, apply_scale_options="FBX_SCALE_NONE",
                             path_mode="COPY", embed_textures=False, mesh_smooth_type="FACE")
    bpy.ops.export_scene.gltf(filepath=stem + ".glb", use_selection=True, export_format="GLB")
print("SHADYPORT_CABECO_DONE")
