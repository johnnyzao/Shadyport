"""blender -b DrawerChest.blend --python-exit-code 1 -P export_unreal.py. Six meshes, three LODs each: closed, shell, the drawers together and each drawer on its own, front +X in Unreal."""
import bpy, json, math, os
from mathutils import Matrix
D=os.path.dirname(os.path.abspath(__file__)); R=json.load(open(D+'/regions.json')); N=1024; out={}
os.makedirs(D+'/fbx',exist_ok=True)
def region(me,p):
    l=me.uv_layers[0].data; u=sum(l[i].uv.x for i in p.loop_indices)/len(p.loop_indices)*N; v=(1-sum(l[i].uv.y for i in p.loop_indices)/len(p.loop_indices))*N
    return min(R,key=lambda k:max(R[k][0]-u,u-R[k][0]-R[k][2],0)+max(R[k][1]-v,v-R[k][1]-R[k][3],0))
def merged(name,sources,shut):
    vs=[];fs=[];ns=[];us=[]
    for o in sources:
        me=o.data; w=o.matrix_world
        for p in me.polygons:
            c=w@p.center
            # Closed: nobody sees the trays, the runners or the clips behind the fronts.
            if shut and 'Drawer' in o.name.replace('DrawerChest','') and (region(me,p) in ('ply','plyedge','runner') or c.x>-.17): continue
            if shut and 'Body' in o.name and region(me,p)=='runner': continue
            fs.append(range(len(vs),len(vs)+len(p.vertices)))
            for i in p.loop_indices:
                q=w@me.vertices[me.loops[i].vertex_index].co; n=me.corner_normals[i].vector; vs.append((-q.x,-q.y,q.z)); ns.append((-n.x,-n.y,n.z)); us.append(me.uv_layers[0].data[i].uv.copy())
    me=bpy.data.meshes.new(name); me.from_pydata(vs,[],[list(f) for f in fs]); me.materials.append(bpy.data.materials['M_HouseFurniture']); l=me.uv_layers.new(name='UVMap')
    for i,u in enumerate(us): l.data[i].uv=u
    for p in me.polygons: p.use_smooth=True
    me.normals_split_custom_set(ns); o=bpy.data.objects.new(name,me); bpy.context.scene.collection.objects.link(o); return o
bpy.context.scene.unit_settings.scale_length=1
bpy.context.view_layer.update()
for lod in range(3):
    b=bpy.data.objects[f'SM_DrawerChest_Body_LOD{lod}']; d=[bpy.data.objects[f'SM_DrawerChest_Drawer{i}_LOD{lod}'] for i in range(3)]
    for name,src,shut in (('SM_DrawerChest',[b]+d,True),('SM_DrawerChest_Body',[b],False),('SM_DrawerChest_Drawers',d,False),*((f'SM_DrawerChest_Drawer{i}',[d[i]],False) for i in range(3))):
        o=merged(f'{name}_L{lod}x',src,shut); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
        bpy.ops.export_scene.fbx(filepath=f'{D}/fbx/{name}_L{lod}.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='OFF',use_tspace=False,add_leaf_bones=False,bake_anim=False,apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE')
        out[f'{name}_L{lod}']=sum(len(p.vertices)-2 for p in o.data.polygons)
json.dump(out,open(D+'/fbx/triangles.json','w'),indent=1); print('TRIS',out)
