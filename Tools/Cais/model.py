"""Blender 4.5: model the Cais collection in the approved character's bind space (cm)."""
from pathlib import Path
from math import cos, sin, pi, tau, copysign
from mathutils import Vector
import bpy
import numpy as np
import sys

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(sys.argv[sys.argv.index('--')+1]).resolve()
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=str(ROOT/'Assets/Personagens/Modelos/Ladrao1024/SK_Ladrao.fbx'),
                         use_image_search=False, use_anim=False)
body = next(o for o in bpy.context.scene.objects if o.type == 'MESH')
rig = body.parent
body.hide_render = True
palette = []
verts, faces, pigments = [], [], []
ink, navy, salt, brass, leather, surf, red, jade, plum, corn = (
    '19232E','234654','F0E3C5','DAAA58','985538','61BABB','C65237','337665','704662','E8AD3C')


def signed(x, p):
    return copysign(abs(x)**p, x)


def mesh(rows, color, closed=True, cap=False):
    """Stitch cross-sections with a shared longitudinal seam."""
    n = len(rows[0])
    base = len(verts)
    if color not in palette:
        palette.append(color)
    start = len(faces)
    for row in rows:
        verts.extend(row)
    for i in range(len(rows)-1):
        for j in range(n if closed else n-1):
            a = base + i*n + j
            b = base + i*n + (j+1)%n
            faces.append((a,b,b+n,a+n))
    if cap:
        faces.append(tuple(reversed(range(base,base+n))))
        faces.append(tuple(range(len(verts)-n,len(verts))))
    pigments.extend([palette.index(color)]*(len(faces)-start))


def shell(color, rings, p=1, n=40, tilt=0, cap=True):
    rows = []
    for z,rx,ry,cx,cy in rings:
        rows.append([(cx+rx*signed(cos(a),p),cy+ry*signed(sin(a),p),z+tilt*cos(a))
                     for a in (i*tau/n for i in range(n))])
    mesh(rows,color,cap=cap)


def pad(c, xyz, size, p=.30, n=24):
    x,y,z = xyz
    w,d,h = (s/2 for s in size)
    rings = []
    for i in range(-5,6):
        a = i*pi/10
        t = max(.08,cos(a)**p)
        rings.append((z+h*signed(sin(a),p),w*t,d*t,x,y))
    shell(c,rings,p,n)


def cord(c, path, r=.14, n=7):
    points = [Vector(q) for q in path]
    rows = []
    normal = None
    for i,q in enumerate(points):
        tangent = (points[min(i+1,len(points)-1)]-points[max(i-1,0)]).normalized()
        if normal is None:
            normal = tangent.orthogonal()
        axis = tangent.cross(normal).normalized()
        normal = axis.cross(tangent).normalized()
        rows.append([tuple(q+r*(cos(a)*normal+sin(a)*axis)) for a in (j*tau/n for j in range(n))])
    mesh(rows,c)


def loop(c, x,y,z, w,d,r=.14, tilt=0,p=1):
    cord(c,[(x+w*signed(cos(a),p),y+d*signed(sin(a),p),z+tilt*cos(a))
            for a in (i*tau/48 for i in range(49))],r)


def disc(c,x,y,z,r,depth=.4):
    pad(c,(x,y,z),(r*2,depth,r*2),1,24)


def badge(x,y,z,k=1,side=-1):
    disc(ink,x,y,z,1.58*k,.46*k)
    disc(brass,x,y+side*.22*k,z,1.34*k,.34*k)
    disc(navy,x,y+side*.36*k,z,1.08*k,.25*k)
    for h in [-.27,.23]:
        cord(salt,[(x+k*(i/6-.66),y+side*.5*k,z+k*(h+.13*sin(i*.8))) for i in range(9)],.115*k)


def crown(j):
    c = [navy,corn,plum,red,'D4AD73','243345'][j]
    # The hair morph leaves a high, asymmetrical quiff at the left temple.
    if j in (0,5):
        shell(c,[(168.3,9.95,11.86,0,-1.1),(169,10.36,12.4,0,-1.1),
                 (174,10.53,12.8,0,-1),(177,10.1,11.6,0,-1.25),(179.6,8.75,9.9,-.3,-1.4),
                 (181.5,5.6,6.1,-.4,-1.55),(182,1,1,-.5,-1.6)])
        if j==5:
            shell(c,[(172,10.5,12.8,0,-1),(177.5,13.2,14.4,0,-1),
                     (179.3,13,14.3,0,-1),(181.8,10.6,11.9,0,-1),(182.7,5,7,0,-1)],.85)
            loop(brass,0,-1,179.1,13,14.3,.19,p=.85)
        pad(ink if j else '307784',(0,-12.1,168.75),(18.9,14,1.1),.68)
        loop(brass if j else surf,0,-1.1,169.5,10.37,12.44,.22)
        if not j:
            for a in [i*tau/6 for i in range(6)]:
                cord('45737B',[(x+rx*cos(a),y+ry*sin(a),z) for z,rx,ry,x,y in
                     [(169.7,10.4,12.5,0,-1.1),(174,10.6,12.86,0,-1),(177,10.2,11.7,0,-1.25),
                      (179.65,8.84,10,-.3,-1.4),(181.55,5.6,6.1,-.4,-1.55),(182.1,.4,.4,-.5,-1.6)]],.086)
            pad(surf,(-.5,-1.6,182.15),(1.6,1.6,.8),.9)
        badge(0,-13.85,174.35,1.65 if j else 1.37)
    elif j in (1,4):
        wide = j==4
        shell(c,[(168.8,10.6,13,0,-1),(176,10.6,13,0,-1),(180,9.55,11.6,0,-1),
                 (181.4,8.8,10.7,0,-1),(182,7.3,9.5,0,-1),(181.6,5.4,7.9,0,-1)],.86)
        edge = 168.1 if wide else 165.8
        w,d = (17,18.9) if wide else (14.3,16)
        shell(c,[(edge,w,d,0,-1),(edge+.68,w+.1,d+.1,0,-1),(170.5,10.6,13,0,-1)],cap=False)
        loop(leather if wide else navy,0,-1,edge+.2,w,d,.27)
        shell(navy if wide else 'B8782C',[(170.3,10.8,13.25,0,-1),(173.4,10.9,13.3,0,-1)],.86,cap=False)
        for z in ([174,175,176,177,178,179,180] if wide else [171,172.6]):
            u=max(0,z-176)*.26
            loop('BC9059' if wide else salt,0,-1,z,10.94-u,13.35-1.4*u,.088,p=.86)
        badge(5,-13.44,171.9,.8)
    elif j==2:
        shell(c,[(168,10.4,12.6,0,-1),(171,11.2,13,0,-1),(175,14.6,14.5,-2,-1),
                 (177.5,14.2,14,-2.2,-1),(180.7,11,11.5,-1.5,-1),(182,6.2,7,-1,-1)],tilt=1.05)
        loop(ink,0,-1,168.6,10.55,12.74,.56,1.05)
        pad(c,(-1,-1,182.4),(1.4,1.4,2),.65)
        badge(5,-14.15,174,.96)
    else:
        shell(c,[(167,10,12,0,-1),(170,10.7,13,0,-1),(176,10.35,12.5,0,-1),
                 (180,8.8,10,0,-1),(183,5,6,-.6,0),(184.6,2,2,-1,.4)])
        shell('AE402D',[(167.4,10.4,12.6,0,-1),(168,11.3,13.5,0,-1),
                        (172.7,11.4,13.6,0,-1),(173.35,10.6,12.9,0,-1)])
        for i in range(48):
            a=i*tau/48
            cord(red,[(r*cos(a),-1+d*sin(a),z) for r,d,z in [(11.1,13.32,167.9),
                 (11.4,13.57,169),(11.44,13.65,172.6),(10.9,13.16,173.2)]],.18,5)
        pad(salt,(0,-14.65,170.5),(4.5,.55,3.8))
        badge(0,-15,170.5,.89)

def accessory(j):
    if j==1:
        for s in (-1,1):
            pad(ink,(s*10.4,-1,162),(3.8,9.3,10),.8)
            pad(navy,(s*12,-1,162),(3.3,8.7,9.4),.75)
            pad(surf,(s*13.4,-1,162),(1.6,6.6,7.5),.9)
            pad(ink,(s*14,-1,162),(1.1,5.4,6.35),.9)
            for i in (-1,0,1):
                pad(brass,(s*14.58,-1+i*1.17,162),(.29,.48,3.8-abs(i)*1.3))
        cord(ink,[(11.4*cos(a),-1+12.85*sin(a),162-3*sin(a)) for a in (i*pi/32 for i in range(33))],1.05)
    elif j==3:
        for s in (-1,1):
            disc(brass,s*9,-2.4,159.7,.79,1.3)
            cord(brass,[(s*(9.28+1.3*cos(a)),-2.4,157.95+1.96*sin(a))
                        for a in (i*tau/24 for i in range(25))],.32,9)
            pad(surf,(s*9.3,-2.4,155.55),(1.59,1.59,2.4),.82)
    elif j==0:
        pad(ink,(10,-13,130),(7.7,5.6,13))
        pad(navy,(10,-15.58,130),(6.9,1,11.8))
        pad(surf,(10,-16.13,133.7),(5.5,.51,2.42))
        for i in range(4):
            pad(ink,(10,-16.11,130.65-i*.93),(5.2,.56,.52))
        disc(red,11.7,-16.25,125.76,.7)
        pad(ink,(12,-12.1,141),(1.15,1.15,11),.6)
        pad(brass,(8.4,-13.6,137.53),(2.3,2.4,2.5),.53)
        pad(ink,(10,-9,131),(4.5,5,7))
    elif j==2:
        pad(leather,(-11,-13,123),(10.2,6.2,13.2))
        pad('C07849',(-11,-15.96,126),(10.3,1.56,6.36),.46)
        pad(ink,(-11,-16.87,123),(3.3,.9,6.2))
        disc(brass,-11,-17.5,122,1.15)
        for k in range(8):
            pad(salt,(-14.65+k*1.05,-16.78,124.13),(.67,.23,.17))
    else:
        for s in (-1,1):
            cord(leather if j==4 else brass,[(s*7,1,148),(s*10,-9,143),(s*10.6,-12.1,138),
                 (s*9,-14,134),(s*(7 if j==4 else 1.4),-16,127)],.62 if j==4 else .29)
        if j==4:
            pad(ink,(0,-16,122),(17,6.6,10.6))
            pad('AFB9B2',(0,-16,125.32),(17.2,6.82,3.75))
            pad(ink,(1,-16,127.39),(6,5.2,3))
            pad(red,(-5.3,-16,127.67),(2.6,2.6,1.3))
            for i,(r,c) in enumerate([(4.7,ink),(3.9,brass),(3.5,ink),(2.6,navy),(1.95,'375D73')]):
                disc(c,.6,-19.42-i*.88,121.94,r,2.47)
            disc(salt,1.55,-24.12,122.9,.51)
        else:
            disc(leather,0,-15.2,123,4.85,3.6)
            disc(brass,0,-16.6,123,4.5,2.5)
            disc(salt,0,-17.89,123,3.84,.77)
            for i in range(12):
                a=tau*i/12
                cord(ink,[(r*cos(a),-18.27,123+r*sin(a)) for r in (2.66,3.36)],.12)
            for s in (-1,1):
                cord(red if s==1 else navy,[(0,-18.48,123),(s*1.3,-18.48,123+s*2.39)],.46)
            disc(brass,0,-18.88,123,.62)


def pack(j):
    c = [red,'336F84',jade,leather,plum][j]
    w,h = [(27,37),(34,28),(32,39),(33,24),(30,35)][j]
    z = [120,117,118,113,119][j]
    global strap_end
    # Handles and padded shoulder straps return to the back panel.
    for s in (-1,1):
        # Section frames rotate the shoulder pad onto the side of the rib cage.
        path=[(10,20,z+6,0),(11,16,136,0),(12,13,142,0),(12.8,10,145,0),
              (13.2,6,147.2,0),(13.5,2,147.3,0),(13.5,-1,146.15,0),(13.5,-4,144,0),
              (13.5,-7.9,141,.13),(13.5,-10.2,136,.20),(13.8,-11.2,130,.24),(14,-11.6,124,.32),
              (14.2,-11.4,119,.44),(16.4,-9.6,115,.95),(18.8,-5.7,112,1.35),
              (19.8,0,110,1.55),(18.5,6,109,1.8),(15,11,108,2.4),(10,17,108,2.75)]
        rows=[]
        for i,(x,y,level,angle) in enumerate(path):
            q=Vector((s*x,y,level))
            u=Vector((s*cos(angle),sin(angle),max(0,min(1,(i-11)/3))*2.2))
            tangent=Vector(path[min(i+1,len(path)-1)][:3])-Vector(path[max(0,i-1)][:3])
            tangent.x*=s
            normal=tangent.cross(u).normalized()*s
            u=normal.cross(tangent).normalized()*s
            width=1.94 if i<=12 else 1.23
            rows.append([tuple(q+u*(width*signed(cos(a),.48))+normal*(.65*signed(sin(a),.48)))
                         for a in (k*tau/12 for k in range(12))])
        mesh(rows if s==1 else [r[::-1] for r in rows],ink,cap=True)
        for k in (1,5):
            cord(c,[row[k] for row in rows],.17)
        pad(brass,(s*13.9,-12.1,126.2),(4.98,1.52,3.83))
        pad(ink,(s*13.9,-12.79,126.2),(3.75,.93,2.72))
        pad(brass,(s*13.9,-13.22,126.2),(4.1,.48,.54))
    strap_end=len(verts)
    cord(leather if j in (1,2) else ink,[(-6,19,z+h*.45),(-5,19,z+h*.54),(-3,19,z+h*.58),
          (3,19,z+h*.58),(5,19,z+h*.54),(6,19,z+h*.45)],1.13)
    pad(c,(0,21,z),(w,18,h),[.61,.3,.49,.5,.28][j],32)
    if j==0:
        pad('AB3D2F',(0,21,z+16),(29,10.5,6.7),.53)
        pad(ink,(0,22,z+19.2),(31,6.5,3.6),.54)
        for dz in [-10,-7]:
            loop(salt,0,21,z+dz,13.12 if dz==-7 else 12.51,8.7 if dz==-7 else 8.44,.63,p=.61)
        badge(0,30,z+4,2.35,1)
    if j in (1,3):
        pad(navy if j==1 else 'B87449',(0,29.3,z+h*.22),(w+.21,4.6,h*.61),.38)
        pad(salt if j==1 else 'E3A261',(0,31.58,z-h*.01),(w-3,.65,1.12))
        if j==1:
            for i in range(3):
                pad(surf,(0,31.72,z+4+i*2.16),(10-i*2.4,.69,.95))
        else:
            badge(0,31.69,z+5.6,1.86,1)
    if j==2:
        for s in (-1,1):
            pad('315451',(s*16,20,z-3),(7.2,12.4,20),.47)
            pad(leather,(s*16,20,z+4),(7.6,13,5.4))
        pad('658571',(0,29,z-6),(24,7,17))
        pad('B77A49',(0,22,z+18),(37,15,12),.66)
        for s in (-1,1):
            pad(ink,(s*9,22,z+18),(3.17,15.5,12.43),.67)
        badge(0,32.42,z-5,2.2,1)
    if j==4:
        pad('503753',(0,29,z),(26,4,30))
        for x in range(-10,11,5):
            pad('956281',(x,31,z),(2.39,1.92,25),.56)
        for dz in [-11,11]:
            loop(ink,0,21,z+dz,15.06,9.74,.65,p=.27)
        badge(0,32,z+5,1.96,1)
    if j!=4:
        for s in (-1,1):
            x=s*w*.293
            y=[29,31.68,32,31.68][j]
            pad(ink if j!=3 else '683B2D',(x,y,z),(3.3,1.7,h*.72))
            pad(brass,(x,y+.86,z+.2),(4.17,1.3,5.45))
            pad(ink,(x,y+1.41,z+.2),(2.61,.82,3.8))
            pad(brass,(x,y+1.97,z+.2),(3.42,.51,.83))

def coat(j):
    c = ['E4AD46','246074','B94F36','407765',plum,'DFCEAC'][j]
    d = [navy,'173548','663739','203E41','432F4C','956649'][j]
    trim = [salt,surf,corn,salt,'D8997B',navy][j]
    # Scarf folds, with the bottom fold pulled down towards the zip.
    for i in range(3):
        z=144.5+i*2.35
        shell(d if i!=1 else c,[(z-2,10.6,10.7,0,-.45),(z,11.27,11.26,0,-.45),
              (z+2.55,10.52,10.9,0,-.45)],tilt=(-1 if i==1 else 1)*1.32)
    loop(trim,0,-.45,150.33,10.98,11.14,.28,1.32)
    # Piqué plastrons: the y curve follows the chest depth sampled from the source scan.
    def pt(x,z,bias=0):
        y = float(np.interp(z,[88,96,105,114,123,132,138,143,147],[-16.72,-16.65,-15.93,-14.85,-13.7,-12.4,-10.65,-9.6,-9]))
        return (x,y+.016*x*x-bias,z)
    hem = [125,97,111,91,101,117][j]
    def width(z):
        return float(np.interp(z,[90,110,127,137,142,146],[15.4,16.3,15.95,17.1,14.4,9.3]))
    for s in (-1,1):
        def panel(u,v):
            z = hem+(146-hem)*v+([4,0,9,2,5,-4][j]*u)*(1-v)
            x = s*(.33+(width(z)-.33)*u)
            return pt(x,z,.37)
        rows=[[panel(i/12,k/18) for i in range(13)] for k in range(19)]
        mesh(rows if s==1 else [r[::-1] for r in rows], d if j in (0,2,5) else c,False)
        # Turn the plastron onto the side seams, then tuck it into the coat.
        sides=[]
        for row in rows:
            x,y,z=row[-1]
            end=float(np.interp(z,[90,102,115,130,139,145],[19,21.2,19.1,18.6,17.1,11]))
            sides.append([(x,y,z),(s*(abs(x)*.63+end*.37),y+.63,z),
                (s*(abs(x)*.23+end*.77),y+2.6,z),(s*end,y+5.1,z),
                (s*(end+.21),.8,z),(s*(end-.68),5,z),(s*(end-4),9.2,z),(s*8,9,z)])
        mesh(sides if s==1 else [r[::-1] for r in sides],c if j in (0,2,5) else d,False)
        cord(trim,sides[0],.45)
        cord(d,[r[-1] for r in rows],.45)
        cord(trim,rows[0],.45)
        cord(ink,[r[0] for r in rows],.42)
        if j in (1,3,4):
            for z in range(hem+7,138,8 if j==1 else 12):
                cord(d,[pt(s*x,z+(.18*x if j==4 else 0),.55) for x in range(1,16)],.175)
            x,y,z=pt(s*9,hem+12,1.02)
            pad(d,(x,y,z),(10.7,3.8,12.7),.38)
            pad(c,(x,y-1.6,z+3.9),(11.3,1.62,5.75))
            disc(brass,x,y-2.67,z+2.98,.93)
        if j in (2,5):
            cord(trim,[pt(s*x,133+.29*x,1) for x in range(1,16)],.74)
        if j in (0,1,3):
            cord(trim,[pt(s*x,138-.12*x,1.05) for x in range(1,16)],.45)
    back=[]
    for level,y,w in [(hem,14.7,15),(126,15.2,16),(135,15.9,17),
                      (141,14.4,17),(146,12.58,15),(149,9.9,12),(150,6.6,9),(148,2,8)]:
        back.append([(w*u,y-3.8*u**4,level-1.6*u*u) for u in np.linspace(-1,1,25)])
    mesh([row[::-1] for row in back],d if j in (0,2,5) else c,False)
    cord(trim,back[0],.39)
    for k in (0,-1):
        cord(d,[row[k] for row in back],.49)
    for z in range(hem+2,142,4):
        x,y,z=pt(0,z,1)
        pad(brass,(x,y,z),(1.05,.48,1.46))
    badge(*pt(-7,134,1.51),1.37)


def save(name,tile):
    geo=bpy.data.meshes.new(name)
    geo.from_pydata(np.asarray(verts)*.01,[],faces)
    geo.update()
    obj=bpy.data.objects.new(name,geo)
    bpy.context.collection.objects.link(obj)
    geo.materials.append(bpy.data.materials.new('Cais'))
    uv=geo.uv_layers.new()
    for f,k in zip(geo.polygons,pigments):
        f.use_smooth=len(f.vertices)==4
        axis=int(np.argmax(np.abs(f.normal)))
        for ii in f.loop_indices:
            xyz=verts[geo.loops[ii].vertex_index]
            a,b=(xyz[1],xyz[2]) if axis==0 else ((xyz[0],xyz[2]) if axis==1 else (xyz[0],xyz[1]))
            uv.data[ii].uv=((k%8+.5+a/100)/8,1-(k//8+.5-(b-(120 if b>60 else 0))/160)/8)
    geo.calc_loop_triangles()
    np.savez(OUT/f'{tile}.npz',v=np.array(verts),start=strap_end if tile>=24 else 0,
             t=np.array([t.vertices[:] for t in geo.loop_triangles]),
             c=np.array([pigments[t.polygon_index] for t in geo.loop_triangles]))
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=obj
    obj.select_set(True)
    if name.startswith('SK_'):
        rig.select_set(True)
        obj.parent=rig
        obj.matrix_basis=body.matrix_basis.copy()
        obj.modifiers.new('Rig','ARMATURE').object=rig
        names=['pelvis','spine_01','spine_02','spine_03','spine_04','spine_05','neck_01','neck_02']
        groups=[obj.vertex_groups.new(name=n) for n in names]
        levels=[(rig.matrix_world@rig.data.bones[n].head_local).z*100 for n in names]
        print('Bind levels',levels)
        for i,(_,_,z) in enumerate(verts):
            f=float(np.interp(z,levels,range(len(names))))
            a=int(f)
            groups[a].add([i],1-(f-a),'REPLACE')
            if f>a: groups[a+1].add([i],f-a,'REPLACE')
    bpy.ops.export_scene.fbx(filepath=str(OUT/(name+'.fbx')),use_selection=True,
        add_leaf_bones=False,bake_anim=False,mesh_smooth_type='FACE',use_armature_deform_only=False,
        use_mesh_modifiers=False,axis_forward='-Z',axis_up='Y',path_mode='STRIP')
    bpy.data.objects.remove(obj,do_unlink=True)
    verts.clear()
    faces.clear()
    pigments.clear()


for stem,func,base,count in [('SM_Cabeca',crown,8,6),('SM_Extra',accessory,16,6),
                             ('SM_Mochila',pack,24,5),('SK_Roupa',coat,0,6)]:
    for j in range(count):
        func(j)
        save(stem+f'{j+1:02}',base+j)
assert len(palette)<=64
(OUT/'palette.txt').write_text(' '.join(palette))
p=np.array([v.co[:] for v in body.data.vertices])*100
tri=np.array([f.vertices[:] for f in body.data.polygons])
x,y,z=p[tri].mean(axis=1).T
for i,mask in [(32,(x>40)&(z<104)&(y< -14)),(40,(x>0)&(z<10)),(0,(abs(x)<39)&(z>85)&(z<145)&(y<15))]:
    np.savez(OUT/f'body{i}.npz',v=p,t=tri[mask])

