"""Run from Blender in background. The FBX files share the local frames of the baked clip."""
import bpy
import json
from pathlib import Path
from mathutils import Matrix

HERE = Path(__file__).resolve().parent
bpy.ops.wm.open_mainfile(filepath=str(HERE/'medkit.blend'))
scene = bpy.context.scene
objects = scene.objects
graph = bpy.context.evaluated_depsgraph_get()
parts = {}
palette = {}
for key, root, excluded in [('Kit','Kit','Lid'), ('Lid','Lid',None),
                            ('Gauze','Compress','Wrapper'), ('Wrapper','Wrapper',None)]:
    frame = objects[root].matrix_world.inverted()
    reflect = -1 if key in ('Kit','Lid') else 1
    # In Unreal, Blender +Y becomes -Y. The preview mirrors the case only.
    axis = Matrix.Diagonal((reflect,1,1,1))
    world = Matrix.Diagonal((reflect,-1,1,1))
    bpy.ops.object.select_all(action='DESELECT')
    meshes = []
    points = []
    for obj in objects[root].children_recursive:
        if obj.type != 'MESH' or (excluded and obj in objects[excluded].children_recursive):
            continue
        ev = obj.evaluated_get(graph)
        geo = bpy.data.meshes.new_from_object(ev)
        local = frame @ ev.matrix_world
        points.extend(world @ local @ v.co for v in geo.vertices)
        geo.transform(axis @ local)
        if axis.determinant()<0:
            geo.flip_normals()
        o = bpy.data.objects.new('Export',geo)
        scene.collection.objects.link(o)
        o.select_set(True)
        meshes.append(o)
        for mat in geo.materials:
            node = mat.node_tree.nodes.get('Principled BSDF')
            palette[mat.name] = [*node.inputs['Base Color'].default_value[:3],node.inputs['Roughness'].default_value]
    bpy.context.view_layer.objects.active = meshes[0]
    if len(meshes)>1:
        bpy.ops.object.join()
    merged = meshes[0]
    name = 'SM_MedicKit_'+key
    merged.name = name
    parts[name] = dict(bounds=[[round(fn(p[i] for p in points)*100,4) for i in range(3)] for fn in (min,max)],
                       materials=[m.name for m in merged.data.materials],
                       triangles=sum(len(p.vertices)-2 for p in merged.data.polygons))
    bpy.ops.export_scene.fbx(filepath=str(HERE/(name+'.fbx')),use_selection=True,
                             axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE',
                             add_leaf_bones=False,path_mode='STRIP')
    bpy.data.objects.remove(merged,do_unlink=True)
(HERE/'manifest.json').write_text(json.dumps(dict(parts=parts,palette=palette),indent=2))
