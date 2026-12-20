"""KA47 · exporta do KA47.blend os ficheiros que o import_KA47.py leva para o Unreal.

Uso (Blender 4.5, em background):
    blender -b Assets/Equipamento/Armas/KA47/KA47.blend --python Assets/Equipamento/Armas/KA47/exportar_unreal.py

- Unreal/SM_KA47.fbx: a arma inteira (corpo, alavanca e carregador).
- Unreal/SM_KA47_Fixed.fbx (corpo e alavanca) e Unreal/SM_KA47_Piece.fbx (carregador): o mesmo pivot, para a recarga.
- Unreal/T_KA47_BaseColor.png, T_KA47_Normal.png (OpenGL) e T_KA47_RM.png (G = roughness, B = metálico), como na MK4A.
O pivot é o do KA47.blend (eixo do punho), com o cano em +X e a direita em −Y no Blender: no Unreal, o cano fica em +X e a
direita em +Y. A KA47 já tem o cano em +X no Blender, por isso não leva os 180° em Z do export_estaleiro.py (que serve
para modelos com o cano em −X). Todas as malhas ficam com os materiais pela mesma ordem (M_KA47, M_KA47_SteelDark), porque
a recarga copia os materiais da arma inteira por índice de slot.
"""
import os, bpy
import numpy as np

HERE = os.path.dirname(bpy.data.filepath)
OUT = os.path.join(HERE, 'Unreal')
os.makedirs(OUT, exist_ok=True)
ORDER = ['M_KA47', 'M_KA47_SteelDark']
names = {'KA47_Body': None, 'KA47_ChargingHandle': None, 'KA47_Mag': None}
for o in bpy.data.objects:
    if o.type == 'MESH' and o.name in names: names[o.name] = o
assert all(names.values()), names

def baked(src):
    """Cópia da malha com a transformação do mundo aplicada e os materiais na ordem fixa."""
    me = src.data.copy()
    me.transform(src.matrix_world)
    remap = [ORDER.index(m.name) if m and m.name in ORDER else 0 for m in me.materials]
    me.materials.clear()
    for n in ORDER: me.materials.append(bpy.data.materials[n])
    for p in me.polygons: p.material_index = remap[p.material_index] if p.material_index < len(remap) else 0
    ob = bpy.data.objects.new(src.name + '_UE', me)
    bpy.context.scene.collection.objects.link(ob)
    return ob

parts = {k: baked(v) for k, v in names.items()}

def fbx(objs, name):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name), use_selection=True, axis_forward='-Y', axis_up='Z',
                             apply_scale_options='FBX_SCALE_ALL', bake_anim=False, mesh_smooth_type='FACE',
                             add_leaf_bones=False, path_mode='STRIP')
    tris = sum(len(p.vertices) - 2 for o in objs for p in o.data.polygons)
    print('KA47_EXPORT', name, 'triângulos', tris)

fbx(list(parts.values()), 'SM_KA47.fbx')
fbx([parts['KA47_Body'], parts['KA47_ChargingHandle']], 'SM_KA47_Fixed.fbx')
fbx([parts['KA47_Mag']], 'SM_KA47_Piece.fbx')

# Texturas: cor e normal copiadas; roughness e metálico juntos num RM (R = 1), como a MK4A. Só com o bpy (sem PIL).
import shutil  # noqa: E402
TEX = os.path.join(HERE, 'Textures')
for n in ('T_KA47_BaseColor.png', 'T_KA47_Normal.png'): shutil.copyfile(os.path.join(TEX, n), os.path.join(OUT, n))
def grey(n):
    img = bpy.data.images.load(os.path.join(TEX, n)); img.colorspace_settings.name = 'Non-Color'
    px = np.empty(img.size[0] * img.size[1] * 4, np.float32); img.pixels.foreach_get(px)
    return img.size[:], px.reshape(-1, 4)[:, 0]
size, rough = grey('T_KA47_Roughness.png')
_, metal = grey('T_KA47_Metallic.png')
rm = bpy.data.images.new('T_KA47_RM', size[0], size[1], alpha=False, float_buffer=False, is_data=True)
rm.pixels.foreach_set(np.stack([np.ones_like(rough), rough, metal, np.ones_like(rough)], 1).ravel())
rm.filepath_raw = os.path.join(OUT, 'T_KA47_RM.png'); rm.file_format = 'PNG'; rm.save()
print('KA47_EXPORT texturas', sorted(f for f in os.listdir(OUT) if f.endswith('.png')),
      'roughness média %.3f metálico médio %.3f' % (rough.mean(), metal.mean()))
print('KA47_EXPORT done')
