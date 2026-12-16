"""Bind the approved GLB to the reference pose exported by Tools/export_pessoas_rigs.py."""
import bpy,bmesh,numpy as np,sys
from pathlib import Path
from mathutils import Vector
root=Path(__file__).resolve().parents[1]
src=root/'Assets/Personagens/Modelos/Ladrao1024'
base=Path(sys.argv[-1]).resolve() if '--' in sys.argv else root/'.artifacts/human-shadyport/Manny.fbx'
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=str(base),use_anim=False)
rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
mw=rig.matrix_world.copy()
rig.parent=None
rig.matrix_world=mw
for o in list(bpy.context.scene.objects):
    if o!=rig:bpy.data.objects.remove(o,do_unlink=True)
bones={b.name:np.array(mw@b.head_local)*100 for b in rig.data.bones}
bpy.ops.import_scene.gltf(filepath=str(src/'Ladrao1024.glb'))
parts=[o for o in bpy.context.scene.objects if o.type=='MESH']
def smooth(v):
    x=np.clip(v,0.,1.)
    return x*x*(3-2*x)
def source(v):
    x,y,z=v
    return (x*96.28-.6,y*96.28+9.4,z*96.28+91.3)
def open_underarm(bm, side, arm):
    """Trace one open slit on the scan, from the front to the back of the axilla."""
    import heapq
    from mathutils.kdtree import KDTree
    # Landmarks in cm on the valleys between the two lobes of the Rodin scan.
    # The bag and zip pull sit very close to the right sleeve.
    if side < 0:
        guide = [(16,-4,128),(16,-2,121),(17,0,111),(18,-2,104),(19.2,-4,98),
                 (19.1,-3,94),(18.4,-1,93.1),(18,1,93.3),(18,4,97),(18,6,104),
                 (16,8,111),(15,8,119),(15,10,128)]
    else:
        guide = [(17,-5,128),(17,-1,120),(19,0,110),(19,-2,103),(19,-4,98),
                 (17.5,-1,95),(17,2,94),(18,5,98),(19,5,106),
                 (17,7,112),(16,9,119),(16,10,128)]
    tree = KDTree(32 * (len(guide)-1))
    for k,(a,b) in enumerate(zip(guide,guide[1:])):
        for j in range(32):
            tree.insert(Vector(a).lerp(Vector(b),j/32),32*k+j)
    tree.balance()
    points = {}
    for v in bm.verts:
        x,y,z = source(v.co)
        if 11 < side*x < 24 and -11 < y < 14 and 89 < z < 131:
            points[v] = Vector((side*x,y,z))
    start,end = [min(points,key=lambda v:(points[v]-Vector(p)).length) for p in (guide[0],guide[-1])]
    cost = {v:1+3*tree.find(p)[2]**2 for v,p in points.items()}
    distance = {start:0}
    queue = [(0,start.index,start)]
    parent = {}
    while queue:
        d,_,v = heapq.heappop(queue)
        if v == end: break
        if d > distance[v]: continue
        for e in v.link_edges:
            w = e.other_vert(v)
            if w not in points or not e.is_manifold: continue
            step = (points[w]-points[v]).length * (cost[v]+cost[w])
            if d+step < distance.get(w,float('inf')):
                distance[w],parent[w] = d+step,v
                heapq.heappush(queue,(d+step,w.index,w))
    path = [end]
    while path[-1]!=start: path.append(parent[path[-1]])
    path.reverse()
    assert min(points[v].z for v in path)<96
    tag = bm.verts.layers.int['path'+str(side)]
    for k,v in enumerate(path): v[tag]=k+1
    edges = [bm.edges.get((a,b)) for a,b in zip(path,path[1:])]
    bmesh.ops.split_edges(bm,edges=edges)
    rims = [[start],[start]]
    for k in range(1,len(path)):
        if k==1:
            neighbours = [e.other_vert(start) for e in start.link_edges
                          if e.is_boundary and e.other_vert(start)[tag]==2]
            assert len(neighbours)==2
            for rim,n in zip(rims,neighbours): rim.append(n)
        else:
            for rim in rims:
                v = rim[-1]
                rim.append(next(e.other_vert(v) for e in v.link_edges
                                if e.is_boundary and e.other_vert(v)[tag]==k+1))
    # Flood from the wrist. The slit prevents any transfer across the fused cloth.
    seed = min(bm.verts,key=lambda v:(Vector(source(v.co))-Vector((side*23,-6,90))).length)
    found = {seed}
    stack = [seed]
    while stack:
        v = stack.pop()
        assert side*source(v.co)[0]>11, "Sleeve is still fused to the torso"
        for e in v.link_edges:
            w = e.other_vert(v)
            if w in found or source(w.co)[2]>=125: continue
            found.add(w)
            stack.append(w)
    print('SLEEVE',side,len(path),len(found),[len(found.intersection(r)) for r in rims])
    assert 500 < len(found) < 15000
    for v in found: v[arm]=1
    rims.sort(key=lambda r:len(found.intersection(r)))
    assert not found.intersection(rims[0])
    return rims

def stitch(bm, rims, side, arm):
    """Build two connected panels, with a shared row under the shoulder."""
    from math import sin,pi
    uv = bm.loops.layers.uv.active
    seam = set()
    top = []
    panels = []
    for sleeve,rim in enumerate(rims):
        xyz = np.array([source(v.co) for v in rim])
        tip = np.argmin(xyz[:,2]+.16*abs(xyz[:,1]-1))
        chains = [rim[:tip+1],rim[tip:][::-1]]
        # Parametrise each lip by arc length. The two sides needn't have equal counts.
        def lengths(chain):
            s = np.cumsum([0]+[(a.co-b.co).length for a,b in zip(chain,chain[1:])])
            return s/s[-1]
        params = [lengths(c) for c in chains]
        def sample(c,s,t):
            j = min(len(c)-2,np.searchsorted(s,t,side='right')-1)
            return c[j].co.lerp(c[j+1].co,(t-s[j])/(s[j+1]-s[j]))
        chart = {}
        def join(a,b):
            i=j=0
            while i<len(a)-1 or j<len(b)-1:
                if j==len(b)-1 or (i<len(a)-1 and chart[a[i+1]][1]<=chart[b[j+1]][1]):
                    tri = (a[i],b[j],a[i+1])
                    i+=1
                else:
                    tri = (a[i],b[j],b[j+1])
                    j+=1
                if len(set(tri))<3: continue
                f=bm.faces.new(tri)
                panels.append(f)
                # Reuse the jacket's uninterrupted yellow fabric in all three maps.
                for loop in f.loops:
                    u,t=chart[loop.vert]
                    loop[uv].uv=((254+52*u+10*sleeve)/768,1-(155+96*t)/768)
        cols = [chains[0]]
        for k in range(1,10):
            u=k/10
            col=[]
            for j in range(43):
                t=j/43
                p,q=[sample(c,s,t) for c,s in zip(chains,params)]
                co=p.lerp(q,u)
                # Round the inner sleeve and side seam, tapering into the cuff.
                bulge = (-1.9 if sleeve else 1.15)+.25*sin(23*t+u*3)+.14*sin(42*t-4*u)
                co.x+=side*bulge*sin(pi*u)*min(1,t*6,(1-t)*7)/96.28
                if j==0 and sleeve:
                    v=top[k-1]
                else:
                    v=bm.verts.new(co)
                    if j==0: top.append(v)
                    v[arm]=sleeve
                chart[v]=(u,t)
                col.append(v)
            col.append(rim[tip])
            cols.append(col)
        cols.append(chains[1])
        for u,c,s in zip((0,1),chains,params):
            for v,t in zip(c,s): chart[v]=(u,t)
        chart[rim[tip]]=(.5,1)
        for a,b in zip(cols,cols[1:]): join(a,b)
        seam.update(rim)
    # Orient from the existing exterior, including mirrored side.
    bmesh.ops.recalc_face_normals(bm,faces=panels)
    added=set(panels)
    edge=next(e for f in panels for e in f.edges if any(g not in added for g in e.link_faces))
    if not edge.is_contiguous: bmesh.ops.reverse_faces(bm,faces=panels)
    assert all(e.is_contiguous for f in panels for e in f.edges)
    for f in panels:
        a,b,c = [l[uv].uv for l in f.loops]
        assert abs((b-a).cross(c-a))>1.e-11, "Collapsed fabric UV"
    return seam | {v for f in panels for v in f.verts}

for o in parts:
    head='TRELLIS' in o.name
    o.data.materials[0].name='Cabeca' if head else 'Corpo'
    bm=bmesh.new()
    bm.from_mesh(o.data)
    bmesh.ops.remove_doubles(bm,verts=bm.verts[:],dist=.000002)
    for side in (-1,1): bm.verts.layers.int.new('path'+str(side))
    arm=bm.verts.layers.int.new('sleeve')
    seam=set()
    if not head:
        open_edges=sum(e.is_boundary for e in bm.edges)
        for side in (-1,1):
            bm.verts.index_update()
            rims=open_underarm(bm,side,arm)
            seam.update(stitch(bm,rims,side,arm))
        assert sum(e.is_boundary for e in bm.edges)==open_edges
    for f in bm.faces: f.smooth=True
    for e in bm.edges: e.smooth=True

    bm.verts.index_update()
    bm.verts.ensure_lookup_table()
    coords=np.array([source(v.co) for v in bm.verts])
    x,y,z=coords.T.copy()
    weights={}
    def add(name,w):
        weights[name]=weights.get(name,0)+w
    if head:
        a=smooth((z-149)/10)
        add('head',a); add('neck_01',1-a)
        coords[:,1]+=2
    else:
        # Diffuse on the stitched surface. No weight can jump the gap to the bag.
        ed=np.array([[e.verts[0].index,e.verts[1].index] for e in bm.edges])
        i,j=np.vstack([ed,ed[:,::-1]]).T
        degree=np.maximum(1,np.bincount(i,minlength=len(x)))
        def average(a):
            return np.bincount(i,weights=a[j],minlength=len(x))/degree
        upper_mask=smooth((np.abs(x)-11.8)/10)*(1-smooth((z-139)/7))
        sleeve_mask=np.where(z>=125,upper_mask,[v[arm] for v in bm.verts])
        for _ in range(28):
            sleeve_mask=.23*sleeve_mask+.77*average(sleeve_mask)
        # Keep the inner thighs separate below the crotch, soften the pelvis transition.
        leg=(1-smooth((z-77)/14))*(1-sleeve_mask)
        torso=1-leg-sleeve_mask
        back=smooth((y-10)/5)*(1-smooth((z-115)/10))
        for _ in range(8): back=.35*back+.65*average(back)
        for side,sign in [('l',1),('r',-1)]:
            use=(sign*x>=0).astype(float) if sign==1 else (sign*x>0).astype(float)
            l=leg*smooth(.5+sign*x/(.01+10*smooth((z-64)/18)))
            knee=smooth((z-41)/17)
            ankle=smooth((z-6)/9)
            add('thigh_'+side,l*knee)
            add('calf_'+side,l*(1-knee)*ankle)
            add('foot_'+side,l*(1-ankle))
            coords[:,0]-=l*sign*1.25
            toe=smooth((13-z)/6)*use
            coords[:,1]-=toe*1.6
            a=sleeve_mask*use
            shoulder,elbow,wrist=[bones[n+'_'+side] for n in ('upperarm','lowerarm','hand')]
            anchor=np.array([sign*18.5,2.,140.])
            mid=np.array([sign*21.,3.8,112.])
            end=np.array([sign*23.,-2.,88.])
            upper=smooth((z-104)/16)
            hand=1-smooth((z-85)/7)
            clav=smooth((z-129)/13)*.64
            add('clavicle_'+side,a*clav)
            add('upperarm_'+side,a*(upper-clav))
            add('lowerarm_'+side,a*(1-upper-hand))
            add('hand_'+side,a*hand)
            def transform(q,r,u,v):
                rot=np.array(Vector(r-q).rotation_difference(Vector(v-u)).to_matrix())
                rest=np.column_stack((x,y,z))-q
                frac=np.clip(rest@(r-q)/np.dot(r-q,r-q),0,1)
                return rest@rot.T+u+np.outer(frac,v-u-rot@(r-q))
            up=transform(anchor,mid,shoulder,elbow)
            low=transform(mid,end,elbow,wrist)
            goal=up*upper[:,None]+low*(1-upper[:,None])
            coords+=(goal-coords)*a[:,None]
        h=z*(1-back)+109*back

        prev=torso
        for name,lo,hi in [('pelvis',94,104),('spine_01',103,111),('spine_02',110,118),('spine_03',118,128),('spine_04',128,139),('spine_05',145,154)]:
            w=prev*smooth((h-lo)/(hi-lo))
            add(name,prev-w)
            prev=w
        add('neck_01',prev)
        # Relax the opened seam in the actual bind pose, keeping the exterior folds.
        relax=np.array([v in seam for v in bm.verts],float)
        for _ in range(2): relax=np.maximum(relax,.68*average(relax))
        for _ in range(7):
            coords+=.56*relax[:,None]*(np.column_stack([average(c) for c in coords.T])-coords)
        for name,w in weights.items():
            for _ in range(3): w+=.55*relax*(average(w)-w)
        edge_lengths=np.linalg.norm(coords[ed[:,0]]-coords[ed[:,1]],axis=1)
        print('JACKET_EDGES',np.round(np.percentile(edge_lengths,[50,99,100]),3),coords[ed[edge_lengths.argmax()]])

    assert np.isfinite(coords).all()
    assert min(w.min() for w in weights.values())>=-1.e-7
    assert np.allclose(sum(weights.values()),1)
    deform=bm.verts.layers.deform.verify()
    for i,v in enumerate(bm.verts):v.co=coords[i]/100
    for name,w in weights.items():
        assert name in bones
        g=o.vertex_groups.new(name=name)
        for i in np.flatnonzero(w>.00001):bm.verts[int(i)][deform][g.index]=float(w[i])
    bm.normal_update()
    bm.to_mesh(o.data);bm.free()
    o.data.update()
    if o.data.has_custom_normals:
        bpy.context.view_layer.objects.active=o
        bpy.ops.mesh.customdata_custom_splitnormals_clear()
    o.parent=rig
    o.matrix_parent_inverse=mw.inverted()
    o.modifiers.new('Rig','ARMATURE').object=rig
bpy.ops.object.select_all(action='DESELECT')
for o in parts:o.select_set(True)
bpy.context.view_layer.objects.active=parts[0]
bpy.ops.object.join()
obj=bpy.context.object
obj.name='SK_Ladrao'
obj.data.name=obj.name
rig.select_set(True)
bpy.context.view_layer.update()
print('LADRAO_RIG',obj.dimensions[:],len(obj.data.vertices))
bpy.ops.export_scene.fbx(filepath=str(src/'SK_Ladrao.fbx'),use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=False,mesh_smooth_type='FACE',use_armature_deform_only=False,use_mesh_modifiers=False,axis_forward='-Z',axis_up='Y',path_mode='STRIP')
