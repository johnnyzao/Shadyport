"""Rebuild all Auroch panels after AurochReduce.py. Run from the project root."""
import sys
import numpy as np
import trimesh
from FleetPanels import split,transfer_normals,box,write
from AurochConfig import AXLES, BAY, CACHE, HEIGHT, LENGTH, PIVOTS, RADIUS, ROOT, WIDTH
from AurochCabin import cabin

def load(lod):
    m=trimesh.load(CACHE/f'raw{lod}.glb',process=False).to_geometry()
    p=m.vertices[:,[2,0,1]]*[LENGTH,-LENGTH,LENGTH]
    n=m.vertex_normals[:,[2,0,1]]*[1,-1,1]
    f=m.faces
    cache=CACHE/f'normals{lod}.npy'
    if not cache.exists() or cache.stat().st_mtime<(CACHE/f'raw{lod}.glb').stat().st_mtime:
        np.save(cache,transfer_normals(p,f,n,ROOT/'Auroch-original.glb',LENGTH))
    p[:,0]=(p[:,0]-p[:,0].min())*LENGTH/np.ptp(p[:,0])-LENGTH/2
    p[:,1]*=(WIDTH/2)/abs(p[p[:,2]<90,1]).max()
    p[:,2]*=HEIGHT/p[:,2].max()
    return np.concatenate([p[f],np.load(cache),np.full((*f.shape,2),-1.)],2)

def wheel_cut(t):
    x,y,z=t[:,:,:3].transpose(2,0,1)
    regions=[]
    for i,h in enumerate(AXLES):
        planes=[abs(y)-43,x-h+44,h+44-x]
        planes.extend(44-(x-h)*np.cos(a)-(z-RADIUS)*np.sin(a) for a in np.linspace(0,np.pi,13)[1:-1])
        regions.append((i,planes))
    return regions

def panels(t):
    x,y,z=t[:,:,:3].transpose(2,0,1)
    b=abs(y)
    regions=[('Hood',[x-110,231-x-.22*b,68-b-.12*(x-110),z-105+.235*(x-110)]),
             ('Boot',[-155-x,64-b-.045*(x+155),z-62,-x-155-1.1*np.maximum(148-z,0)])]
    for side in (-1,1):
        common=[side*y-61,z-34,153-z-.00075*(x+30)**2,
                89-x-1.63*np.maximum(z-115,0)]
        regions.append(('Front'+str(side),common+[x+23+.15*(z-88)]))
        regions.append(('Rear'+str(side),common+[-x-23-.15*(z-88),x+137,x+103+.87*(z-67),x+138-.74*(z-111)]))
    return regions

def colours(t,label):
    x,y,z=t[:,:,:3].transpose(2,0,1)
    b=abs(y)
    # Sides are clipped in projected body coordinates, including the two
    # returns of each lamp. No colour threshold crosses a belt or door seam.
    arch=np.minimum(*[np.hypot(x-h,np.maximum(z-RADIUS,0)) for h in AXLES])
    lamp=[x-188,b-46-.58*(92-z),94-b-.66*(z-95),94-b+.66*(z-95),
          z-85-.035*(b-50),94+.17*(b-48)-z,x-186-1.6*(z-94)]
    lens=[-x-212,90-b-.6*(z-110),90-b+.6*(z-110),115-z,z-104]
    wing=[-x-212,b-72+.85*(z-103),90-b+.6*(z-110),104.02-z,z-99]
    side=[z-113+.047*x,152-z-.00098*(x+30)**2,89-b,b-60,
          x+156,x+156-2.16*(z-130),87-x,87-x-1.65*(z-114)]
    def band(distance,radius):
        # Both signed half-spaces are required even if a long triangle has
        # all three corners outside the narrow light guide or window seal.
        return [radius-distance,radius+distance]
    panes=[]
    if label=='Body':
        panes=[('window',[z-115,108-.0025*b*b-x,x-34+.0024*b*b,62+.43*(155-z)-b]),
               ('window',side+[-x-103])]
    elif label=='Boot':
        panes=[('window',[z-124,144-z,-186-x-.0018*b*b,x+231-.0028*b*b,62-b]),
               ('Bay121820',[z-122,145-z,-184-x-.0018*b*b,x+232-.0028*b*b,63-b])]
    elif label.startswith(('Front','Rear')):
        panes=[('Bay121820',side+band(x+23+.15*(z-88),4)),
               ('Bay121820',side+band(x+138-.74*(z-111),3)),
               ('window',side)]
    for h in AXLES:
        planes=[b-42,x-h+51,h+51-x]
        planes.extend(51-(x-h)*np.cos(a)-(z-RADIUS)*np.sin(a) for a in np.linspace(0,np.pi,9)[1:-1])
        panes.append(('Bay15181C',planes))
    return panes+[
        ('Bay192138',[b-90,x-42,90-x,z-110,122-z]),
        ('ruby',lens+[b-43,79-b]+band(z-110+.012*b,1.42)),
        ('ruby',lens+[z-108.6]+band(b-78-.65*(z-109),1.85)),
        ('ruby',lens+[110-z]+band(b-78+.65*(z-109),1.85)),
        ('ruby',wing+band(b-78+.65*(z-109),1.85)),
        ('Bay151A22',wing),
        ('Bay151A22',lens),
        ('ruby',[-x-225,b-62,85-b]+band(z-61+.075*(b-60),1.35)),
        ('BayECF6FF',lamp+[81-b,b-53]+band(z-88.2-.058*(b-51),1.05)),
        ('BayECF6FF',lamp+[z-89.5,98-z]+band(b-80-.67*(z-90),1.25)),
        ('Bay27384C',lamp),
        ('Bay15181C',[b-78,51-arch]),
        ('Bay15181C',[b-60,45-arch]),
        ('Bay131920',[x-193-.33*(z-42),78-z,98.5-b,b-68+.84*(z-43),z-42]),
        ('Bay131920',[x-196,78-z,96-b,b-68,z-39]),
        ('Bay131920',[x-206,78-z,64-b,z-64.8]),
        ('Bay131920',[x-215,78-z,56-b,z-62]),
        ('Bay131920',[x-195,41.5-z]),

        ('Bay131920',[x-200,58.4-z,55-b-.87*(z-48)]),
        ('Bay131920',[-x-198,65-z-.10*np.maximum(b-52,0)]),
        ('Bay131920',[-x-205,z-73,93-z]+band(b-91+.34*(z-73),2.1)),
        ('Bay131920',[x-89,109-x,z-97+.12*(x-90),106-z-.29*(x-90),b-88]),
        ('Bay121820',[39-z-.011*x]),
        ('Bay121820',[x-198,42-z]),
    ]

def faces(p,inside=None):
    a=np.asarray(p,float).reshape(-1,3,3)
    n=np.cross(a[:,2]-a[:,0],a[:,1]-a[:,0])
    if inside is not None:
        rev=(n*(a.mean(1)-inside)).sum(1)<0
        a[rev]=a[rev,::-1]
        n[rev]*=-1
    n/=np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1.e-10)
    return np.concatenate((a,np.repeat(n[:,None,:],3,1),np.full((*a.shape[:2],2),-1.)),2)

def strip(a,b,c,d,inside=None):
    return faces(np.stack((a,b,c,a,c,d),1).reshape(-1,3,3),inside)

def edges(t):
    v=t[:,:,:3]
    e=v[:,[0,1,1,2,2,0]].reshape(-1,2,3)
    _,ids=np.unique(e.reshape(-1,3).round(4),axis=0,return_inverse=True)
    _,i,n=np.unique(np.sort(ids.reshape(-1,2),1),axis=0,return_index=True,return_counts=True)
    return e[i[n==1]]

def add(slots,key,t):
    if len(t):slots[key]=np.vstack([slots[key],t]) if key in slots else t

def wheel(raw,origin,lod):
    h,y,z=origin
    side=np.sign(y)
    def rim(t):
        x,b,w=t[:,:,:3].transpose(2,0,1)
        return [('rim',[side*b-88,28.5-np.hypot(x-h,w-z)])]
    part=split(raw,rim)['rim'][:,:,:8].copy()
    part[:,:,1]=side*(abs(y)+13+.75*(side*part[:,:,1]-99))
    slots=split(part,lambda t:[('rim',[side*t[:,:,1]-abs(y)-10.3])],'Bay292D35')
    # Preserve the machined spoke surface and recess the brake disk.

    # Revolve the measured sidewall profile with a closed barrel behind the original alloy face.
    angle=np.linspace(0,2*np.pi,[48,32,20][lod],endpoint=False)
    def ring(r,d):
        return np.stack((h+r*np.cos(angle),np.full_like(angle,y+side*d),z+r*np.sin(angle)),1)
    def lathe(key,profile):
        for i,(r,d) in enumerate(profile):
            u,v=profile[i-1]
            a,b=ring(u,v),ring(r,d)
            center=ring(0,0)
            if key=='rubber':
                center=ring(34,0)
            add(slots,key,strip(a,np.roll(a,-1,0),np.roll(b,-1,0),b,np.repeat(center,2,0)))
    lathe('rubber',[(28,-13),(35,-14.5),(39,-13.6),(40,-11),(40,11),(39,13.6),(35,14.5),(28,13)])
    lathe('Bay414D59',[(27.2,-13),(28.7,-13),(28.7,13),(27.2,13)])
    lathe('rim',[(26.65,12.6),(28.2,12.6),(28.2,13.7),(27.1,14.1),(26.65,13.7)])
    lathe('Bay292D35',[(0,12),(5.5,12),(5.5,14.4),(0,14.4)])
    lathe('rim',[(0,14.4),(2.65,14.4),(2.65,14.6),(0,14.6)])
    lathe('Bay30333A',[(0,-12),(27.5,-12),(27.5,4),(0,4)])
    return slots

def lining(label,piece,slots):
    # The return and liner use exactly the same cut edge as the outer skin.
    def inset(p):
        q=p.copy()
        if label=='Hood':q[...,2]-=2.4
        elif label=='Boot':
            q[...,0]+=3.8+3*np.clip((124-p[...,2])/6,0,1)
            q[...,2]-=1.6*np.clip((p[...,2]-114)/10,0,1)
        else:q[...,1]-=np.sign(p[...,1])*np.clip((118-p[...,2])*.27,1.8,9.)
        return q
    a,b=edges(piece).transpose(1,0,2)
    add(slots,'onyx',strip(b,a,inset(a),inset(b)))
    for key,t in list(slots.items()):
        if key in ('window','onyx','Bay242932'):continue
        inner=t[:,::-1].copy()
        inner[:,:,:3]=inset(inner[:,:,:3])
        inner[:,:,3:6]*=-1
        add(slots,'Bay242932',inner)

def fair_surface(t):
    """Fit the hatch lamp carrier and the nose on both sides of each cut."""
    x,y,z=t[:,:,:3].transpose(2,0,1)
    b=abs(y)
    def ease(d):
        a=np.clip(d,0,1)
        return a*a*(3-2*a)
    # The source relief folded back on itself at the lamp end. Rebuild the
    # centre ribbon on a shared tangent field across hatch and fixed wings.
    k=ease((-x-210)/8)*ease((z-98)/6)*ease((120-z)/5)*ease((86-b)/9)
    target=-244.5+.00145*b*b+.012*np.maximum(b-48,0)**2+.03*(z-109)
    x+=k*(target-x)
    tangent=.0029*b+.024*np.maximum(b-48,0)
    normal=np.stack((-np.ones_like(x),np.sign(y)*tangent,np.full_like(x,.03)),2)
    t[:,:,3:6]+=k[:,:,None]*(normal-t[:,:,3:6])
    # At the bonnet lip, preserve the longitudinal parameter and remove
    # only the baked-in Tripo crease across the otherwise smooth paint.
    u=x-z
    k=ease((u-131)/14)*ease((168-u)/14)*ease((47-b)/11)*ease((z-78)/6)
    target=330.4-.0027*b*b-.003*(u-146)**2
    delta=.5*k*(target-(x+z))
    x+=delta
    z+=delta
    n=np.stack((1+.006*(u-146),.0054*y,1-.006*(u-146)),2)
    t[:,:,3:6]+=k[:,:,None]*(n-t[:,:,3:6])
    # The original B-pillar had a folded groove behind the functional door
    # cut. Fair both door edges to the same transverse profile.
    k=ease((12-abs(x+23+.15*(z-88)))/7)*ease((z-91)/12)*ease((158-z)/6)*ease((b-55)/6)
    target=93.4-.49*(z-102)-.00115*(z-102)**2
    sign=np.sign(y)
    y+=k*(sign*target-y)
    n=np.stack((np.zeros_like(x),sign,.49+.0023*(z-102)),2)
    t[:,:,3:6]+=k[:,:,None]*(n-t[:,:,3:6])
    return t

def clean(items):
    for name,pivot,slots in items:
        for key,t in list(slots.items()):
            v=(t[:,:,:3]-pivot).astype('<f4')
            a,b,c=v.transpose(1,0,2)
            mask=np.linalg.norm(np.cross(a-b,a-c),axis=1)>.0011
            keep=t[mask].copy()
            if not len(keep):
                del slots[key]
                continue
            n=keep[:,:,3:6]
            n/=np.maximum(np.linalg.norm(n,axis=2,keepdims=True),1.e-10)
            keep[:,:,6:]=-1
            slots[key]=keep

def wells(fixed,lod,shell):
    border=edges(shell)
    for h in AXLES:
        a,b=border.transpose(1,0,2)
        sel=(abs(a[:,0]-h)<46)&(abs(a[:,1])>86)&(abs(b[:,1])>86)&(a[:,2]<86)
        a,b=a[sel],b[sel]
        def turn(p):
            q=p.copy()
            q[:,1]=np.sign(p[:,1])*93
            return q
        lip=strip(a,b,turn(b),turn(a))
        back=lip[:,::-1].copy()
        back[:,:,3:6]*=-1
        add(fixed,'Bay15181C',np.vstack([lip,back]))
    # The entire steering envelope stays clear of the vertical inner wall.
    for h in AXLES:
        for sign in (-1,1):
            a=np.linspace(np.pi,0,[34,22,14][lod])
            x=np.r_[h-44,h+44*np.cos(a),h+44]
            z=np.r_[28,40+44*np.sin(a),28]
            near=np.stack((x,np.full_like(x,sign*43),z),1)
            far=np.stack((x,np.full_like(x,sign*94),z),1)
            tape=strip(near[:-1],near[1:],far[1:],far[:-1])
            bottom=near.copy()
            bottom[:,2]=24
            wall=strip(near[:-1],near[1:],bottom[1:],bottom[:-1])
            liner=np.vstack([tape,wall])
            reverse=liner[:,::-1].copy()
            reverse[:,:,3:6]*=-1
            add(fixed,'Bay15181C',np.vstack([liner,reverse]))

def compartments(fixed,groups):
    for name,height in [('Hood',62),('Boot',51)]:
        a,b=edges(groups[name]).transpose(1,0,2)
        if name=='Boot':
            for edge in (a,b):
                edge[:,0]+=6*np.clip((125-edge[:,2])/6,0,1)
                edge[:,2]=np.minimum(edge[:,2],110+np.clip((abs(edge[:,1])-46)*3,0,45))
        def foot(p):
            q=p.copy()
            q[:,2]=height
            q[:,1]=np.clip(q[:,1],-48,48)
            if name=='Boot':
                q[:,0]=np.clip(q[:,0],-225,-147)
            else:
                q[:,0]=np.clip(q[:,0],107,212)
            return q
        walls=strip(a,b,foot(b),foot(a))
        reverse=walls[:,::-1].copy()
        reverse[:,:,3:6]*=-1
        add(fixed,'Bay242932',np.vstack([walls,reverse]))
    # Underside of the roof and the pillars remain on the vehicle.
    for side in (-1,1):
        a=np.array([[93,side*80,110],[27,side*62,152],[-100,side*62,150],[-161,side*67,126]],float)
        b=a.copy()
        b[:,1]-=4*side
        b[:,2]-=2
        add(fixed,'Bay242932',strip(a[:-1],a[1:],b[1:],b[:-1]))
    add(fixed,'Bay242932',box(-53,0,153,154,112,1.8))
    add(fixed,'Bay242932',box(-154,0,82,4,108,58))

def build(lod):
    shell=split(load(lod),wheel_cut)
    groups=split(fair_surface(shell[None]),panels,'Body')
    body=[]
    for label,origin in PIVOTS.items():
        if label.startswith('Roda_'):
            slots=wheel(shell[int(origin[0]<0)],origin,lod)
        else:
            piece=groups[label]
            slots={k:t[:,:,:8] for k,t in split(piece,lambda t:colours(t,label),'paint').items() if len(t)}
            if label!='Body':lining(label,piece,slots)
        body.append((label,origin,slots))
    bay=[(k,v,{}) for k,v in BAY.items()]
    wells(body[0][2],lod,shell[None])
    compartments(bay[0][2],groups)
    cabin(body,bay,lod)
    clean(body+bay)
    suffix='' if not lod else f'LOD{lod}'
    print('Total',lod,sum(len(t) for _,_,s in body+bay for t in s.values()))
    write('auroch'+suffix,body)
    write('aurochBay'+suffix,bay)

if __name__=='__main__':
    for lod in (map(int,sys.argv[1:]) if sys.argv[1:] else range(3)):build(lod)
