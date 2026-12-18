import bpy, sys
from mathutils import Vector, Matrix
OUT=sys.argv[sys.argv.index('--')+1]
a=[o for o in bpy.data.objects if o.type=='ARMATURE'][0]; m=[o for o in bpy.data.objects if o.type=='MESH'][0]
mw=m.matrix_world; gn={g.index:g.name for g in m.vertex_groups}; gid={v:k for k,v in gn.items()}
V=[mw@v.co for v in m.data.vertices]
# ---- 1. face: rigid to the head above the jaw line ----
front=[p for p in V if abs(p.x)<0.03 and p.y<-0.085 and 1.38<p.z<1.6]
zc=min(p.z for p in front)   # bottom of the chin
F=Vector((0,-0.10,zc-0.006)); Bk=Vector((0,0.075,1.505))
d=(Bk-F).normalized(); n=Vector((1,0,0)).cross(d).normalized()
if n.z<0: n=-n
head=m.vertex_groups['head']; changed=0
for i,p in enumerate(V):
    if abs(p.x)>0.14 or p.z<1.36: continue
    s=(p-F).dot(n)
    if s<-0.02: continue
    k=1.0 if s>0.008 else (s+0.02)/0.028
    v=m.data.vertices[i]; old={gn[g.group]:g.weight for g in v.groups}
    new={nm:w*(1-k) for nm,w in old.items()}; new['head']=new.get('head',0)+k
    for g in list(v.groups): m.vertex_groups[g.group].remove([i])
    top=sorted(new.items(),key=lambda t:-t[1])[:4]; tt=sum(w for _,w in top)
    for nm,w in top:
        if w/tt>0.003: m.vertex_groups[nm].add([i],w/tt,'REPLACE')
    changed+=1
print("FACE chin_z",round(zc,3),"verts",changed)
# ---- 2. fingers: rest = MM_Idle frame 0, so the idle leaves the modelled hand as it is ----
b4=set(bpy.data.objects)
bpy.ops.import_scene.fbx(filepath='C:/Users/guiga/Projects/Shadyport/output/tripo-pesos-1218/MM_Idle.fbx')
manny=[o for o in bpy.data.objects if o not in b4 and o.type=='ARMATURE'][0]
bpy.context.scene.frame_set(int(manny.animation_data.action.frame_range[0]))
bpy.context.view_layer.update()
pw=lambda o,pb:o.matrix_world@pb.matrix
L={}
for pb in manny.pose.bones:
    if pb.parent: L[pb.name]=((pw(manny,pb.parent).inverted()@pw(manny,pb)).to_quaternion())
for o in [o for o in bpy.data.objects if o not in b4]: bpy.data.objects.remove(o)
bpy.context.view_layer.objects.active=a; bpy.ops.object.mode_set(mode='EDIT'); E=a.data.edit_bones
FING=('thumb','index','middle','ring','pinky'); done=[]
for s in 'lr':
    for f in FING:
        chain=([f'{f}_metacarpal_{s}'] if f!='thumb' else [])+[f'{f}_0{i}_{s}' for i in (1,2,3)]
        for nm in chain:
            b=E[nm]; ln=b.length; h=b.head.copy()
            prot=b.parent.matrix.to_3x3().normalized()
            rot=prot@L[nm].to_matrix()
            b.matrix=Matrix.Translation(h)@rot.to_4x4(); b.length=ln
            done.append(nm)
bpy.ops.object.mode_set(mode='OBJECT')
print("FINGERS",len(done))
bpy.ops.wm.save_as_mainfile(filepath=OUT)
