import bpy, sys, math
from mathutils import Vector, Matrix, kdtree
OUT=sys.argv[sys.argv.index('--')+1]
arm=[o for o in bpy.data.objects if o.type=='ARMATURE'][0]; mesh=[o for o in bpy.data.objects if o.type=='MESH'][0]
AW=arm.matrix_world; AWi=AW.inverted(); mw=mesh.matrix_world
V=[mw@v.co for v in mesh.data.vertices]
kd=kdtree.KDTree(len(V))
for i,p in enumerate(V): kd.insert(p,i)
kd.balance()
FING=('thumb','index','middle','ring','pinky')
bpy.context.view_layer.objects.active=arm; bpy.ops.object.mode_set(mode='EDIT'); E=arm.data.edit_bones
W=lambda n,a='head':AW@getattr(E[n],a)
def rigid(b,L):
    n=L@b.matrix; m3=n.to_3x3(); s=m3.col[0].length; ln=b.length*s
    b.matrix=Matrix.Translation(n.translation)@m3.normalized().to_4x4(); b.length=ln
def move_tree(b,delta):
    L=AWi@Matrix.Translation(delta)@AW
    for x in [b]+list(b.children_recursive): rigid(x,L)
moved=[]
for s in 'lr':
    for f in FING:
        chain=[f'{f}_0{i}_{s}' for i in (1,2,3)]
        if f!='thumb': chain=[f'{f}_metacarpal_{s}']+chain
        oldv={n:(W(chain[i+1])-W(n)) for i,n in enumerate(chain[:-1])}
        for n in chain[1:]:  # keep the metacarpal head in the palm
            b=E[n]
            d=(W(chain[chain.index(n)+1])-W(n)).normalized() if n!=chain[-1] else oldv[chain[-2]].normalized()
            p=W(n)
            for _ in range(4):
                pts=[co for co,i,dist in kd.find_range(p,0.016)]
                if len(pts)<3: break
                c=sum(pts,Vector())/len(pts); off=c-p; off-=d*off.dot(d); p=p+off*0.8
            delta=p-W(n)
            if delta.length>0.03: delta=delta.normalized()*0.03
            move_tree(b,delta); moved.append((n,round(delta.length*100,2)))
        # rigid turn of each bone so its child stays on the same local offset (keeps the UE axis convention)
        q=None
        for i,n in enumerate(chain):
            h=W(n)
            if n in oldv: q=oldv[n].rotation_difference(W(chain[i+1])-h)
            M=Matrix.Translation(h)@q.to_matrix().to_4x4()@Matrix.Translation(-h)
            rigid(E[n],AWi@M@AW)
bpy.ops.object.mode_set(mode='OBJECT')
print("MOVED_CM",moved)
# --- weights for the arms ---
bones=arm.data.bones
def seg(n):
    b=bones[n]; h=AW@b.head_local
    kids=[c for c in b.children if not c.name.startswith('ik_')]
    order={'upperarm':'upperarm_twist_01','upperarm_twist_01':'upperarm_twist_02','upperarm_twist_02':'lowerarm',
           'lowerarm':'lowerarm_twist_02','lowerarm_twist_02':'lowerarm_twist_01','lowerarm_twist_01':'hand','hand':'middle_metacarpal'}
    base=n[:-2]; s=n[-1]
    if base in order: t=AW@bones[order[base]+'_'+s].head_local
    elif kids: t=AW@kids[0].head_local
    else:
        p=AW@b.parent.head_local; t=h+(h-p)*0.85
    return h,t
def dseg(p,a,b):
    ab=b-a; t=max(0,min(1,(p-a).dot(ab)/max(ab.length_squared,1e-9))); return (p-(a+ab*t)).length
gid={g.name:g.index for g in mesh.vertex_groups}
def group(n):
    if n not in gid: gid[n]=mesh.vertex_groups.new(name=n).index
    return mesh.vertex_groups[gid[n]]
total=0
for s,sg in (('l',1),('r',-1)):
    armb=[f'{x}_{s}' for x in ('upperarm','upperarm_twist_01','upperarm_twist_02','lowerarm','lowerarm_twist_02','lowerarm_twist_01')]
    handb=[f'hand_{s}']+[b.name for b in bones[f'hand_{s}'].children_recursive if not b.name.startswith('ik_')]
    segs={n:seg(n) for n in armb+handb}
    S=AW@bones[f'upperarm_{s}'].head_local; Wr=AW@bones[f'hand_{s}'].head_local; El=AW@bones[f'lowerarm_{s}'].head_local
    fa=(Wr-El).normalized(); ln=None
    for i,p in enumerate(V):
        if sg*p.x<0.13: continue
        # distance to the arm polyline decides membership
        da=min(dseg(p,S,El),dseg(p,El,Wr)); dh=min(dseg(p,*segs[n]) for n in handb)
        if min(da,dh)>0.075: continue
        beyond=(p-Wr).dot(fa)>-0.005
        cands=(handb+[f'lowerarm_twist_01_{s}']) if beyond else armb+[f'hand_{s}']
        ws=sorted(((n,1/(dseg(p,*segs[n])+0.006)**4) for n in cands),key=lambda t:-t[1])[:3]
        tot=sum(w for _,w in ws); ws=[(n,w/tot) for n,w in ws]
        # blend into the original weights at the shoulder
        tsh=(p-S).dot((El-S).normalized())
        k=max(0,min(1,(tsh+0.02)/0.08))
        v=mesh.data.vertices[i]
        old=[(mesh.vertex_groups[g.group].name,g.weight) for g in v.groups]
        new={}
        for n,w in old: new[n]=new.get(n,0)+w*(1-k)
        for n,w in ws: new[n]=new.get(n,0)+w*k
        for g in list(v.groups): mesh.vertex_groups[g.group].remove([i])
        top=sorted(new.items(),key=lambda t:-t[1])[:4]; tt=sum(w for _,w in top)
        for n,w in top:
            if w/tt>0.003: group(n).add([i],w/tt,'REPLACE')
        total+=1
print("REWEIGHTED",total)
bpy.ops.wm.save_as_mainfile(filepath=OUT)
