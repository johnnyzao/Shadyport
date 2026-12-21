from pathlib import Path
import bpy as b,json
P=Path(__file__).resolve().parent
states=json.loads((P/'manifest.json').read_text())['states']
b.ops.wm.open_mainfile(filepath=str(P/'Coca.blend'))
assert len(b.context.scene.collection.children)==7
out={}
for name,info in states.items():
    for ext in ['fbx','glb']:
        b.ops.wm.read_factory_settings(use_empty=True)
        (b.ops.import_scene.fbx if ext=='fbx' else b.ops.import_scene.gltf)(filepath=str(P/(name+'.'+ext)))
        objs=[o for o in b.context.scene.objects if o.type=='MESH']
        assert sorted({o.data.materials[0].name for o in objs})==info['slots']
        assert sum(len(f.vertices)-2 for o in objs for f in o.data.polygons)==info['tris']
        faces=[]
        for o in objs:
            k=o.data.materials[0].name[2:]
            if k=='Leaf': assert o.data.uv_layers.active
            for f in o.data.polygons:
                faces.append((k,[list((o.matrix_world@o.data.vertices[i].co)*100) for i in f.vertices]))
        pts=[v for _,vs in faces for v in vs]
        h=max(v[2] for v in pts)
        assert abs(min(v[2] for v in pts))<.001 and abs(h-info['height'])<2,(name,h)
        assert max(v[0]**2+v[1]**2 for v in pts)<28.66**2
        print('PASS',name,ext,info['tris'],round(h,2))
        out[name]=faces
(P/'faces.json').write_text(json.dumps(out))
