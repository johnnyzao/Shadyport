"""Breaker · exporta a M4 HD original do Tripo (sem retopologia) para o Unreal, para entrar com Nanite.

Uso (Blender 4.5, em background, caminhos absolutos):
    blender -b <...>/HD/Breaker.blend --python <...>/exportar_unreal_hd.py

O Breaker_HD.blend sai do acabamento_breaker.py corrido sobre o GLB HD descodificado (escala, pivot na palma e
carregador separado, sem tocar na malha nem nas UV). Escreve em Unreal_HD/:
- SM_Breaker.fbx (arma inteira), SM_Breaker_Fixed.fbx (corpo) e SM_Breaker_Piece.fbx (carregador);
- as texturas do Tripo em PNG: T_Breaker_HD_BaseColor, T_Breaker_HD_Normal (OpenGL) e T_Breaker_HD_RM
  (G = roughness, B = metálico).
Mesma transformação que Tools/export_estaleiro.py: 180° em Z e eixos -Y/Z.
"""
import bpy, math, os
from mathutils import Matrix

ROOT = os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else ''
OUT = os.path.join(os.path.dirname(os.path.dirname(bpy.data.filepath)), 'Unreal_HD')
os.makedirs(OUT, exist_ok=True)
body, mag = bpy.data.objects['SM_Breaker_Body'], bpy.data.objects['SM_Breaker_Mag']

# Texturas: identifica cada imagem pela entrada do BSDF a que liga.
mat = body.data.materials[0]
nt = mat.node_tree
bsdf = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
def source(socket):
    if not socket.links: return None
    node = socket.links[0].from_node
    while node.type != 'TEX_IMAGE':
        ins = [i for i in node.inputs if i.links]
        if not ins: return None
        node = ins[0].links[0].from_node
    return node.image
names = {'BaseColor': source(bsdf.inputs['Base Color']), 'Normal': source(bsdf.inputs['Normal']),
         'RM': source(bsdf.inputs['Roughness'])}
for key, img in names.items():
    if img is None: raise RuntimeError('Missing texture ' + key)
    path = os.path.join(OUT, f'T_Breaker_HD_{key}.png')
    img.filepath_raw = path; img.file_format = 'PNG'; img.save()
    print('BREAKER_HD texture', key, img.size[:], img.colorspace_settings.name)

for o in (body, mag):
    o.data.transform(Matrix.Rotation(math.pi, 4, 'Z'))

def fbx(objs, name):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name), use_selection=True, axis_forward='-Y', axis_up='Z',
                             bake_anim=False, mesh_smooth_type='FACE', add_leaf_bones=False, path_mode='STRIP')
fbx([body, mag], 'SM_Breaker.fbx')
fbx([body], 'SM_Breaker_Fixed.fbx')
fbx([mag], 'SM_Breaker_Piece.fbx')
tris = lambda o: sum(len(p.vertices) - 2 for p in o.data.polygons)
print('BREAKER_HD done body', tris(body), 'mag', tris(mag))
