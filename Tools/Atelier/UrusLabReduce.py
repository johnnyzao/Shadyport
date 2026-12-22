"""Reduce the approved textured Auroch study without changing its atlas or source."""
from pathlib import Path
import bpy, json, struct, numpy as np
root=Path(__file__).resolve().parents[2]
src=root/'Assets/Vehicles/UrusLab/revision.glb'
out=root/'output/urus-lab/Art'
out.mkdir(parents=True,exist_ok=True)
with src.open('rb') as f:
    f.seek(12)
    header=json.loads(f.read(struct.unpack('<II',f.read(8))[0]))
    f.read(8)
    base=f.tell()
    mat=header['materials'][0]
    pbr=mat['pbrMetallicRoughness']
    for name,key in [('BaseColor',pbr['baseColorTexture']),('ORM',pbr['metallicRoughnessTexture']),('Normal',mat['normalTexture'])]:
        image=header['images'][header['textures'][key['index']]['source']]
        view=header['bufferViews'][image['bufferView']]
        assert image['mimeType']=='image/png'
        f.seek(base+view.get('byteOffset',0))
        image_bytes=f.read(view['byteLength'])
        target=out/(name+'.png')
        if not target.exists() or target.read_bytes()!=image_bytes:
            target.write_bytes(image_bytes)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(src),import_shading='SMOOTH')
o=bpy.context.object
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.mesh.remove_doubles(threshold=0.000002)
bpy.ops.object.mode_set(mode='OBJECT')
for lod,count in enumerate((36600,16700,7500)):
    d=o.modifiers.new('Reduction','DECIMATE')
    d.ratio=count/len(o.data.polygons)
    bpy.ops.object.modifier_apply(modifier=d.name)
    m=o.data
    v=np.empty(len(m.vertices)*3,'f')
    m.vertices.foreach_get("co",v)
    f=np.empty(len(m.loops),"i")
    m.loops.foreach_get("vertex_index",f)
    uv=np.empty(len(m.loops)*2,'f')
    m.uv_layers.active.data.foreach_get('uv',uv)
    uv=uv.reshape(-1,2)
    uv[:,1]=1-uv[:,1]
    normal=np.empty(len(m.loops)*3,'f')
    m.corner_normals.foreach_get("vector",normal)
    def axes(a):
        return a.reshape(-1,3)[:,[1,0,2]]*[-1.,-1.,1.]
    x=axes(v)
    n=axes(normal)
    assert len(m.polygons)*3==len(f)
    np.savez(out/f'geometry{lod}.npz',positions=x,faces=f.reshape(-1,3),normals=n.reshape(-1,3,3),uv=uv.reshape(-1,3,2))
    print(lod,len(f)//3,len(m.vertices),x.min(0),x.max(0))

