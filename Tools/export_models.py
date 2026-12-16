"""Convert the Mostruário test snapshots to editable, metric glTF assets with Blender."""
import bpy
import sys
import struct
from mathutils import Quaternion
from pathlib import Path
src=Path(sys.argv[sys.argv.index("--")+1])
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root / "Tools"))
sys.dont_write_bytecode=True
from baia import COLORS
bpy.ops.wm.read_factory_settings(use_empty=True)
mats={}

def material(name):
    if name not in mats:
        m=bpy.data.materials.new(name)
        m.use_nodes=True
        bs=m.node_tree.nodes.get("Principled BSDF")
        rgb=tuple((v/255.)**2.2 for v in bytes.fromhex(COLORS[name]))+(1.,)
        bs.inputs["Base Color"].default_value=rgb
        bs.inputs["Roughness"].default_value={"pane":.12,"rubber":.8}.get(name,.32)
        bs.inputs["Metallic"].default_value=.75 if name=="steel" else .18
        if name in ("light","cyan"):
            bs.inputs["Emission Color"].default_value=rgb
            bs.inputs["Emission Strength"].default_value=2.
        mats[name]=m
    return mats[name]

def finish(folder,name):
    out=root / {"Garagem": "Assets/Veiculos/Modelos/Garagem",
                "Guarda-roupa": "Assets/Vestuario/Modelos"}[folder]
    out.mkdir(parents=True,exist_ok=True)
    path=out / (name+".glb")
    bpy.ops.export_scene.gltf(filepath=str(path),export_format="GLB",export_animations=False)
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete()
    bpy.ops.import_scene.gltf(filepath=str(path))
    assert any(ob.type=="MESH" for ob in bpy.context.scene.objects),path
    print("SHADYPORT_GLB",path.stem,len(bpy.context.scene.objects),path.stat().st_size)
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete()

for i,name in enumerate(("Faisca","Vertice","Cabra-Montez","Estiva","Linha-de-Agua","Alisio","Quebra-Mar")):
    data=(src / f"Fleet{i}.bin").read_bytes()
    pos=0
    vertices=[]
    normals=[]
    surfaces=[]
    faces=[]
    groups=[]
    lookup={}
    while pos<len(data):
        length=struct.unpack_from("<i",data,pos)[0]
        pos+=4
        assert 1<length<20
        surfaces.append(data[pos:pos+length-1].decode("ascii"))
        pos+=length
        count=struct.unpack_from("<i",data,pos)[0]
        pos+=4
        assert 0<count<100000
        for tri in range(count):
            face=[]
            for j in range(3):
                x,y,z,nx,ny,nz=struct.unpack_from("<6f",data,pos)
                pos+=24
                pt=(x*.01,-y*.01,z*.01)
                if pt not in lookup:
                    lookup[pt]=len(vertices)
                    vertices.append(pt)
                face.append(lookup[pt])
                normals.append((nx,-ny,nz))
            faces.append(face)
            groups.append(len(surfaces)-1)
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(vertices,[],faces)
    mesh.update()
    assert len(mesh.polygons)>400
    for c in surfaces: mesh.materials.append(material(c))
    for p,g in zip(mesh.polygons,groups):
        p.material_index=g
        p.use_smooth=True
    mesh.normals_split_custom_set(normals)
    ob=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(ob)
    finish("Garagem",name)

for i,name in enumerate(("Mare-Alta","Farol","Oficina"),1):
    for line in (src / f"Look{i}.txt").read_text().splitlines():
        shape,color,*params=line.split()
        x,y,z,w,a,b,c,sx,sy,sz=map(float,params)
        if shape=="Cube":
            bpy.ops.mesh.primitive_cube_add(size=1)
        elif shape=="Cylinder":
            bpy.ops.mesh.primitive_cylinder_add(vertices=24,radius=.5,depth=1)
        elif shape=="Sphere":
            bpy.ops.mesh.primitive_uv_sphere_add(segments=24,ring_count=14,radius=.5)
            bpy.ops.object.shade_smooth()
        else: raise ValueError(shape)
        obj=bpy.context.object
        obj.data.materials.append(material(color))
        obj.name=name+"_"+color
        obj.location=(x*.01,-y*.01,z*.01)
        obj.rotation_mode="QUATERNION"
        obj.rotation_quaternion=Quaternion((w,-a,b,-c))
        obj.scale=(sx,sy,sz)
    assert len(bpy.context.scene.objects)>10
    finish("Guarda-roupa",name)
