"""Cut the fitted Tripo shell at material boundaries in car-local cm."""
import numpy as np

ENAMEL='BayE6E9ED'
ROOF='Bay182037'
SEAL='Bay121820'
SCOOP='Bay151A22'
CABIN='Bay242932'
MIRROR='Bay192138'
DECK='Bay434E58'
GRILLE='Bay131920'
WING='Bay141920'

def regions(t):
    x,y,z=t[:,:,:3].transpose(2,0,1)
    b=abs(y)
    r=-x
    def inside(*terms):return np.minimum.reduce(terms)
    # Continuous signed distances, shared across the two sides and UV seams.
    # Split the outer sheet before the inner tub, to protect the glass returns.
    roof=inside(x+77-.22*np.maximum(b-35,0),37-x,z-106.9,64-b)
    cabin=inside(x+79,98-x,72-b,z-14,107-z)
    lower=inside(13.5-z,b-5)
    skirt=inside(x+103,79-x,b-82,17-z)
    # Separate convex returns. Each plane is clipped independently,
    # including when all three corners lie outside the trim.
    priority=[
        (MIRROR,[b-86,x-38,71-x,z-78]),
        (SEAL,[x-26,132-.0036*b*b-x,81-b,z-78.6]),
        (SEAL,[r-52,70+1.28*(108-z)-r,z-89.45-.03*(r-55),71.5+.13*(r-55)-b,108-z,b-52]),
        (SEAL,[r-72,83.5-r,46-b,z-90,113-z]),
        (SEAL,[x+55,52-x,z-83.1+.098*x,91-z,b-63,82-b]),
        (SCOOP,[r-37,101-r,b-68,z-29.5-.24*(r-37),z-34-.61*(r-61),
                z-51-.95*(r-86),74-.29*(r-66)-z,74.5-z,30+1.8*(r-37)-z]),
        (SCOOP,[r-56,81-r,b-68,z-42,z-34-.61*(r-61),74.5-z,74-.29*(r-66)-z]),
        (SCOOP,[r-51,78-r,b-67,89-b,z-31,52-z,z-31-.45*(r-56)]),
        (SCOOP,[r-84,183-r,z-90, b-52.8,b-53-.22*(r-151),b-58-.72*(r-171),
                55+.5*(r-83)-b,78-.18*(r-130)-b,78-b,111-.08*(r-84)-z,
                108-.22*(r-132)-z,102-.35*(r-158)-z]),
        (DECK,[r-89,167-r,z-90,101-z,27-.14*(r-89)-b,17-.63*(r-157)-b])]
    height=np.interp(b,[0,10,28,45,53,59,68,76],[91.3,91.3,91.6,90.5,89.8,89.3,87,85.5])
    height+=(200-r)*np.interp(b,[0,28,53,76],[.118,.16,.213,.23])
    wells=np.maximum.reduce([inside(b-59,91-b,38-np.hypot(x-114,z-35)),
                              inside(b-59,96-b,40-np.hypot(x+139,z-37))])
    return [(ROOF,[roof]),(WING,[r-187,z-97]),
            (WING,[r-187,221-r,z-height-.55,z-90.1,6-b]),
            (WING,[r-191,218-r,z-height-.62,z-89,b-53.8])]+priority+[
            (GRILLE,[x-162,43-z,43+.62*(x-189)-z]),
            (GRILLE,[r-176,45-z,45+.7*(r-201)-z]),
            (GRILLE,[np.maximum.reduce([skirt,lower,wells])]),(CABIN,[cabin]),
            (ENAMEL,[x-143,54-z]),(ENAMEL,[r-170,57-z]),
            (ENAMEL,[r-54,z-78,b-46,170-r])]

def cut_shell(mesh):
    work=mesh.copy()
    result={}
    def area(t):
        return np.linalg.norm(np.cross(t[:,1,:3]-t[:,0,:3],t[:,2,:3]-t[:,0,:3]),axis=1)
    initial=area(work).sum()
    for index in range(len(regions(mesh))):
        if not len(work):break
        key,planes=regions(work)[index]
        d=np.stack(planes,axis=2)
        full=d.min(axis=(1,2))>=0
        empty=(d.max(1).min(1)<=0)&~full
        children=[[],[]]
        def fan(poly,group):
            for i in range(2,len(poly)):group.append([poly[0][:8],poly[i-1][:8],poly[i][:8]])
        for face,dist in zip(work[~(full|empty)],d[~(full|empty)]):
            poly=list(np.column_stack([face,dist]))
            outside=[]
            for col in range(8,8+len(planes)):
                keep=[];reject=[]
                for j,end in enumerate(poly):
                    start=poly[j-1]
                    a,b=start[col],end[col]
                    if a*b<0:
                        split=start+(end-start)*(a/(a-b))
                        keep.append(split);reject.append(split)
                    if b>=0:keep.append(end)
                    if b<=0:reject.append(end)
                if len(keep)<3:
                    poly=[]
                    break
                fan(reject,outside)
                poly=keep
            if len(poly)>=3:
                fan(poly,children[1])
                children[0].extend(outside)
            else:children[0].append(face)
        def join(mask,fragments):
            return np.concatenate([work[mask],np.asarray(fragments).reshape(-1,3,8)])
        if full.any() or children[1]:
            piece=join(full,children[1])
            result[key]=np.vstack([result[key],piece]) if key in result else piece
        work=join(empty,children[0])
    result[ENAMEL]=np.vstack([result[ENAMEL],work]) if ENAMEL in result else work
    assert abs(sum(area(t).sum() for t in result.values())-initial)<1.e-5
    for key,t in result.items():
        t=t[:,:,:8].copy()
        t[:,:,3:6]/=np.maximum(1.e-9,np.linalg.norm(t[:,:,3:6],axis=2,keepdims=True))
        t[:,:,6:]=-1
        # A plane through a vertex can leave a zero-area fan triangle
        # after FVC float32 conversion. Remove these before welding.
        result[key]=t[area(t.astype('<f4'))>1.e-7]
    return result

def rebuild(body,bay):
    for name,pivot,slots in body+bay:
        if 'Shell' not in slots:continue
        mesh=slots.pop('Shell')
        pieces=cut_shell(mesh)
        if name=='Body' and WING in pieces:
            pieces[ENAMEL]=np.vstack([pieces[ENAMEL],pieces.pop(WING)])
        for key,ratio in ((CABIN,.52),(GRILLE,.77)):
            if key in pieces:pieces[key]=simplify(pieces[key],int(len(pieces[key])*ratio))
        for key,t in pieces.items():
            slots[key]=np.vstack([slots[key],t]) if key in slots else t
        print(name,len(slots),len(mesh),{k:len(t) for k,t in pieces.items()})
    print('Topology total',sum(len(t) for _,_,s in body+bay for t in s.values()))

def simplify(t,target):
    """Collapse independent interior edges. Lock every perimeter and seam."""
    from collections import Counter
    def indexed(t):
        v,f=np.unique(t[:,:,:3].reshape(-1,3).astype('<f4'),axis=0,return_inverse=True)
        f=f.reshape(-1,3)
        e,n=np.unique(np.sort(f[:,[0,1,1,2,2,0]].reshape(-1,2),axis=1),axis=0,return_counts=True)
        return v,f,e,n
    def boundary(t):
        v,f,e,n=indexed(t)
        return Counter(map(bytes,v[e[n!=2]]))
    before=boundary(t)
    for _ in range(25):
        if len(t)<=target:break
        v,f,e,n=indexed(t)
        locked=np.zeros(len(v),bool)
        locked[e[n!=2]]=True
        e=e[(n==2)&~locked[e].any(1)]
        if not len(e):break
        neighbours=[set() for _ in v]
        faces=[set() for _ in v]
        for i,(a,b,c) in enumerate(f.tolist()):
            neighbours[a].update((b,c));neighbours[b].update((c,a));neighbours[c].update((a,b))
            faces[a].add(i);faces[b].add(i);faces[c].add(i)
        def normal(a):
            p=np.cross(a[:,1]-a[:,0],a[:,2]-a[:,0])
            return p/np.maximum(np.linalg.norm(p,axis=1,keepdims=True),1.e-10)
        normals=normal(v[f])
        # Error against all incident tangent planes favours flat, short edges.
        q=np.zeros((len(v),3,3))
        np.add.at(q,f.ravel(),np.repeat(normals[:,:,None]*normals[:,None,:],3,axis=0))
        delta=v[e[:,1]]-v[e[:,0]]
        cost=np.einsum('ij,ijk,ik->i',delta,q[e].sum(1),delta)+.015*(delta**2).sum(1)
        used=set(); moves=[]
        for a,b in e[np.argsort(cost)].tolist():
            if a in used or b in used or len(neighbours[a]&neighbours[b])!=2:continue
            local=list(faces[a]^faces[b])
            if not local:continue
            ids=f[local]
            p=v[ids]
            mid=(v[a]+v[b])*.5
            p[(ids==a)|(ids==b)]=mid
            if (normal(p)*normals[local]).sum(1).min()<.8:continue
            used.update(neighbours[a]|neighbours[b]);moves.append((a,b))
            if len(t)-2*len(moves)<=target:break
        if not moves:break
        a,b=np.asarray(moves).T
        v[a]=v[b]=(v[a]+v[b])*.5
        keep=np.arange(len(v));keep[b]=a
        new=keep[f]
        valid=(f==np.roll(f,1,axis=1)).any(1)|~(new==np.roll(new,1,axis=1)).any(1)
        if len(t)-valid.sum()!=2*len(moves):break
        t=t[valid].copy()
        t[:,:,:3]=v[new[valid]]
    assert boundary(t)==before,'A material seam moved'
    return t
