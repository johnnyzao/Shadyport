"""Imagens do tambor, da moeda e da bala para os menus. Na raiz do Shadyport:
blender -b -P Tools/render_tambor_ui.py

Usa as peças 3D da entrada. O tambor tem oito câmaras iguais, por isso bastam oito fotogramas
numa volta de 45 graus: a luz fica parada e o metal roda. A folha tem 4 x 2 fotogramas.
"""
import math
from pathlib import Path

import bpy
import numpy as np
from mathutils import Matrix, Vector

PASTA = Path(__file__).resolve().parents[1] / "Assets/Interface/Menu/Tambor"
TMP = Path(bpy.app.tempdir)
# cor sRGB, rugosidade, metal
CORES = {"aco": ("34465C", .38, .6), "latao": ("E9A93F", .28, .8), "cobre": ("C4673A", .34, .8), "preto": ("020408", 1, 0),
         "ouro": ("FFB914", .32, .55)}

bpy.ops.wm.read_factory_settings(use_empty=True)
cena = bpy.context.scene
cena.render.engine = "CYCLES"
cena.cycles.samples = 96
cena.cycles.use_denoising = True
cena.render.film_transparent = True
cena.view_settings.view_transform = "Standard"
cena.render.image_settings.color_mode = "RGBA"
cena.render.resolution_x = cena.render.resolution_y = 1024


def linear(h):
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return [x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c] + [1]


def pintar(o):
    for s in o.material_slots:
        nome = s.material.name.split(".")[0]
        m = bpy.data.materials.new(nome)
        m.use_nodes = True
        p = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        if nome == "cara":
            t = m.node_tree.nodes.new("ShaderNodeTexImage")
            t.image = bpy.data.images.load(str(PASTA.parent / "T_Lookout.png"))
            m.node_tree.links.new(t.outputs[0], p.inputs["Base Color"])
            p.inputs["Roughness"].default_value = .5
        else:
            cor, rug, metal = CORES[nome]
            p.inputs["Base Color"].default_value = linear(cor)
            p.inputs["Roughness"].default_value = rug
            p.inputs["Metallic"].default_value = metal
            if nome == "preto":
                p.inputs["Specular IOR Level"].default_value = 0
        s.material = m


def peca(nome):
    antes = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=str(PASTA / f"{nome}.fbx"))
    o = next(x for x in bpy.data.objects if x not in antes and x.type == "MESH")
    o.data.transform(o.matrix_world)
    o.matrix_world = Matrix()
    pintar(o)
    o.hide_render = True
    return o


def luz(lugar, forca, tamanho, cor):
    d = bpy.data.lights.new("l", "AREA")
    d.energy, d.size, d.color = forca, tamanho, cor
    o = bpy.data.objects.new("l", d)
    o.location = lugar
    o.rotation_euler = (-Vector(lugar)).to_track_quat("-Z", "Y").to_euler()
    cena.collection.objects.link(o)


# A câmara olha para +X. A direita do ecrã é -Y.
luz((-5, 4.5, 5.5), 620, 3, (1, .93, .82))
luz((-7, -1, .5), 120, 5, (1, 1, 1))
luz((-2.5, -5.5, -2.5), 330, 2, (.45, .8, 1))
luz((-1.2, -2.5, 5), 260, 1.5, (1, .78, .5))
mundo = bpy.data.worlds.new("m")
mundo.use_nodes = True
mundo.node_tree.nodes["Background"].inputs[0].default_value = (.05, .07, .1, 1)
cena.world = mundo
cam = bpy.data.objects.new("c", bpy.data.cameras.new("c"))
cena.collection.objects.link(cam)
cam.data.type = "ORTHO"
cam.matrix_world = Matrix(((0, 0, -1, -12), (-1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1)))
cena.camera = cam


def tirar(nome, largura, lado):
    cam.data.ortho_scale = largura
    cena.render.resolution_x = cena.render.resolution_y = lado
    cena.render.filepath = str(TMP / f"{nome}.png")
    bpy.ops.render.render(write_still=True)
    im = bpy.data.images.load(cena.render.filepath)
    x = np.empty(lado * lado * 4, np.float32)
    im.pixels.foreach_get(x)
    return x.reshape(lado, lado, 4)


def guardar(nome, x):
    a, l, _ = x.shape
    im = bpy.data.images.new(nome, l, a, alpha=True)
    im.pixels.foreach_set(x.astype(np.float32).ravel())
    im.filepath_raw = str(PASTA / f"{nome}.png")
    im.file_format = "PNG"
    im.save()
    print("IMAGEM", nome, l, a)


tambor, moeda, bala = peca("SM_Tambor"), peca("SM_Moeda"), peca("SM_Bala")
tambor.hide_render = False
folha = np.zeros((2048, 4096, 4))
for q in range(8):
    # Roda no sentido dos ponteiros do relógio, visto da câmara.
    tambor.rotation_euler = (math.radians(45 * q / 8), 0, 0)
    c, l = q % 4, 1 - q // 4
    folha[l * 1024:(l + 1) * 1024, c * 1024:(c + 1) * 1024] = tirar(f"t{q}", 4, 1024)
guardar("T_UiTambor", folha)
tambor.hide_render = True
moeda.hide_render = False
guardar("T_UiMoeda", tirar("moeda", 2.2, 512))
moeda.hide_render = True
bala.hide_render = False
guardar("T_UiBala", tirar("bala", .6, 256))
