"""ADREX and ORVEX vials for the drinking gesture: 9 cm, origin at the base, Z towards the cap.

    python export_drinks.py                                             # the two labels
    blender -b --factory-startup -P export_drinks.py                    # the three meshes
Sizes come from the approved gesture (ShadyportDrinkSolver.inl): changing them breaks the grip and the lips.
"""
import math
import sys
from pathlib import Path

OUT = Path(__file__).resolve().parent
LABEL = (1.158, 2.0, 5.5)


def labels():
    from PIL import Image, ImageDraw, ImageFont
    for name, ink in (('ADREX', '#7d1230'), ('ORVEX', '#0e5a36')):
        im = Image.new('RGB', (1024, 512), '#e9e6de'); d = ImageDraw.Draw(im)
        for o in (0, 512):
            size = 118
            while (font := ImageFont.truetype('ariblk.ttf', size)).getlength(name) > 400: size -= 2
            d.text((o + 256, 205), name, fill=ink, font=font, anchor='ms')
            for i, w in enumerate((270, 240, 190)): d.rectangle((o + 120, 262 + i * 38, o + 120 + w, 277 + i * 38), fill='#8d8f8e')
            if name == 'ADREX':
                for box in ((30, 34, 94, 52), (30, 34, 48, 98), (418, 460, 482, 478), (464, 414, 482, 478)):
                    d.rectangle((o + box[0], box[1], o + box[2], box[3]), fill=ink)
            else: d.rectangle((o, 418, o + 512, 464), fill=ink)
        im.resize((512, 256), Image.LANCZOS).save(OUT / f'T_Drink_{name}.png')


def meshes():
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True)
    def mesh(name, parts):
        me = bpy.data.meshes.new(name); verts, faces, mats, uvs = [], [], [], []
        for m, (slot, profile, n, rib) in enumerate(parts):
            me.materials.append(bpy.data.materials.get(slot) or bpy.data.materials.new(slot)); base = len(verts)
            for j, (r, z) in enumerate(profile):
                for i in range(n + 1):
                    a = 2 * math.pi * i / n; q = r - (rib if i % 2 and rib and 0 < j < len(profile) - 2 else 0)
                    verts.append((q * math.cos(a) / 100, q * math.sin(a) / 100, z / 100))
            for j in range(len(profile) - 1):
                for i in range(n):
                    a = base + j * (n + 1) + i; b = a + n + 1; lo, hi = profile[j][0], profile[j + 1][0]
                    quad = [(a, i, 0), (a + 1, i + 1, 0), (b + 1, i + 1, 1), (b, i, 1)]
                    if lo < 1e-6: quad.pop(1)
                    elif hi < 1e-6: quad.pop(2)
                    faces.append([x[0] for x in quad]); mats.append(m); uvs += [(x[1] / n, x[2]) for x in quad]
        me.from_pydata(verts, [], faces); me.polygons.foreach_set('material_index', mats)
        layer = me.uv_layers.new(name='UVMap')
        for i, uv in enumerate(uvs): layer.data[i].uv = uv
        me.polygons.foreach_set('use_smooth', [True] * len(faces)); me.validate(); me.update()
        ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob)
        import bmesh
        bm = bmesh.new(); bm.from_mesh(me)
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6); bm.to_mesh(me); bm.free()
        me.set_sharp_from_angle(angle=math.radians(40))
        bpy.ops.object.select_all(action='DESELECT'); ob.select_set(True); bpy.context.view_layer.objects.active = ob
        me.calc_loop_triangles(); print('DRINK', name, 'triangles', len(me.loop_triangles), 'size', [round(x * 100, 3) for x in ob.dimensions])
        bpy.ops.export_scene.fbx(filepath=str(OUT / (name + '.fbx')), use_selection=True, axis_forward='-Y', axis_up='Z', object_types={'MESH'}, mesh_smooth_type='FACE', use_triangles=True, bake_anim=False, path_mode='STRIP')
    mesh('SM_Drink_Vial', [
        ('Glass', [(0, 0), (1.02, 0), (1.15, .16), (1.15, 7), (.92, 7.38), (.88, 7.5), (.88, 8.52), (.84, 8.6), (.74, 8.52)], 20, 0),
        ('Label', [(LABEL[0], LABEL[1]), (LABEL[0], LABEL[2])], 20, 0)])
    mesh('SM_Drink_Liquid', [('Liquid', [(0, .3), (1.0, .3), (1.04, .45), (1.04, 6.95), (.77, 7.42), (.77, 8.4), (0, 8.4)], 16, 0)])
    mesh('SM_Drink_Cap', [('Cap', [(0, 7.62), (1.22, 7.62), (1.22, 8.86), (1.12, 9.0), (0, 9.0)], 40, .06)])


meshes() if 'bpy' in sys.modules or sys.argv[0].lower().endswith(('blender', 'blender.exe')) else labels()
