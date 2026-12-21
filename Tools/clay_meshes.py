"""Blender 4.5 in background mode. Unit meshes, pivots centred, no textures."""
from pathlib import Path
import bpy

out=Path(__file__).resolve().parents[1]/"Assets/Environments/Foz/Models/Clay"
out.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
for name,width,steps in (("Lip",.045,1),("Bevel",.07,3),("Soap",.22,4),("Pebble",0,0),("Reed",0,0)):
    if width:
        bpy.ops.mesh.primitive_cube_add(size=1)
        ob=bpy.context.object
        edge=ob.modifiers.new("Round","BEVEL")
        edge.width=width
        edge.segments=steps
        edge.harden_normals=True
        bpy.ops.object.modifier_apply(modifier=edge.name)
    elif name=="Reed":
        bpy.ops.mesh.primitive_cylinder_add(vertices=12,radius=.5,depth=1)
    else:
        bpy.ops.mesh.primitive_uv_sphere_add(segments=12,ring_count=8,radius=.5)
    ob=bpy.context.object
    ob.name="SM_"+name
    for face in ob.data.polygons:
        face.use_smooth=name!="Reed" or len(face.vertices)==4
    if width:
        normal=ob.modifiers.new("Planar faces","WEIGHTED_NORMAL")
        normal.keep_sharp=True
        normal.weight=80
        bpy.ops.object.modifier_apply(modifier=normal.name)
    bpy.ops.export_scene.fbx(filepath=str(out/(ob.name+".fbx")),use_selection=True,add_leaf_bones=False,
        use_mesh_modifiers=True,axis_forward="-Y",axis_up="Z",bake_anim=False,mesh_smooth_type="FACE")
    bpy.ops.object.delete()
