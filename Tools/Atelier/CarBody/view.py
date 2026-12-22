"""blender -b --factory-startup -P view.py -- <folder with fvc files> <car> <output folder> 0|1|2|3\n0 three quarters and side, 1 front, rear and above, 2 everything open, 3 close to doors and glass\nPAINT=F2F2F0 in the environment changes the paint, CAMS=\"x,y,z,x,y,z;...\" (metres, eye and target, y mirrored) the cameras"""
import bpy,sys,numpy as np; from mathutils import Vector; sys.dont_write_bytecode=True; sys.path.insert(0,"."); from fvc import read
import os; fl,name,out,st=sys.argv[-4:]; out=os.path.abspath(out);  bpy.ops.wm.read_factory_settings(use_empty=True); s=bpy.context.scene
COL=dict(paint=(.62,.63,.64) if name=='lambo' else (.42,.012,.01),window=(.012,.02,.025),ruby=(.6,.01,.01),amber=(.7,.18,.02),rim=(.2,.2,.21),onyx=(.008,)*3,rubber=(.012,)*3,aluminium=(.5,)*3)
if os.environ.get("PAINT"): COL["paint"]=tuple((int(os.environ["PAINT"][i:i+2],16)/255)**2.2 for i in (0,2,4))
def mat(k):
    if k in bpy.data.materials: return bpy.data.materials[k]
    m=bpy.data.materials.new(k); m.use_nodes=True; b=m.node_tree.nodes["Principled BSDF"]; c=COL.get(k) or tuple((int(k[3+i:5+i],16)/255)**2.2 for i in(0,2,4)); g=k in("paint","window","Bay27384C","Bay151A22","ruby")
    for n,v in (("Base Color",(*c,1)),("Roughness",.3 if k=="paint" else .1 if g else .32 if k in("rim","aluminium") else .5),("Metallic",.35 if k=="paint" else .9 if k in("rim","aluminium") else 0),("Coat Weight",float(g)),("Coat Roughness",.04)): b.inputs[n].default_value=v
    if k=="BayECF6FF": b.inputs["Emission Color"].default_value=(1,1,1,1); b.inputs["Emission Strength"].default_value=1.5
    m.use_backface_culling=True; return m
R={"Front-1":(2,-62),"Front1":(2,62),"Rear-1":(2,-60),"Rear1":(2,60),"Door-1":(1,-50),"Door1":(1,-50),"Hood":(1,48),"Boot":(1,-70)}
for path in (f"{fl}/{name}.fvc",f"{fl}/{name}Bay.fvc"):
    for n,(pv,sec) in read(path).items():
        V=np.vstack([v for _,v in sec]); M=np.concatenate([[i]*(len(v)//3) for i,(_,v) in enumerate(sec)]); T=V.reshape(-1,3,8)[:,[0,2,1]].reshape(-1,8); T=np.vstack([v.reshape(-1,3,8)[:,[0,1,2]].reshape(-1,8) for _,v in sec]); me=bpy.data.meshes.new(n); me.from_pydata((T[:,:3]*[1,-1,1]/100).tolist(),[],np.arange(len(T)).reshape(-1,3).tolist()); [me.materials.append(mat(k)) for k,_ in sec]; me.polygons.foreach_set("material_index",M.astype("i4")); me.polygons.foreach_set("use_smooth",np.ones(len(M),bool)); me.normals_split_custom_set([tuple(x) for x in T[:,3:6]*[1,-1,1]]); o=bpy.data.objects.new(n,me); s.collection.objects.link(o); o.location=Vector(np.array(pv)*[1,-1,1]/100)
        if st=="2" and n in R: ax,d=R[n]; o.rotation_euler[ax]=np.radians(d if ax==2 else -d)
g=bpy.data.meshes.new("g"); g.from_pydata([(-30,-30,0),(30,-30,0),(30,30,0),(-30,30,0)],[],[(0,1,2,3)]); m=bpy.data.materials.new("gr"); m.use_nodes=True; b=m.node_tree.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value=(.25,.25,.26,1); b.inputs["Roughness"].default_value=.8; g.materials.append(m); s.collection.objects.link(bpy.data.objects.new("g",g))
w=bpy.data.worlds.new("w"); s.world=w; w.use_nodes=True; w.node_tree.nodes["Background"].inputs[0].default_value=(.42,.5,.6,1); w.node_tree.nodes["Background"].inputs[1].default_value=.7
for loc,size,e in (((0,0,6),(9,.9),500),((0,-7,3.2),(9,.8),380),((0,7,3.2),(9,.8),380),((8,0,3.5),(.8,5),300),((-8,0,3.5),(.8,5),300)):
    l=bpy.data.lights.new("a","AREA"); l.shape="RECTANGLE"; l.size,l.size_y=size; l.energy=e; o=bpy.data.objects.new("a",l); o.location=loc; o.rotation_euler=(0,0,0) if loc[0]==loc[1]==0 else (Vector((0,0,.7))-Vector(loc)).to_track_quat("-Z","X" if loc[1]==0 else "Y").to_euler(); s.collection.objects.link(o)
s.render.engine="BLENDER_EEVEE_NEXT"; s.eevee.taa_render_samples=16; s.eevee.use_raytracing=True; s.view_settings.view_transform="AgX"; s.render.resolution_x=1000; s.render.resolution_y=560
cam=bpy.data.objects.new("c",bpy.data.cameras.new("c")); s.collection.objects.link(cam); s.camera=cam; cam.data.lens=60
W={"0":[((6.2,-5.6,1.5),(.1,0,.7)),((-6.4,-5.2,1.9),(-.1,0,.72)),((0,-9.3,.6),(0,0,.78))],"1":[((9,0,.7),(0,0,.75)),((-9,0,.9),(0,0,.8)),((5.2,-2.6,4.6),(.3,0,.8))],"3":[((1.2,-5.,2.6),(.6,0,1.25)),((-1.0,-5.6,1.9),(-1.0,0,1.15)),((-3.2,-5.,1.9),(-2.0,-.6,.6)),((1.6,-5.,2.1),(1.2,-.8,.8))],"2":[((6.2,-6.4,2.6),(0,0,.8)),((-6.4,-5.6,2.4),(0,0,.8)),((3.6,-3.4,1.2),(1.75,-.55,.7))]}[st]
if os.environ.get("CAMS"): W=[(c[:3],c[3:]) for c in ([float(x) for x in q.split(",")] for q in os.environ["CAMS"].split(";"))]
for i,(p,a) in enumerate(W): cam.location=p; cam.rotation_euler=(Vector(a)-Vector(p)).to_track_quat("-Z","Y").to_euler(); s.render.filepath=f"{out}/c{st}{i}.png"; bpy.ops.render.render(write_still=True)
