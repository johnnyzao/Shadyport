import bpy, math, mathutils
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath='low.glb')
o=[o for o in bpy.data.objects if o.type=='MESH'][0]
bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
o.parent=None
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
o.data.transform(mathutils.Matrix.Rotation(-math.pi/2,4,'Z'))
xs=[v.co.x for v in o.data.vertices]; L=max(xs)-min(xs)
o.data.transform(mathutils.Matrix.Scale(0.82/L,4))
mn=mathutils.Vector([min(v.co[i] for v in o.data.vertices) for i in range(3)])
mx=mathutils.Vector([max(v.co[i] for v in o.data.vertices) for i in range(3)])
o.data.transform(mathutils.Matrix.Translation(-(mn+mx)/2))
print('DIM',mx-mn, 'tris',sum(len(p.vertices)-2 for p in o.data.polygons))
for ob in list(bpy.data.objects):
    if ob!=o: bpy.data.objects.remove(ob)
o.name='Northwind'
bpy.ops.wm.save_as_mainfile(filepath='C:/Users/guiga/Projects/Shadyport/output/northwind-1218/s1.blend')
