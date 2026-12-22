"""FVC2 export of the textured study. Keep this experiment outside the production fleet."""
from pathlib import Path
import struct
import numpy as np
from PIL import Image
from scipy.ndimage import map_coordinates
from FleetPanels import split
from AurochConfig import AXLES, LENGTH, WIDTH, HEIGHT, PIVOTS, BAY
from Auroch import wheel_cut, panels, wells, lining, compartments, strip, add
from AurochCabin import cabin

ART=Path(__file__).resolve().parents[2]/'output/urus-lab/Art'

def load(lod):
    g=np.load(ART/f'geometry{lod}.npz')
    p=g['positions']
    from FleetPanels import transfer_normals
    guide=np.zeros_like(p)
    np.add.at(guide,g['faces'],g['normals'])
    guide/=np.maximum(1.e-9,np.linalg.norm(guide,axis=1,keepdims=True))
    normals=transfer_normals(p*LENGTH,g['faces'],guide,ART.parents[2]/'Assets/Vehicles/Auroch/Auroch-original.glb',LENGTH)
    p[:,0]=(p[:,0]-p[:,0].min())*LENGTH/np.ptp(p[:,0])-LENGTH/2
    p[:,1]*=(WIDTH/2)/abs(p[p[:,2]<.176,1]).max()
    p[:,2]*=HEIGHT/p[:,2].max()
    # Bilateral smoothing only within a single stamped surface. Keep the
    # upper belt, handle pockets, wheel lips and shoulder creases independent.
    from scipy.spatial import cKDTree
    v=p[g['faces']].reshape(-1,3)
    x,y,z=v.T
    mask=(abs(y)>84)&(x>-142)&(x<93)&(z>46)&(z<119)
    q=v[mask]
    normal=normals.reshape(-1,3)[mask]
    dist,ids=cKDTree(q).query(q,k=64,workers=3)
    alignment=(normal[:,None,:]*normal[ids]).sum(2)
    w=np.exp(-.5*(dist/8.)**2)*np.clip((alignment-.934)/.061,0,1)**2
    mean=(normal[ids]*w[:,:,None]).sum(1)
    mean/=np.maximum(np.linalg.norm(mean,axis=1,keepdims=True),1.e-10)
    normals.reshape(-1,3)[mask]=mean
    # Fair the lamp carrier before separating the hatch and wings, so both
    # panels share one tangent and the lower liner stays behind the exterior.
    u,v,w=p.T
    b=abs(v)
    def ease(a):
        a=np.clip(a,0.,1.)
        return a*a*(3-2*a)
    weight=ease((-u-204)/10)*ease((w-97)/6)*ease((120-w)/5)*ease((86-b)/9)
    target=-244.5+.00145*b*b+.012*np.maximum(b-48,0)**2+.03*(w-109)
    u+=weight*(target-u)
    tangent=.0029*b+.024*np.maximum(b-48,0)
    n=np.stack((-np.ones_like(b),np.sign(v)*tangent,np.full_like(b,.03)),axis=1)
    normals+=weight[g['faces']][:,:,None]*(n[g['faces']]-normals)
    # A folded return at either bottom corner revealed the back of the
    # tailgate. Project only this seam onto the tangent of the rear glass.
    edge=ease((b-23)/13)*ease((65-b)/5)*ease((-u-197)/11)*ease((u+240)/10)
    edge*=ease((w-120)/4)*ease((134-w)/5)
    w+=edge*(125.3+.44*(u+233)-.0018*b*b-w)
    ng=np.stack((np.full_like(b,-.44),.0036*v,np.ones_like(b)),axis=1)
    normals+=edge[g['faces']][:,:,None]*(ng[g['faces']]-normals)
    # FleetPanels reserves columns 6/7 for its solid sentinel. Keep a second
    # pair as interpolated corner attributes through every clipping pass.
    return np.concatenate([p[g['faces']],normals,np.full_like(g['uv'],-1.),g['uv']],2)

def shade(t):
    uv=t[:,:,8:10]
    xy=(uv[:,:,::-1]*2048-.5).transpose(2,0,1)
    def sample(name):
        image=np.asarray(Image.open(ART/name).convert('RGB')).astype('f')
        return np.stack([map_coordinates(image[:,:,i],xy,order=1,mode='nearest') for i in range(3)],2)
    color=sample('BaseColor.png')
    orm=sample('ORM.png')
    return np.concatenate((t,color,orm),axis=2)

def surface(t,label):
    x,y,z=t[:,:,:3].transpose(2,0,1)
    b=abs(y)
    regions=[]
    def band(d,w):
        return [w-d,w+d]
    def outline(slot,planes,margin):
        regions.append((slot,planes))
        regions.append(('LabTrim',[p+margin for p in planes]))
    # Profile in cm from orthographic samples of both sides of the 2K atlas.
    sill=z-118.7+.047*x-.00072*np.minimum(x+65,0)**2
    roof=151.1-z-.00083*(x+33)**2
    side=[sill,roof,88-b,b-60,x+157,x+157-1.95*(z-132),
          84-x,84-x-1.62*(z-116),145-z-.43*(x-34)]
    if label=='Body':
        wind=[z-115,108-.00246*b*b-x,x-36+.00242*b*b,62+.43*(155-z)-b]
        outline('window',wind,1.55)
    if label=='Boot':
        rear=[z-125.6,143.5-z,-183-x-.0018*b*b,x+232-.003*b*b,62-b,60-b-.26*(z-137),z-125.6-.24*(b-49)]
        outline('window',rear,1.4)
        regions.append(('LabTrim',[z-136.5,146.55-z,-158-x,61.4-b-.26*(z-137)]))
    if label=='Body' or label.startswith(('Front','Rear')):
        seam=x+23+.15*(z-88)
        quarter=x+138-.74*(z-111)
        if label.startswith('Front'):
            regions.append(('LabMirror',[b-84,x-40,75-x,z-115,137-z]))
        regions.extend([('LabTrim',[*side,*band(seam,4)]),
                        ('LabTrim',[*side,*band(quarter,1.8)])])
        outline('window',side,1.42)
        # The actual front and rear door split and the two handle recesses.
        regions.append(('LabTrim',[*band(seam,.29),z-45,119.9-z,b-83]))
        regions.append(('LabTrim',[*band(x-89,.25),z-42,114-z,b-86]))
        regions.append(('LabTrim',[*band(x+137,.25),z-105.8,112.55-z,b-81]))
        regions.append(('LabTrim',[*band(x+103+.87*(z-67),.29),z-69,106.1-z,b-80]))
        regions.append(('LabTrim',[*band(quarter,.28),z-112.35,127-z,b-80]))
        if label.startswith(('Front','Rear')):
            pos,height=(-8,98) if label.startswith('Front') else (-112,104)
            slope=z-height+.043*(x-pos)
            regions.append(('LabTrim',[*band(x-pos,7.85),*band(slope+1.25,.39),b-86]))
    if label=='Hood':
        regions.extend([('LabTrim',[b-67.6+.12*(x-110)]),
                        ('LabTrim',[110.48-x])])
        return regions
    if label=='Body':
        # The hood ends before the actual leading crease on this shell.
        regions.append(('LabTrim',[x-218,47.5-b,*band(z-91.65-.00055*b*b,.28)]))
        # Headlight and its lower return. The upper edge rises towards the wing.
        front=[x-185,b-46.8+.6*(z-93.2),93-b+.72*(z-95),93-b-.98*(z-95),
               z-85.6,93.15+.172*(b-47)-z,99.5-z,z-85.6-.46*(b-84)]
        outline('LabLights',front,.54)
        regions.append(('LabTrim',[b-79,x-94,118-x,z-95-.54*(x-108),110-z-.43*(x-94),z-109+.97*(x-94)]))
        # Retain the recessed grille, DRLs and honeycomb as one textured area.
        regions.extend([('LabGrille',[x-190,79.05-z,z-65.4,40-b+1.48*(79-z)]),
                        ('LabGrille',[x-182,75.56-z,88.25-b-.21*(z-65),94-b-.83*(z-65),z-48.4,b-73+.97*(z-44),b-50]),
                        ('LabTrim',[x-185,76.8-z,90.3-b-.21*(z-65),96-b-.85*(z-65),z-42.15-.17*(x+b-300),88.8-b+.64*(z-44),z-39.7,b-70+1.12*(z-44),b-47]),
                        ('LabTrim',[x-188,79.55-z,z-62.8,41-b+1.58*(79-z)]),
                        ('LabGrille',[x-202,58-z,54-b-.87*(z-48)]),
                        ('LabTrim',[x-192,38.9-z])])
    if label in ('Body','Boot'):
        # Rear ribbon, outer Y tips, side vents and reflectors.
        ribbon=[-x-204,114.3-z,z-105.55,89-b-.98*(z-110),89-b+.65*(z-110)]
        wing=[-x-207,106.1-z,z-100.6,b-65+1.66*(z-105),84-b+.66*(z-101)]
        # Trim the union, with no central black strip over the two Y ends.
        regions.extend([('LabLights',ribbon),('LabLights',wing),
                        ('LabTrim',[p+.78 for p in ribbon]),
                        ('LabTrim',[p+.38 for p in wing])])
        regions.extend([('LabLights',[-x-221,b-55,87-b,*band(z-60+.08*(b-60),1.6)]),
                        ('LabTrim',[-x-211,z-73,91-z,*band(b-93+.44*(z-73),2.1)]),
                        ('LabMetal',[-x-230,45-z,b-52,80-b,t[:,:,15]-12]),
                        ('LabTrim',[-x-196,64.5-z-.1*np.maximum(b-52,0)])])
    if label!='Boot':
        for h in AXLES:
            # Faceted wheelarch, matched on fixed wing and moving doors.
            planes=[b-46,x-h+51.5,h+51.5-x]
            planes.extend(52-(x-h)*np.cos(a)-(z-40)*np.sin(a) for a in np.linspace(0,np.pi,11)[1:-1])
            regions.append(('LabTrim',planes))
        regions.append(('LabTrim',[b-62,49.5-z-.045*(x+36),46-z+.115*(x+98),x+117,109-x]))
        regions.append(('LabTrim',[37-z]))
    return regions

def atlas(t):
    a=t[:,:,:8].copy()
    a[:,:,6:]=t[:,:,8:10].clip(0,1)
    return a

def rolling(raw,origin,lod):
    h,y,z=origin
    sign=np.sign(y)
    def rim(t):
        x,b,w=t[:,:,:3].transpose(2,0,1)
        return [('LabRim',[sign*b-88,28.5-np.hypot(x-h,w-z)])]
    part=atlas(split(raw,rim)['LabRim'])
    part[:,:,1]=sign*(abs(y)+13+.75*(sign*part[:,:,1]-99))
    slots={'LabRim':part}
    # Reuse the verified revolved tyre, barrel and hub profile. Preserve
    # the complete textured alloy face, including the spoke recesses.
    side=sign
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

def write(path,items):
    with path.open('wb') as f:
        def number(n):f.write(struct.pack('<I',n))
        def name(s):
            data=s.encode()
            number(len(data))
            f.write(data)
        f.write(b'FVC2')
        number(len(items))
        for label,pivot,slots in items:
            name(label)
            f.write(struct.pack('<3f',*pivot))
            number(len(slots))
            for key,tri in slots.items():
                a=tri.copy()
                a[:,:,:3]-=pivot
                assert np.isfinite(a).all()
                if key.startswith('Lab'):
                    assert np.all((a[:,:,6:]>=0)&(a[:,:,6:]<=1))
                else: assert np.all(a[:,:,6:]==-1)
                name(key)
                number(len(a)*3)
                f.write(a.astype('<f4').tobytes())

def sanitize(items):
    for name,pivot,slots in items:
        for key,t in list(slots.items()):
            v=(t[:,:,:3]-pivot).astype('<f4')
            a,b,c=v.transpose(1,0,2)
            keep=t[np.linalg.norm(np.cross(a-b,a-c),axis=1)>.0011].copy()
            if not len(keep):
                del slots[key]
                continue
            n=keep[:,:,3:6]
            n/=np.maximum(np.linalg.norm(n,axis=2,keepdims=True),1.e-10)
            if not key.startswith('Lab'):keep[:,:,6:]=-1
            slots[key]=keep

def build(lod):
    shell=split(load(lod),wheel_cut)
    groups=split(shell[None],panels,'Body')
    body=[]
    for label,origin in PIVOTS.items():
        if label.startswith('Roda_'):
            slots=rolling(shell[int(origin[0]<0)],origin,lod)
        else:
            piece=groups[label]
            sections=split(shade(piece),lambda t:surface(t,label),'LabPaint')
            slots={k:atlas(t) if k.startswith('Lab') else t[:,:,:8] for k,t in sections.items() if len(t)}
            if label!='Body':lining(label,piece,slots)
        body.append((label,origin,slots))
    bay=[(k,v,{}) for k,v in BAY.items()]
    wells(body[0][2],lod,shell[None])
    compartments(bay[0][2],groups)
    cabin(body,bay,lod)
    sanitize(body+bay)
    suffix='' if not lod else f'LOD{lod}'
    count=sum(len(t) for _,_,s in body+bay for t in s.values())
    print('Total',lod,count,flush=True)
    for name,p,slots in body+bay:print(name,{k:len(v) for k,v in slots.items()})
    write(ART/f'lab{suffix}.fvc',body)
    write(ART/f'labBay{suffix}.fvc',bay)

if __name__=='__main__':
    import sys
    for level in (map(int,sys.argv[1:]) if sys.argv[1:] else range(3)):build(level)

