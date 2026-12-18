# Shadyport · Breaker · imagens da preview com ações (Blender 4.5, EEVEE). Provisório até haver captura no Unreal.
#
#   blender -b --factory-startup -P render_preview.py -- <modelo.glb|.blend> <pasta> <conjunto> [--res 1400]
#
# conjunto: spin    -> 0..47.png (rotação 360° em passos de 7,5°), 48.png (perfil), 49.png (topo)
#           recarga -> r00..r30.png, 24 fps, contactos do Direto 06 nas imagens 6 (sai) e 20 (encaixa)
#           disparo -> d00..d07.png, 24 fps, recuo e clarão na imagem 0
# Convenção dos modelos: cano para -X, Z para cima (como a Vaga.glb). O carregador da Breaker é o objeto SM_Breaker_Mag.
import bpy, sys, math
from mathutils import Vector, Matrix, Euler

A = sys.argv[sys.argv.index('--') + 1:]
SRC, OUT, SET = A[0], A[1].rstrip('/\\'), A[2]
RES = int(A[A.index('--res') + 1]) if '--res' in A else 1400

if SRC.endswith('.blend'):
    bpy.ops.wm.open_mainfile(filepath=SRC)
else:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=SRC)
sc = bpy.context.scene
for o in list(sc.objects):
    if o.type not in ('MESH', 'EMPTY'): bpy.data.objects.remove(o)
meshes = [o for o in sc.objects if o.type == 'MESH']
for o in meshes:
    if o.parent:
        mw = o.matrix_world.copy(); o.parent = None; o.matrix_world = mw
    o.data.transform(o.matrix_world); o.matrix_world = Matrix.Identity(4)
pts = [v.co for o in meshes for v in o.data.vertices]
lo = Vector([min(p[i] for p in pts) for i in range(3)]); hi = Vector([max(p[i] for p in pts) for i in range(3)])
centre, size = (lo + hi) / 2, hi - lo
rig = bpy.data.objects.new('rig', None); sc.collection.objects.link(rig); rig.location = centre
for o in meshes:
    o.parent = rig; o.matrix_parent_inverse = Matrix.Translation(-centre)
mag = next((o for o in meshes if o.name.endswith('_Mag')), None)

# Câmara ortográfica, ligeiramente acima, enquadramento 2:1 como o Estaleiro 07.
cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera = cam
cam.data.type = 'ORTHO'; cam.data.ortho_scale = max(size.x, size.y) * 1.16
cam.data.clip_end = 50
def aim(elev_deg, yaw_deg=0, top=False):
    if top:
        cam.location = centre + Vector((0, 0, 6)); cam.rotation_euler = (0, 0, 0); return
    e = math.radians(elev_deg)
    cam.location = centre + Vector((0, -6 * math.cos(e), 6 * math.sin(e)))
    cam.rotation_euler = (math.pi / 2 - e, 0, 0)
    rig.rotation_euler = (0, 0, math.radians(yaw_deg))

# Luz de estúdio neutra.
w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True
w.node_tree.nodes['Background'].inputs['Color'].default_value = (.62, .64, .63, 1)
w.node_tree.nodes['Background'].inputs['Strength'].default_value = .75
for name, rot, energy in [('key', (math.radians(50), 0, math.radians(-35)), 3.2), ('rim', (math.radians(115), 0, math.radians(150)), 2.0)]:
    l = bpy.data.objects.new(name, bpy.data.lights.new(name, 'SUN')); l.data.energy = energy; l.rotation_euler = rot
    sc.collection.objects.link(l)
sc.render.engine = 'BLENDER_EEVEE_NEXT' if 'BLENDER_EEVEE_NEXT' in [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items] else 'BLENDER_EEVEE'
sc.render.film_transparent = True
sc.render.resolution_x, sc.render.resolution_y = RES, RES // 2
sc.render.image_settings.file_format = 'PNG'; sc.render.image_settings.color_mode = 'RGBA'
sc.view_settings.view_transform = 'Standard'
try: sc.eevee.taa_render_samples = 32
except Exception: pass

def shot(path):
    sc.render.filepath = path; bpy.ops.render.render(write_still=True)

if SET == 'spin':
    for i in range(48):
        aim(14, 25 + (i - 3) * 7.5); shot(f'{OUT}/{i}.png')
    aim(0, 0); shot(f'{OUT}/48.png')
    aim(0, 0, top=True); rig.rotation_euler = (0, 0, 0); shot(f'{OUT}/49.png')

elif SET == 'recarga':
    # Curvas da recarga reaproveitada da Vaga: inclina, solta (6), retira, novo carregador, encaixa (20), volta.
    smooth = lambda t: t * t * (3 - 2 * t)
    def at(f):
        roll = 18 * smooth(min(1, f / 4)) if f < 22 else 18 * (1 - smooth(min(1, (f - 22) / 8)))
        drop = 0.0; vis = True
        if 4 <= f < 6: drop = .004 * (f - 4) / 2
        elif 6 <= f < 12: drop = .008 + .32 * ((f - 6) / 6) ** 2
        elif 12 <= f < 14: vis = False
        elif 14 <= f < 20: drop = .24 * (1 - smooth((f - 14) / 6)) + .006
        elif f == 20: drop = 0
        return roll, drop, vis
    for f in range(31):
        roll, drop, vis = at(f)
        aim(10, 22)
        rig.rotation_euler = Euler((math.radians(roll), math.radians(-4 * roll / 18), math.radians(22)))
        if mag:
            mag.location = (0, 0, 0); mag.matrix_parent_inverse = Matrix.Translation(-centre + Vector((0, 0, -drop)))
            mag.hide_render = not vis
        shot(f'{OUT}/r{f:02d}.png')

elif SET == 'disparo':
    # Clarão: cone emissivo na boca do cano (o extremo -X do modelo, à altura do cano).
    muzzle_x = lo.x
    bore = [v.co for o in meshes for v in o.data.vertices if v.co.x < lo.x + .02]
    bz = sum(p.z for p in bore) / len(bore); by = sum(p.y for p in bore) / len(bore)
    bpy.ops.mesh.primitive_cone_add(vertices=10, radius1=.016, radius2=.003, depth=.055,
                                    location=(muzzle_x - .028, by, bz), rotation=(0, math.pi / 2, 0))
    flash = bpy.context.object
    m = bpy.data.materials.new('flash'); m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']; b.inputs['Emission Color'].default_value = (1, .45, .12, 1)
    b.inputs['Emission Strength'].default_value = 6; b.inputs['Base Color'].default_value = (1, .7, .3, 1)
    flash.data.materials.append(m)
    flash.parent = rig; flash.matrix_parent_inverse = Matrix.Translation(-centre)
    kick = [0, 1, .78, .5, .28, .13, .05, 0]
    for f in range(8):
        aim(10, 22)
        k = kick[f]
        rig.rotation_euler = Euler((0, math.radians(3.2 * k), math.radians(22)))
        rig.location = centre + Vector((.012 * k, 0, 0))
        flash.hide_render = f > 1
        flash.scale = (1, 1, 1) if f == 0 else (.6, .6, .6)
        shot(f'{OUT}/d{f:02d}.png')
print('RENDER done', SET)
