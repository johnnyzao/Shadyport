import bpy, mathutils, sys, math
from mathutils import Vector, Matrix
OUT=sys.argv[sys.argv.index('--')+1]
arm=[o for o in bpy.data.objects if o.type=='ARMATURE'][0]
mesh=[o for o in bpy.data.objects if o.type=='MESH'][0]
AW=arm.matrix_world; AWi=AW.inverted(); mw=mesh.matrix_world
V=[mw@v.co for v in mesh.data.vertices]
def pca(pts):
    c=sum(pts,Vector())/len(pts)
    C=Matrix(((0,0,0),(0,0,0),(0,0,0)))
    for p in pts:
        d=p-c
        for i in range(3):
            for j in range(3): C[i][j]+=d[i]*d[j]
    # power iteration for top 2 axes
    axes=[]
    for k in range(3):
        v=Vector((0.3,0.5,0.8)) if k else Vector((1,0.2,-1))
        for _ in range(100):
            for a in axes: v-=a*v.dot(a)
            v=C@v; 
            for a in axes: v-=a*v.dot(a)
            v.normalize()
        axes.append(v)
    return c,axes
bpy.context.view_layer.objects.active=arm
bpy.ops.object.mode_set(mode='EDIT')
E=arm.data.edit_bones
def W(b,attr='head'): return AW@getattr(E[b],attr)
def subtree(name):
    out=[E[name]]; out+= [c for c in E[name].children_recursive]; return out
def rigid(b,L):
    n=L@b.matrix; m3=n.to_3x3(); s=m3.col[0].length; ln=b.length*s
    b.matrix=Matrix.Translation(n.translation)@m3.normalized().to_4x4(); b.length=ln
def xf(bones,M):  # M in world space
    L=AWi@M@AW
    for b in bones: rigid(b,L)
def rot_about(p,q): return Matrix.Translation(p)@q.to_matrix().to_4x4()@Matrix.Translation(-p)
report={}
for s,sg in (('l',1),('r',-1)):
    ua,la,hd=f'upperarm_{s}',f'lowerarm_{s}',f'hand_{s}'
    S=W(ua)
    # arm vertices: outside the torso, above the hips
    tip=max([p for p in V if sg*p.x>0.28 and p.z<1.0],key=lambda p:(p-S).length)
    ln=(tip-S).normalized()
    def perp(p):
        d=p-S; return (d-ln*d.dot(ln)).length
    armv=[p for p in V if sg*p.x>0.19 and -0.02<(p-S).dot(ln)<(tip-S).length+0.05 and perp(p)<0.075]
    tip=max(armv,key=lambda p:(p-S).length)
    total=(tip-S).length
    Lua=(W(la)-W(ua)).length; Lla=(W(hd)-W(la)).length; Lh=(W(f'middle_03_{s}','tail')-W(hd)).length
    k=total/(Lua+Lla+Lh)
    def centroid_at(d,w=0.02):
        pts=[p for p in armv if abs((p-S).length-d)<w]
        return sum(pts,Vector())/len(pts), len(pts)
    El,_=centroid_at(Lua*k)
    # wrist: thinnest slice near the expected place
    best=None
    for i in range(-8,9):
        d=(Lua+Lla)*k+i*0.006
        pts=[p for p in armv if abs((p-S).length-d)<0.006]
        if len(pts)<6: continue
        c=sum(pts,Vector())/len(pts); r=sum((p-c).length for p in pts)/len(pts)
        if best is None or r<best[0]: best=(r,c,d)
    Wr=best[1]
    # shoulder: put the upperarm head at the centre of the arm root slice, keep its height
    Sc,_=centroid_at(0.04)
    # 1. upperarm subtree: aim at the elbow
    q=(W(la)-S).rotation_difference(El-S); xf(subtree(ua),rot_about(S,q))
    # stretch/shrink: move the lowerarm subtree to the elbow
    xf(subtree(la),Matrix.Translation(El-W(la)))
    # place upperarm twist bones along the bone
    for t,f in ((f'upperarm_twist_01_{s}',.33),(f'upperarm_twist_02_{s}',.66)):
        xf([E[t]],Matrix.Translation(S.lerp(El,f)-W(t)))
    # 2. lowerarm subtree: aim at the wrist
    q=(W(hd)-El).rotation_difference(Wr-El); xf(subtree(la),rot_about(El,q))
    xf(subtree(hd),Matrix.Translation(Wr-W(hd)))
    for t,f in ((f'lowerarm_twist_01_{s}',.66),(f'lowerarm_twist_02_{s}',.33)):
        xf([E[t]],Matrix.Translation(El.lerp(Wr,f)-W(t)))
    # 3. hand: align with the mesh hand by PCA, then scale to its length
    handv=[p for p in armv if (p-S).length>best[2]+0.01]
    far=sorted(handv,key=lambda p:-(p-Wr).length)[:max(8,len(handv)//25)]
    a0=(sum(far,Vector())/len(far)-Wr).normalized()
    bdir=(W(f'middle_01_{s}')-W(hd)).normalized()
    q=bdir.rotation_difference(a0); xf(subtree(hd),rot_about(Wr,q))
    # relaxed A-pose: palm toward the thigh, thumb forward, so index->pinky runs backwards (+Y)
    wb=(W(f'pinky_01_{s}')-W(f'index_01_{s}')); wb-=a0*wb.dot(a0); wb.normalize()
    wm=Vector((0,1,0)); wm-=a0*wm.dot(a0); wm.normalize()
    ang=wb.angle(wm)
    q=wb.rotation_difference(wm); xf(subtree(hd),rot_about(Wr,q))
    mlen=max((p-Wr).dot(a0) for p in handv)
    blen=(W(f'middle_03_{s}')-Wr).dot(a0)
    sc=0.88*mlen/blen
    xf([b for b in subtree(hd)],Matrix.Translation(Wr)@Matrix.Scale(sc,4)@Matrix.Translation(-Wr))
    best_ang=(ang,)
    # translate the fingers (not the wrist) onto the mesh hand, then match the fingertip reach
    kids=[b for b in subtree(hd) if b.name!=hd and not b.name.startswith('ik_')]
    def tipend(n):
        b=E[n]; p=AW@b.parent.head; h=AW@b.head; return h+(h-p)*0.85
    for it in range(2):
        pts=[]
        for f in ('index','middle','ring','pinky','thumb'):
            ch=[f'{f}_0{i}_{s}' for i in (1,2,3)]
            for n in ch: pts.append(W(n))
            pts.append(tipend(ch[-1]))
        cut=0.3*mlen
        mp=[p for p in handv if (p-Wr).dot(a0)>cut]; bp=[p for p in pts if (p-Wr).dot(a0)>cut]
        delta=sum(mp,Vector())/len(mp)-sum(bp,Vector())/len(bp)
        xf(kids,Matrix.Translation(delta))
        reach=(tipend(f'middle_03_{s}')-Wr).dot(a0)
        k2=0.97*mlen/reach
        xf(kids,Matrix.Translation(Wr)@Matrix.Scale(k2,4)@Matrix.Translation(-Wr))
    report.setdefault('shift',{})[s]=(round(delta.length*100,2),round(k2,3))
    report[s]=dict(total=round(total,3),elbow=tuple(round(x,3) for x in El),wrist=tuple(round(x,3) for x in Wr),hand_len=round(mlen,3),scale=round(sc,3),roll_deg=round(math.degrees(best_ang[0]),1))
bpy.ops.object.mode_set(mode='OBJECT')
print("FIT",report)
bpy.ops.wm.save_as_mainfile(filepath=OUT)
