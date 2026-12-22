"""Convert the Mostruário test snapshots to editable, metric glTF assets with Blender."""
import bpy
import sys
from mathutils import Quaternion
from pathlib import Path
src=Path(sys.argv[sys.argv.index("--")+1])
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root / "Tools"))
sys.dont_write_bytecode=True
from bay import COLORS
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

def finish(name):
    out=root / "Assets/Wardrobe/Models"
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

for i,name in enumerate(("High-Tide","Lighthouse","Workshop"),1):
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
    finish(name)
