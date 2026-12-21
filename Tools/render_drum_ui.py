"""Imagens do tambor, da moeda e da bala para os menus. Na raiz do Shadyport:
blender -b -P Tools/render_drum_ui.py

Uses the 3D pieces of the intro. The drum has eight identical chambers, so eight frames are enough
over a 45-degree turn: the light stays still and the metal rotates. The sheet has 4 x 2 frames.
"""
import math
from pathlib import Path

import bpy
import numpy as np
from mathutils import Matrix, Vector

FOLDER = Path(__file__).resolve().parents[1] / "Assets/Interface/Menu/Drum"
TMP = Path(bpy.app.tempdir)
# cor sRGB, rugosidade, metal
COLORS = {"aco": ("34465C", .38, .6), "latao": ("E9A93F", .28, .8), "cobre": ("C4673A", .34, .8), "preto": ("020408", 1, 0),
         "ouro": ("FFB914", .32, .55)}

bpy.ops.wm.read_factory_settings(use_empty=True)
stage = bpy.context.scene
stage.render.engine = "CYCLES"
stage.cycles.samples = 96
stage.cycles.use_denoising = True
stage.render.film_transparent = True
stage.view_settings.view_transform = "Standard"
stage.render.image_settings.color_mode = "RGBA"
stage.render.resolution_x = stage.render.resolution_y = 1024


def linear(h):
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return [x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c] + [1]


def paint(o):
    for s in o.material_slots:
        label = s.material.name.split(".")[0]
        m = bpy.data.materials.new(label)
        m.use_nodes = True
        p = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        if label == "cara":
            t = m.node_tree.nodes.new("ShaderNodeTexImage")
            t.image = bpy.data.images.load(str(FOLDER.parent / "T_Lookout.png"))
            m.node_tree.links.new(t.outputs[0], p.inputs["Base Color"])
            p.inputs["Roughness"].default_value = .5
        else:
            tint, rug, metal = COLORS[label]
            p.inputs["Base Color"].default_value = linear(tint)
            p.inputs["Roughness"].default_value = rug
            p.inputs["Metallic"].default_value = metal
            if label == "preto":
                p.inputs["Specular IOR Level"].default_value = 0
        s.material = m


def part(label):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=str(FOLDER / f"{label}.fbx"))
    o = next(x for x in bpy.data.objects if x not in before and x.type == "MESH")
    o.data.transform(o.matrix_world)
    o.matrix_world = Matrix()
    paint(o)
    o.hide_render = True
    return o


def light(place, strength, extent, tint):
    d = bpy.data.lights.new("l", "AREA")
    d.energy, d.size, d.color = strength, extent, tint
    o = bpy.data.objects.new("l", d)
    o.location = place
    o.rotation_euler = (-Vector(place)).to_track_quat("-Z", "Y").to_euler()
    stage.collection.objects.link(o)


# The camera looks toward +X. The right of the screen is -Y.
light((-5, 4.5, 5.5), 620, 3, (1, .93, .82))
light((-7, -1, .5), 120, 5, (1, 1, 1))
light((-2.5, -5.5, -2.5), 330, 2, (.45, .8, 1))
light((-1.2, -2.5, 5), 260, 1.5, (1, .78, .5))
backdrop = bpy.data.worlds.new("m")
backdrop.use_nodes = True
backdrop.node_tree.nodes["Background"].inputs[0].default_value = (.05, .07, .1, 1)
stage.world = backdrop
cam = bpy.data.objects.new("c", bpy.data.cameras.new("c"))
stage.collection.objects.link(cam)
cam.data.type = "ORTHO"
cam.matrix_world = Matrix(((0, 0, -1, -12), (-1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1)))
stage.camera = cam


def remove(label, width, side):
    cam.data.ortho_scale = width
    stage.render.resolution_x = stage.render.resolution_y = side
    stage.render.filepath = str(TMP / f"{label}.png")
    bpy.ops.render.render(write_still=True)
    im = bpy.data.images.load(stage.render.filepath)
    x = np.empty(side * side * 4, np.float32)
    im.pixels.foreach_get(x)
    return x.reshape(side, side, 4)


def store(label, x):
    a, l, _ = x.shape
    im = bpy.data.images.new(label, l, a, alpha=True)
    im.pixels.foreach_set(x.astype(np.float32).ravel())
    im.filepath_raw = str(FOLDER / f"{label}.png")
    im.file_format = "PNG"
    im.save()
    print("IMAGEM", label, l, a)


drum, coin, bullet = part("SM_Drum"), part("SM_Coin"), part("SM_Bullet")
drum.hide_render = False
leaf = np.zeros((2048, 4096, 4))
for q in range(8):
    # Rotates clockwise, seen from the camera.
    drum.rotation_euler = (math.radians(45 * q / 8), 0, 0)
    c, l = q % 4, 1 - q // 4
    leaf[l * 1024:(l + 1) * 1024, c * 1024:(c + 1) * 1024] = remove(f"t{q}", 4, 1024)
store("T_UiDrum", leaf)
drum.hide_render = True
coin.hide_render = False
store("T_UiCoin", remove("moeda", 2.2, 512))
coin.hide_render = True
bullet.hide_render = False
store("T_UiBullet", remove("bala", .6, 256))
