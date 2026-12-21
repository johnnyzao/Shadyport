import bpy, bmesh, numpy as np
from pathlib import Path
from mathutils import Vector
D = Path(__file__).resolve().parent
OUT = D.parents[2] / 'output/cash-hd'
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(D/'Cash.glb'))
OUT.mkdir(parents=True, exist_ok=True)
o, = [x for x in bpy.context.scene.objects if x.type=='MESH']
o.name = o.data.name = 'SM_CashStack'
o.dimensions = (.15,.07,.018)
bpy.context.view_layer.objects.active = o
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
bm = bmesh.new()
bm.from_mesh(o.data)
bmesh.ops.remove_doubles(bm, verts=list(bm.verts), dist=1e-6)
print('Topology',len(bm.faces),sum(not e.is_manifold for e in bm.edges),bm.calc_volume(signed=True))
bm.to_mesh(o.data)
bm.free()
mat = o.active_material
mat.name = 'M_CashStack'
for node in mat.node_tree.nodes:
    if node.type != 'TEX_IMAGE': continue
    img = node.image
    name = next(k for k in ('BaseColor','Normal','RM') if k.lower() in img.name.lower())
    print(name,img.size[:])
    img.scale(2048,2048)
    if name == 'RM':
        pixels = np.empty(len(img.pixels),np.float32)
        img.pixels.foreach_get(pixels)
        pixels[1::4] = .64 + .32*pixels[1::4]
        pixels[2::4] = 0
        img.pixels.foreach_set(pixels)
    img.filepath_raw = str(D/f'T_CashStack_{name}.png')
    img.file_format = 'PNG'
    img.save()
    if img.packed_file:
        img.unpack(method="REMOVE")
    img.filepath = str(D/f"T_CashStack_{name}.png")
    img.reload()
    img.pack()
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.wm.save_as_mainfile(filepath=str(D/'CashStack.blend'),compress=True)
fbx = str(D/'SM_CashStack.fbx')
bpy.ops.export_scene.fbx(filepath=fbx,object_types={'MESH'},axis_forward='-Y',axis_up='Z',
                         bake_anim=False,mesh_smooth_type='FACE',path_mode='STRIP')
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=fbx)
mesh, = [x for x in bpy.context.scene.objects if x.type=='MESH']
print('FBX',mesh.dimensions[:],len(mesh.data.loop_triangles))
bpy.ops.wm.open_mainfile(filepath=str(D/'CashStack.blend'))
scene = bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=2
scene.render.resolution_x=352
scene.render.resolution_y=210
scene.render.resolution_percentage=100
scene.world=bpy.data.worlds.new('Studio')
scene.world.color=(.5,.5,.5)
bpy.ops.object.camera_add()
cam=scene.camera=bpy.context.object
cam.data.type='ORTHO'
cam.data.ortho_scale=.19
cam.data.clip_start=.001
for i,v in enumerate([(0,0,1),(0,0,-1),(0,1,0),(0,-1,0),(1,0,0),(-1,0,0),(1,-2,2),(-1,2,2)]):
    cam.location=Vector(v)+Vector((0,0,.009))
    cam.rotation_euler=(-Vector(v)).to_track_quat('-Z','Y').to_euler()
    scene.render.filepath=str(OUT/f'{i}.png')
    bpy.ops.render.render(write_still=True)


