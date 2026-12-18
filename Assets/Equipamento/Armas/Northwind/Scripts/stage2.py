import bpy, bmesh, math, mathutils, json
A='C:/Users/guiga/Projects/Shadyport/Assets/Equipamento/Armas/Northwind/'
bpy.ops.wm.open_mainfile(filepath='C:/Users/guiga/Projects/Shadyport/output/northwind-1218/s1.blend')
o=bpy.data.objects['Northwind']; me=o.data
s=0.76/0.82
me.transform(mathutils.Matrix.Scale(s,4))
bpy.context.view_layer.objects.active=o; o.select_set(True)
# cleanup
bm=bmesh.new(); bm.from_mesh(me)
n0=len(bm.verts)
bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=0.00005)
loose=[v for v in bm.verts if not v.link_faces]; bmesh.ops.delete(bm,geom=loose,context='VERTS')
degen=[f for f in bm.faces if f.calc_area()<1e-12]; bmesh.ops.delete(bm,geom=degen,context='FACES')
# islands
bm.faces.ensure_lookup_table(); seen=set(); islands=[]
for f in bm.faces:
    if f in seen: continue
    st=[f]; isl=[]; seen.add(f)
    while st:
        g=st.pop(); isl.append(g)
        for e in g.edges:
            for h in e.link_faces:
                if h not in seen: seen.add(h); st.append(h)
    islands.append(isl)
tiny=[f for isl in islands if len(isl)<4 for f in isl]
bmesh.ops.delete(bm,geom=tiny,context='FACES')
print('CLEAN verts',n0,'->',len(bm.verts),'islands',len(islands),'tiny removed',len(tiny))
bm.to_mesh(me); bm.free()
# decimate
tris=sum(len(p.vertices)-2 for p in me.polygons)
m=o.modifiers.new('dec','DECIMATE'); m.ratio=17000/tris; m.use_collapse_triangulate=True
m.delimit={'SEAM','UV'}
bpy.ops.object.modifier_apply(modifier='dec')
# magazine cut
zc=-0.074*s
bm=bmesh.new(); bm.from_mesh(me)
reg=[f for f in bm.faces if -0.035<f.calc_center_median().x<0.08 and f.calc_center_median().z<-0.04*s]
geom=list({v for f in reg for v in f.verts})+list({e for f in reg for e in f.edges})+reg
res=bmesh.ops.bisect_plane(bm,geom=geom,plane_co=(0,0,zc),plane_no=(0,0,1))
cut=[e for e in res['geom_cut'] if isinstance(e,bmesh.types.BMEdge)]
magf=[f for f in bm.faces if -0.035<f.calc_center_median().x<0.08 and f.calc_center_median().z<zc]
for f in magf: f.select=True
bm.to_mesh(me); bm.free()
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_mode(type='FACE')
bpy.ops.object.mode_set(mode='OBJECT')
for p in me.polygons: p.select=False
bm=bmesh.new(); bm.from_mesh(me)
for f in bm.faces:
    c=f.calc_center_median()
    f.select = (-0.035<c.x<0.08 and c.z<zc-1e-6)
bm.to_mesh(me); bm.free()
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.separate(type='SELECTED'); bpy.ops.object.mode_set(mode='OBJECT')
mag=[ob for ob in bpy.data.objects if ob!=o and ob.type=='MESH'][0]
o.name='Northwind_Body'; mag.name='Northwind_Magazine'
for ob in (o,mag):
    bm=bmesh.new(); bm.from_mesh(ob.data)
    bnd=[e for e in bm.edges if e.is_boundary and all(abs(v.co.z-zc)<0.0015 for v in e.verts)]
    r=bmesh.ops.holes_fill(bm,edges=bnd,sides=0)
    print('FILL',ob.name,len(bnd),len(r['faces']))
    bm.to_mesh(ob.data); bm.free()
# pivot: grip point pre-rotation
P=mathutils.Vector((0.0268*s,0,-0.002*s))
T=mathutils.Matrix.Rotation(math.pi,4,'Z')@mathutils.Matrix.Translation(-P)
for ob in (o,mag): ob.data.transform(T); ob.data.update()
# materials
mat=o.data.materials[0]; mat.name='M_Northwind'
nt=mat.node_tree
for n in nt.nodes:
    if n.type=='TEX_IMAGE':
        nm=n.image.name.lower()
        if 'rough' in nm or 'metal' in nm: f='T_Northwind_MetalRough.png'
        elif 'normal' in nm: f='T_Northwind_Normal.jpg'
        else: f='T_Northwind_BaseColor.jpg'
        img=bpy.data.images.load(A+'Textures/'+f); 
        if f!='T_Northwind_BaseColor.jpg': img.colorspace_settings.name='Non-Color'
        n.image=img
for im in list(bpy.data.images):
    if im.users==0: bpy.data.images.remove(im)
info={}
for ob in (o,mag):
    vs=[v.co for v in ob.data.vertices]
    mn=[min(v[i] for v in vs) for i in range(3)]; mx=[max(v[i] for v in vs) for i in range(3)]
    info[ob.name]={'tris':sum(len(p.vertices)-2 for p in ob.data.polygons),'min':mn,'max':mx}
print('INFO',json.dumps(info))
bpy.ops.file.make_paths_relative() if False else None
bpy.ops.wm.save_as_mainfile(filepath=A+'Northwind.blend',relative_remap=True)
