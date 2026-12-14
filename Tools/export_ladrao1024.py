"""Blender 4.5 in background, using the original GLB and its embedded textures."""
import bpy, json, struct, math
from pathlib import Path
src=Path(__file__).resolve().parents[1]/'Assets/Personagens/Modelos/Ladrao1024'
glb=src/'Ladrao1024.glb'
data=glb.read_bytes()
end=20+struct.unpack_from('<I',data,12)[0]
doc=json.loads(data[20:end])
for mat,part in zip(doc['materials'],['Corpo','Cabeca']):
    maps=mat['pbrMetallicRoughness']
    for label,info in [('D',maps['baseColorTexture']),('RM',maps['metallicRoughnessTexture']),('N',mat.get('normalTexture'))]:
        if not info: continue
        view=doc['bufferViews'][doc['images'][doc['textures'][info['index']]['source']]['bufferView']]
        start=end+8+view.get('byteOffset',0)
        (src/f'T_Ladrao_{part}_{label}.png').write_bytes(data[start:start+view['byteLength']])
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(glb))
meshes=[m for m in bpy.context.scene.objects if m.type=='MESH']
assert len(meshes)==2
scale=1.82/(.94210947+.94824022)
for obj in meshes:
    obj.data.materials[0].name='Cabeca' if 'TRELLIS' in obj.name else 'Corpo'
    obj.scale=(scale,)*3
    obj.location.z=.94824022*scale
    obj.rotation_euler.z=-math.pi/2
    obj.select_set(True)
    print(obj.name,obj.dimensions[:],obj.data.materials[0].name)
bpy.context.view_layer.objects.active=meshes[0]
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
bpy.ops.export_scene.fbx(filepath=str(src/'SM_Ladrao1024.fbx'),object_types={'MESH'},use_mesh_modifiers=False,mesh_smooth_type='FACE',bake_anim=False,path_mode='STRIP')
