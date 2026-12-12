"""Blender 4.5 / Equipamento da Baía. Dimensões dos desenhos em centímetros."""
from pathlib import Path
import math, json, os
from math import sin,cos,pi,radians as rad
import bpy,bmesh
from mathutils import Vector as V, Matrix, Euler
bpy.ops.wm.read_factory_settings(use_empty=True)
root=Path(__file__).resolve().parent
dst=root/'malhas'
dst.mkdir(exist_ok=True)
glbs=root.parent/'modelos'
glbs.mkdir(exist_ok=True)
colors=dict(ink='212F36',rub='303D43',slate='485961',steel='899795',silver='C1C3B3',cream='EDE1C6',sand='C6AB82',canvas='AD8D65',leather='704435',cognac='9E5A37',rust='A04631',coral='DB6346',red='AE3D33',wine='713632',forest='364E4C',olive='707A58',sage='96A084',petrol='206071',lagoon='397F88',mint='82BBAC',sea='24465F',cobalt='285990',navy='1C364F',gold='C79156',brass='99653E',paper='FBF0D8',black='162327',blue='467DAD')
def linear(k):
    return [((int(colors[k][i:i+2],16)/255+.055)/1.055)**2.4 for i in (0,2,4)]
(dst/'paleta.json').write_text(json.dumps({k:linear(k) for k in colors}))
mats={}
for k in colors:
    m=bpy.data.materials.new(k)
    m.use_nodes=True;m.diffuse_color=(*linear(k),1)
    bs=m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=m.diffuse_color
    bs.inputs['Roughness'].default_value=.82
    bs.inputs['Specular IOR Level'].default_value=.22
    mats[k]=m
def make(c,verts,faces,r=0,p=(0,0,0),rot=(0,0,0),smooth=False):
    me=bpy.data.meshes.new(c)
    me.from_pydata(verts,[],faces)
    bm=bmesh.new();bm.from_mesh(me);bm.normal_update()
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    if r:
        bmesh.ops.bevel(bm,geom=list(bm.verts)+list(bm.edges),offset=r,profile=.5,segments=5,affect='EDGES',clamp_overlap=True)
    for f in bm.faces: f.smooth=bool(r) or smooth
    bm.to_mesh(me);bm.free()
    me.transform(Matrix.Translation(p)@Euler(tuple(map(rad,rot))).to_matrix().to_4x4())
    me.materials.append(mats[c])
    ob=bpy.data.objects.new(c,me)
    bpy.context.collection.objects.link(ob)
    return ob
def rings(c,pts,r=0,p=(0,0,0),rot=(0,0,0),smooth=False,loop=False):
    n=len(pts[0]);l=len(pts)
    faces=[] if loop else [tuple(range(n))[::-1],tuple(range((l-1)*n,l*n))]
    for j in range(l-1+int(loop)):
        for i in range(n):
            a=j*n+i;b=j*n+(i+1)%n
            faces.append((a,b,(b+n)%(n*l),(a+n)%(n*l)))
    return make(c,sum(pts,[]),faces,r,p,rot,smooth)
def panel(c,x,y,z,poly,d,r=.3,rot=(0,0,0)):
    return rings(c,[[(a,t,b) for a,b in poly] for t in (d/2,-d/2)],min(r,d*.48),(x,y,z),rot)
def box(c,x,y,z,w,d,h,r=.35,a=0,rot=None):
    return panel(c,x,y,z,[(-w/2,-h/2),(w/2,-h/2),(w/2,h/2),(-w/2,h/2)],d,min(r,w*.48,h*.48),rot or (0,a,0))
def cyl(c,x,y,z,r,h,axis='z',be=.2,n=40,ry=None,rot=None):
    return rings(c,[[(r*cos(i*2*pi/n),(ry or r)*sin(i*2*pi/n),t) for i in range(n)] for t in (-h/2,h/2)],min(be,h*.46,r*.44),(x,y,z),rot or dict(x=(0,90,0),y=(90,0,0),z=(0,0,0))[axis],True)
def tube(c,points,r,loop=False,n=10):
    pts=list(map(V,points));allrings=[]
    for i,pt in enumerate(pts):
        d=(pts[(i+1)%len(pts) if loop else min(i+1,len(pts)-1)]-pts[i-1 if loop or i else 0]).normalized()
        if not i: u=d.orthogonal().normalized()
        v=d.cross(u).normalized();u=v.cross(d).normalized()
        allrings.append([pt+r*(u*cos(2*pi*j/n)+v*sin(2*pi*j/n)) for j in range(n)])
    return rings(c,allrings,smooth=True,loop=loop)
def loop(c,x,y,z,w,h,r,plane='xz'):
    pts=[]
    for i in range(48):
        t=i*pi/24;a=w*cos(t);b=h*sin(t)
        pts.append((x+a,y,z+b) if plane=='xz' else ((x+a,y+b,z) if plane=='xy' else (x,y+a,z+b)))
    tube(c,pts,r,True)
def clasp(x,y,z,w=3.8,h=3.7,fc='silver',bg='leather'):
    box(fc,x,y,z,w,1.1,h,.45)
    box(bg,x,y-.5,z,w*.69,.42,h*.58,.18)
    box(fc,x,y-.81,z+.42,w*.14,.38,h*.46,.15)
def tile(x,y,z,s=3,b='cream',a='cobalt'):
    box(b,x,y,z,s,.42,s,.2,45)
    box(a,x,y-.215,z,s*.66,.23,s*.66,.1,45)
    box(b,x,y-.36,z,s*.28,.14,s*.28,.06,45)
def cross(x,y,z,s,c='paper'):
    for w,h in [(s,s*.32),(s*.32,s)]:
        box(c,x,y,z,w,.3,h,.115)
        y-=.03
def zipline(x,y,z,w,a=0):
    box('ink',x,y,z,w,.6,.72,.26,a)
    box('steel',x,y-.3,z,w-.6,.18,.16,.06,a)
    x+=w*.35*cos(rad(a));z-=w*.35*sin(rad(a))
    box('silver',x,y-.39,z,1.2,.65,.95)
    box('cognac',x+.31,y-.75,z-1.24,1,.65,2.55,.29,-15)
def handle(x,y,z,w,h,c='rub',r=.9):
    tube(c,[(x-w/2,y,z),(x-w/2,y,z+h*.63),(x-w*.44,y,z+h*.86),(x-w*.34,y,z+h),(x+w*.34,y,z+h),(x+w*.44,y,z+h*.86),(x+w/2,y,z+h*.63),(x+w/2,y,z)],r)
    for s in (-1,1):box(c,x+s*w/2,y,z,3*r,3*r,2*r,.45)
def straps(top=14,bot=-14,y=8,wide=9):
    for s in (-1,1):
        x=s*wide
        box('rub',x,y,0,5.9,3,top-bot+1,1.4)
        section=[(y,top-2),(y+3,top+1),(y+7,top+1.6),(y+10,top+.7),(y+12,top-2),(y+13,top-7),(y+12,-5),(y+11,bot+3),(y+9,bot+1),(y,bot-1)]
        rings('ink',[[(x+i*2.35,v+j*1.41,h+k*1.42) for i,j,k in [(-1,0,0),(1,0,0),(1,a,b),(-1,a,b)]] for (v,h),(a,b) in zip(section,[(.6,-.8),(.3,-1),(0,-1),(-.4,-1),(-1,-.4),(-1,0),(-1,0),(-1,.45),(-.4,1),(0,1)])],.36)
        box('slate',x,y+12.4,top-9,4.2,1.35,7,.6,rot=(4,0,0))
        box('steel',x,y+12,-4,5.2,2,2.1,.42)
        box('ink',x,y+13,-4,3.8,.4,1,.2)
def pouch(x,y,z,w,h,c,f,tab='leather',d=4):
    box(c,x,y,z,w,d,h,min(1.45,d*.42))
    box(f,x,y-d*.43,z+h*.26,w+.16,1.8,h*.41,.85)
    box(tab,x,y-d*.5-1,z+.3,2.45,.78,4,.34)
    cyl('gold',x,y-d*.5-1.45,z-.7,.45,.25,'y')
def star(x,y,z,s):
    for i in range(4):
        panel('gold',x,y,z,[(-s*.23,0),(0,s),(s*.23,0)],.44,.09,(0,i*90,0))
    cyl('ink',x,y-.26,z,s*.26,.4,'y')
    cyl('gold',x,y-.5,z,s*.14,.28,'y')
# Revisão 03. Debrum, presilhas e ferragens, em centímetros.
def seam(c,p,q,step=1.05,r=.105):
    a=V(p);b=V(q);n=max(1,round((b-a).length/step))
    for i in range(n):
        tube(c,[a.lerp(b,(i+.16)/n),a.lerp(b,(i+.84)/n)],r,n=6)
def hem(c,pts,r=.16):
    tube(c,pts,r,n=8)
def stud(x,y,z,c='gold',sz=.34,axis='y'):
    cyl(c,x,y,z,sz,.24,axis,.065,n=12)
def spine(y,wide,top):
    for s in (-1,1):
        x=s*wide
        # Presilha e costura cruzada no ombro
        box('rub',x,y+12.28,top-13.25,4.87,1.66,1.6,.53)
        for t in (-1,1):
            seam('steel',(x-1.42,y+13.22+.12*t,top-9-1.82*t),(x+1.42,y+13.22-.12*t,top-9+1.82*t),.83,.083)
        seam('slate',(x+1.45*s,y+12.5,-1.7),(x+1.45*s,y+12.08,-3.15),.75,.12)
def details(k):
    if k=='mareta':
        spine(8.5,9,16)
        # Bainha da pala e foles do bolso de lona
        seam('sand',(-7,-12.39,8.05),(7,-12.39,8.05),1.18,.107)
        for s in (-1,1):
            x=s*9
            box('cognac',x,-13.27,12.42,3.8,.82,1.65,.39)
            for z in [8.98,10.48,14.18]:stud(x,-13.35,z,'wine',.265)
            stud(x,-13.66,3.43,'gold',.31)
            seam('sand',(1.83*s,-14.5,-4.88),(9.4*s,-14.5,-4.88),1.11,.115)
            hem('wine',[(s*9.39,-13.9,-6.45),(s*9.39,-13.9,-11.93),(s*9,-13.91,-12.82),(s*8.15,-13.93,-13.16),(s*1,-13.93,-13.16)],.195)
            seam('cognac',(s*8.6,-14.03,-6.87),(s*8.6,-14.03,-12.05),1,.128)
            # Ponta enrolada da manta, em duas camadas
            for xx in (14.63,15.46):
                loop('lagoon',s*xx,-2,19,5.77,5.77,.135,'yz')
            box('leather',17.5*s,-1,-5.7,.76,3.5,6.4,.36)
            stud(17.91*s,-1,-7.12,'gold',.45,'x')
        box('cognac',-6.1,-14.06,-10.77,3.32,.42,1.79,.2)
        for xx in [-6.7,-5.6]:box('sand',xx,-14.32,-10.77,.51,.17,1.08,.08,27)
    elif k=='bica':
        def face(x,z,y=-8.54):
            a=rad(6)
            return (x*cos(a)-z*sin(a),y,-2+x*sin(a)+z*cos(a))
        # Ponto corrido e um segundo cursor, ligeiramente rodado
        for s in [-1,1]:
            seam('cognac',face(-12,s*3.09),face(12,s*3.09),.985,.09)
            seam('cognac',face(12.38*s,-2.61),face(12.38*s,2.61),.929,.096)
            stud(s*14.64,-3.05,-2.2,'gold',.36)
            box('cognac',s*16.31,0,5,1.91,4.46,2.48,.46)
            stud(s*16.35,-2.28,5,'gold',.34)
        for x in [-12,12]:
            stud(*face(x,0,-8.73),'brass',.33)
        box('brass',*face(5.88,0,-9.01),1.18,.66,.97,.28,-6)
        box('leather',*face(5.36,-1.12,-9.28),.92,.56,2.38,.26,19)
        stud(*face(5.18,-1.6,-9.58),'gold',.218)
        # Porta-passe no reverso
        box('cognac',0,6.18,-7,19,1,9,.48)
        box('cream',-1,6.65,-4.85,13,.4,6,.18,-4)
        box('petrol',-1,6.9,-2.96,12.9,.18,.89,.09,-4)
        box('leather',0,6.99,-8.25,19,.58,6.5,.28)
        seam('canvas',(-8.1,7.27,-10.55),(8.1,7.27,-10.55),1,.095)
        for s in [-1,1]:
            seam('canvas',(s*8.35,7.27,-10.35),(s*8.35,7.27,-5.71),.9,.095)
        hem('leather',[(-10,-7.41,-12.08),(-4,-7.41,-12.08),(5,-7.41,-12.08),(10,-7.41,-12.08)],.18)
    elif k=='vazante':
        spine(8,7.4,16)
        # Costuras soldadas acompanham a curvatura do saco
        for s in (-1,1):
            for x in [9.44,10.05]:
                y=-10*math.sqrt(1-(x/14.4)**2)
                hem('rust',[(s*x,y,-11.36),(s*x,y,14.82)],.116)
            box('wine',s*13.93,-1.2,9,1.51,5.46,11, .72)
            box('rub',s*14.52,-1.2,11.74,1.15,3.1,14.8,.54)
            box('slate',s*14.98,-1.2,9,1.14,4.49,4.85,.56)
            box('black',s*15.54,-1.2,9,.34,2.77,2.53,.145)
            box('steel',s*15.76,-1.2,9,.28,2.79,.63,.127)
            loop('rust',s*15.46,0,21,2.17,2.17,.23,'yz')
        for z in [-16.98,-16.24]:loop('slate',0,0,z,14.81,10.42,.156,'xy')
        for i in range(7):
            w=2 if i%3==0 else .97
            x=7.68-w/2
            y=-10*math.sqrt(1-(x/14.4)**2)
            box('cream' if i%3==0 else 'wine',x,y,-7.5+i*1.55,w,.31,.33,.13,rot=(0,0,21))
        for i in [-1,1]:box('steel',i*.66,-11.92,12,.29,.19,1.46,.09)
        box('ink',0,-10.33,8.14,3.3,1.18,3.62,.52)
        seam('slate',(-1.5,-10.95,7.45),(1.5,-10.95,7.45),.74,.116)
    elif k=='giro':
        spine(9,9,15)
        # Bolso de documentos, debrum e guia de entrega
        for s in [-1,1]:
            seam('blue',(s*11.83,-13.54,-4.06),(s*11.83,-13.54,-10.56),1,.111)
            box('navy',s*12,-12.45,10.42,4.83,1.12,4.8,.54)
            for t in [-1,1]:
                seam('steel',(s*12-1.38,-13.12,10.42+t*1.39),(s*12+1.38,-13.12,10.42-t*1.39),.72,.1)
            box('sea',s*17.9,-1,-6.37,1.2,15.8,11.37,.56)
            box('cobalt',s*18.45,-1,-6.89,.55,14.06,9.28,.26)
            box('navy',s*18.52,-1,-2.86,.8,14.37,1.09,.34)
            box('mint',s*18.87,-5.37,-2.84,.49,1.55,1.27,.23)
        seam('blue',(-11.49,-13.53,-11),(11.49,-13.53,-11),1.05,.11)
        box('sea',0,-12.68,11,13.3,.77,5.68,.37)
        box('cream',0,-13.07,11.11,11.98,.32,4.36,.15)
        box('mint',-4.58,-13.29,11.11,2.4,.17,4.3,.08)
        for i,w in enumerate([5.96,4.46,6.83]):
            box('sea',-2.27+w/2,-13.29,12.13-1.04*i,w,.164,.46,.075)
        box('coral',4.76,-13.32,12.02,1.22,.19,1.18,.09)
    elif k=='oficina':
        spine(8,9,15)
        # Moldura de cobre e discretos entalhes no mostrador
        for s in (-1,1):
            for t in (-1,1):
                box('brass',s*14.33,-9.36,t*15.12,4.28,.81,4.68,.39)
                box('gold',s*14.33,-9.81,t*15.12,3.59,.34,3.92,.16)
                stud(s*14.33,-10.02,t*15.12,'leather',.43)
                stud(s*5.49,-10.11,t*12.69,'leather',.28)
                box('brass',s*16.67,0,t*15.1,.95,14.76,3.98,.45)
                for yy in (-5.63,5.63):stud(s*17.22,yy,t*15.1,'gold',.38,'x')
            box('rub',s*16.45,0,1.7,1.33,10.9,5.38,.65)
            box('brass',s*16.98,0,1.7,.72,9.76,4.18,.34)
            box('leather',s*17.33,0,1.7,.49,7.5,2.34,.24)
            box('gold',s*17.71,0,1.74,1.04,8.38,1.06,.5)
        for i in range(16):
            if i%4==0:continue
            t=i*pi/8
            box('sand',5.49*sin(t),-11.04,5.49*cos(t),.27,.24,.92 if i%2==0 else .6,.1,i*22.5)
        for x in [-3.8,3.8]:
            stud(x,-9.65,9.85,'gold',.32)
            stud(x,-9.65,-9.85,'gold',.32)
        for i in range(5):cyl('slate',(i-2)*1.44,0,23,1.37,.62,'x',.15,n=16)


def build(k):
    if k=='mareta':
        straps(16,-15,8.5)
        box('wine',0,0,-1,31,19,39,5)
        box('rust',0,-.8,.4,31.5,19,37,5)
        box('leather',0,-.1,-17.4,31.2,19.5,7.5,3.3)
        box('coral',0,-8,11,30,8.7,12.5,3.6)
        box('leather',0,-11.7,6.6,25,1.45,1.6,.7)
        pouch(0,-11,-7,21,15,'rust','coral',d=6)
        for s in [-1,1]:
            x=s*9
            box('leather',x,-12.55,9,3.25,1.5,13,.68)
            clasp(x,-13.33,6.3,4,3.6,'gold')
            box('cognac',x,-13.14,3.5,2.5,1.1,3,.52)
            pouch(15*s,-1,-7,5,14,'leather','cognac',d=11)
        cyl('forest',0,-2,19,5.8,36,'x',.9)
        for s in [-1,1]:
            cyl('lagoon',s*17.84,-2,19,4.85,.85,'x',.36)
            loop('forest',s*18.28,-2,19,3.25,3.25,.36,'yz')
            cyl('petrol',s*18.3,-2,19,1.65,.3,'x')
            cyl('leather',s*9,-2,19,6.13,3.3,'x')
        tile(0,-12.53,10.2,3.8,'cream','petrol')
        handle(0,6,16,10,5)
    elif k=='bica':
        box('leather',0,0,-7,32,12.5,20,5)
        box('canvas',0,-1,-6,32,13.2,18.8,5.3)
        box('sand',0,-6,-2,30,5,11,2.45,-6)
        zipline(0,-8.56,-2,23,-6)
        tile(-10,-7.61,-10,2.75,'leather','cream')
        for s in [-1,1]:
            box('cognac',s*15,0,-4,3.2,6,13,1.3,s*12)
            loop('gold',s*16.1,0,2,2.4,2.3,.52,'yz')
        panel('leather',0,0,0,[(-17,3),(-17,14),(-13,19),(10,22),(16.8,16),(17,3),(15.6,3),(15.2,15),(9.5,20),(-12,17),(-15.4,13),(-15.5,3)],4,.48)
        box('brass',16.26,0,9,2.4,5,2,.48)
    elif k=='vazante':
        straps(16,-14,8,7.4)
        cyl('coral',0,0,0,14.4,39,be=3,n=48,ry=10)
        cyl('rub',0,0,-16,14.8,8,be=2,ry=10.4)
        cyl('wine',0,0,-11.7,14.53,1.25,ry=10.15)
        box('rust',0,0,18,29,13,7,3)
        cyl('coral',0,0,21,3.6,31,'x',1)
        for s in [-1,1]:cyl('rub',s*14.1,0,21,3.74,2.1,'x')
        box('ink',0,-5.5,16,4,10,12,1.2)
        box('slate',0,-10,12,5.8,2.9,5,.9)
        box('ink',0,-11.47,12,3,.8,2.4)
        box('cream',0,-10.07,-2,9,.6,8,.28)
        for i in range(3):box('rust',0,-10.45,-4+i*2,5.4,.33,.79,.15,-12)
    elif k=='giro':
        straps(15,-13,9)
        box('navy',0,0,0,36,21,35,3.5)
        box('cobalt',0,-1,0,35.8,21,30,2.8)
        box('sea',0,-.5,14.5,37,22.6,7,2.5)
        box('blue',0,-11.4,11,34,2.6,9,1.2)
        for s in [-1,1]:
            x=s*12
            box('ink',x,-12.1,5,3.1,1.9,13,.6)
            clasp(x,-13.1,5.4,4,4,'slate','ink')
            box('mint',17.95*s,-1,1,1.1,19,2,.5)
        box('navy',0,-11,-6,28,5,14,2)
        zipline(0,-13.5,-2,24)
        for x in [-3.5,2.5]:box('cream',x,-13.65,-8,3.4,.54,6.8,.25,28)
        handle(0,3,18,11,4)
    elif k=='oficina':
        straps(15,-14,8)
        box('leather',0,0,0,33,18,36,3.2)
        for i in range(5):box('cognac' if i%2==0 else 'brass',6*(i-2),-9,0,5.97,1.2,32,.56)
        for s in [-1,1]:
            box('ink',0,0,s*15,34,19,6,2.3)
            box('gold',0,-.4,s*12.7,33.5,19.4,1.2,.55)
            box('rub',s*11,-9.6,0,3.4,1.7,34,.78)
            clasp(s*11,-10.6,8,4.5,6,'gold','rub')
            for z in [15,-15,-9]:cyl('gold',s*11,-10.6,z,.6,.42,'y')
        cyl('brass',0,-9.9,0,7.1,1.3,'y')
        cyl('navy',0,-10.6,0,6.35,.8,'y')
        star(0,-11.1,0,5.6)
        handle(0,0,18,12,5,'ink',1.25)
    elif k in ['lota','barra','turno','cabrestante','azulejo']:
        idx=['lota','barra','turno','cabrestante','azulejo'].index(k)
        main=['olive','coral','slate','petrol','navy'][idx]
        trim=['forest','wine','ink','navy','cobalt'][idx]
        patch=['sage','rust','olive','lagoon','blue'][idx]
        belt=['leather','rub','rub','leather','cream'][idx]
        arm=[(19,-22),(21,-15),(21,3),(18,8),(16.7,19),(10,22),(8,21)]
        back=arm+[(6,18),(0,17),(-6,18)]+[(-x,z) for x,z in reversed(arm)]
        panel(main,0,10,0,back,4,1.65)
        panel(trim,0,12,0,[(-18,1),(18,1),(16,10),(-16,10)],1.9,.9)
        box(trim,0,11,-18.5,38,4,5,1.55)
        for s in [-1,1]:
            x=12.4*s
            # Alças acolchoadas e cava livre
            box(trim,x,0,20,8.75,23,4.7,2.2,s*10)
            box(patch,x,0,21,7.85,15,4.1,1.94,s*10)
            box(trim,x,-9,16,8.2,6,9,2,s*5)
            if idx in [0,1,4]:
                cut=[(.47,6 if idx==1 else 0),(.47,-21),(2,-22)]
            else:cut=[(6,10),(.1,9),(.1,-21),(1,-22)]
            panel(main,0,-10,0,[(s*a,b) for a,b in arm+cut],5.4,1.65)
            box(trim,s*19.5,0,-9,4.5,21,21,2.15,rot=(0,-s*3,0))
            for z in [-15,-5]:
                box(belt if idx!=4 else patch,21.5*s,0,z,1.6,20,3.8,.72)
                box('rub',22.4*s,-1,z,1.56,4.4,4.25,.62)
                box('steel',23.22*s,-1,z,.66,1.6,3,.3)
            box(trim,10*s,-10,-20,18.8,5.75,4,1.58)
            if idx in [0,4]:
                tube(belt,[(s*9,-11.5,21),(s*6,-12.78,14),(s*.65,-12.86,0),(s*.65,-12.86,-20)],.65)
            if idx in [2,3]:
                box('rub',s*12.3,-12.5,13,5.5,2.1,13,.95,s*5)
                clasp(s*12.3,-13.75,14,6,4,'steel','ink')
                box('ink',s*12.3,1,23.12,6,3.6,.93,.43)
            if idx==0:
                pouch(s*10,-13.8,-11,14,12,'forest','olive',d=4.8)
                box('sage',s*11,-12.9,6.6,10,2.1,6.5,.97)
                box('forest',s*11,-14,8,9,.64,1,.28)
                cyl('brass',s*11,-14.22,5.6,.55,.3,'y')
            elif idx==1:
                panel('coral',0,-13,0,[(a*s,b) for a,b in [(2,-17),(18,-17),(19,1),(14,17),(10,18),(2,5)]],5,2.38)
                box('cream',s*11,-15.52,9,6,.86,6.5,.4)
                box('rust',s*11,-15.89,9,6,.32,1,.15)
                box('rust',s*10.4,12,0,17,5,29,2.45)
            elif idx==4:
                pouch(s*11,-13,-10,13,11,'cobalt','navy',d=3.6)
                box('cream',s*10,-13.02,-.6,18.97,1.38,4.6,.64)
                for j in range(4):tile(s*(3.25+j*4.52),-13.93,-.62,2.85,'cobalt','cream')
                box('cobalt',s*12,-12.7,9,7.4,1.63,9,.79)
                tile(s*12,-13.64,9,4.4,'cream','cobalt')
                box('cognac',s*12.6,-7.4,21.6,7,3.6,2.6,.88,s*10)
        if idx==0:
            for z in [-1,-5,-9,-13,-17]:cyl('brass',0,-13.4,z,.75,.6,'y')
        elif idx==1:
            for z in [-12,0]:
                box('ink',0,-15.83,z,39,2.25,3.5,.97)
                clasp(0,-17,z,6,4.4,'slate','black')
                box('ink',0,14.4,z,38,1.8,3.5,.85)
        elif idx==2:
            box('rub',0,-13,0,34,4,20,1.95)
            for z in [0,4,8]:
                box('slate',0,-15,z,32,1,2.64,.45)
                for x in range(-12,13,4):box('ink',x,-15.55,z,.5,.5,2.5,.24)
            box('ink',0,-13,-14,39,4,9,1.58)
            for x in [-12,0,12]:pouch(x,-16.2,-11,11,15,'forest','olive','rub',6)
            tile(-10,-16.25,5,4.6,'sand','forest')
        elif idx==3:
            panel('navy',0,-13,0,[(-14,-16),(-18,1),(-13,10),(13,10),(18,1),(14,-16),(0,-20)],5,2.2)
            for i,z in enumerate([6,-.5,-7,-13.5]):
                w=[13,16,15,13][i]
                panel('lagoon' if i==0 else 'petrol',0,-15.4,0,[(-w,z+3.1),(w,z+3.1),(w-1,z-1.6),(0,z-4.2),(-w+1,z-1.6)],3.3,1.44)
            for s in [-1,1]:
                box('cognac',s*16,-15.7,-8,2.1,2.7,17,1,s*11)
                for z in [0,-14]:cyl('gold',s*(17.5 if z==0 else 15),-17,z,.58,.47,'y')
            tile(0,-17.35,5.4,4.8,'cream','petrol')
        elif idx==4:
            for z in [-6,-11,-16]:clasp(0,-13.4,z,4.5,2.5,'gold','navy')
            for j in range(7):tile((j-3)*4.9,13.1,5,3,'cream','cobalt')
    elif k=='facho':
        cyl('rub',0,0,0,3.2,15,be=.55)
        cyl('slate',0,0,-6.8,3.48,2.4,be=.42)
        cyl('ink',0,0,7,4.35,5,be=.72)
        cyl('rust',0,0,8.75,4.6,2.88,be=.45)
        for z in [6.9,8.1]:cyl('coral',0,0,z,4.72,.46)
        cyl('ink',0,0,10.12,4.35,.76)
        cyl('silver',0,0,10.45,3.86,.42)
        cyl('paper',0,0,10.64,3.13,.25)
        for i in range(16):
            t=i*pi/8
            cyl('ink',3.14*cos(t),3.14*sin(t),-1.6,.24,7.44,n=12)
        box('black',0,-3.11,3,2.7,.95,3,.44)
        box('coral',0,-3.65,3,1.97,.45,1.94,.2)
        loop('rub',0,0,-8,.98,1.22,.31)
    elif k=='volta':
        for i in range(6):
            loop('sand' if i%2 else 'canvas',0,(i%3-1)*2.1,0,7.4+2.25*(i//3),15+2.25*(i//3),1.12)
        for i in range(3):
            loop('sand',0,-5-i*.45,0,6.3-i*2.08,13.4-1.85*i,1.08)
        for z in [-2,1.8]:
            box('forest',0,-1.7,z,22.5,13,3.7,1.7)
            box('olive',0,-8.07,z,19.5,1.3,1.95,.58)
        tile(0,-8.85,0,4.4,'cream','forest')
        tube('canvas',[(8,0,-3),(8,0,-8),(7.5,-1,-12),(9,-3,-15),(12,-4,-16),(14,-4,-15),(14,-4,-11),(13,-4,-8)],1.05)
        cyl('rust',13.28,-4,-8.1,1.19,3.5,rot=(0,-16,0))
    elif k=='fonia':
        box('ink',0,0,0,10,5.9,17,1.35)
        box('petrol',0,-.4,-.14,9.76,6,14.4,1.25)
        box('slate',0,-3.2,3.5,8.3,1.4,5,.65)
        box('black',0,-3.82,3.5,7.4,.74,4.1,.35)
        box('mint',0,-4.18,3.5,6.6,.19,3.2,.09)
        for i in range(4):box('forest',-2.37+i*.83,-4.3,3.35+i*.21,.48,.14,.53+i*.42,.065)
        for i in range(6):box('ink',0,-3.46,-5.64+i*.99,7,.54,.56,.255)
        box('coral',-5,0,2,1.4,3.08,5,.68)
        cyl('black',-3,0,9,1.33,3)
        cyl('rub',-3,0,14.35,.81,9.5,be=.35)
        cyl('rub',2.52,0,9.12,1.62,2.73,be=.38)
        cyl('coral',2.52,0,10.48,1.39,.4)
        box('rub',0,3,1,4,1.7,10,.79)
    elif k=='macaco':
        box('forest',0,0,-1,35,15,19,3)
        box('olive',0,0,5,35.6,15.8,8,2.2)
        box('ink',0,0,1.46,36,16,1.6,.75)
        handle(0,0,9,13,4,'rub',1.33)
        for s in [-1,1]:
            for z in [-8.35,6.83]:
                box('rub',15*s,0,z,6.8,16.3,5.29,1.75)
                cyl('steel',15*s,-8.22,z,.64,.41,'y')
            clasp(s*9.5,-8.31,1.5,4.6,6.7,'gold','rub')
            for z in [-6,-3.6]:
                box('sage',s*9.3,-7.56,z,7,.41,.82,.2)
        cyl('ink',0,-7.66,-3.07,4,.78,'y')
        for i in range(8):
            a=pi*i/4
            box('sand',2.47*sin(a),-8.09,-3.07+2.47*cos(a),.92,.47,1.5,.22,i*45)
        loop('sand',0,-8.32,-3.07,1.83,1.83,.77)
    elif k=='navegante':
        cyl('brass',0,0,0,6.2,2.9,'y',.57,64)
        cyl('navy',0,-1,0,6.34,1.35,'y',.45,64)
        cyl('cream',0,-1.68,0,5.6,.53,'y',.25,64)
        loop('gold',0,-1.82,0,5.82,5.82,.33)
        for i in range(32):
            a=i*pi/16
            box('sea',4.97*sin(a),-1.99,4.97*cos(a),.171,.15,.83 if i%4==0 else .44,.07,i*11.25)
        for i in range(8):panel('sea' if i%2==0 else 'gold',0,-2.14,0,[(-.78,0),(0,4.2 if i%2==0 else 3),(.78,0)],.23,.07,(0,45*i,0))
        for i in range(2):panel('coral' if i==0 else 'steel',0,-2.36,0,[(-.58,0),(0,4.6),(.58,0)],.26,.08,(0,29+180*i,0))
        cyl('gold',0,-2.64,0,.68,.44,'y')
        cyl('gold',0,0,6.31,1.31,1.6,be=.31)
        loop('brass',0,0,8.5,1.85,1.88,.48)
        tile(0,1.59,0,5,'navy','gold')
    elif k=='cantaro':
        box('olive',0,0,0,14,9,18,4.2)
        box('forest',0,0,-6.8,14.2,9.3,5,2.38)
        cyl('sage',0,0,9,3.8,2.24,be=.66)
        cyl('ink',0,0,10.96,3.29,2.43,be=.45)
        for i in range(24):
            t=i*pi/12
            cyl('rub',3.24*cos(t),3.24*sin(t),11,.18,1.71,n=10)
        box('leather',0,0,0,14.77,9.74,4,1.84)
        box('cognac',0,-4.75,0,7,.6,3,.29)
        for s in [-1,1]:cyl('gold',s*2.52,-5.1,0,.42,.29,'y')
        loop('brass',5.5,0,7.86,1.5,1.94,.39)
    elif k=='penso':
        # Algodão enrolado sobre si próprio e ponta solta com bainha
        cyl('cream',0,0,0,4.52,8.6,be=.31,n=64)
        for side in (-1,1):
            cyl('sand',0,0,side*4.29,4.27,.09,be=.04,n=64)
            pts=[]
            for j in range(260):
                a=j*.173;r=.18+j*.01585
                pts.append((r*cos(a),r*sin(a),side*(4.32+.036*sin(3*a))))
            tube('paper',pts,.258,n=8)
        route=[]
        for j in range(83):
            a=rad(-50+320*j/82)
            route.append((4.59*cos(a),4.59*sin(a),cos(a),sin(a),0))
        for x,y,t,z in [(.6,-4.59,0,0),(1.6,-4.57,3,0),(2.6,-4.41,12,-.1),(3.8,-3.93,24,-.26),(4.9,-3.38,23,-.52),(5.9,-3.14,4,-.78),(6.9,-3.18,-10,-1),(7.7,-3.51,-28,-1.2),(8.2,-3.89,-38,-1.32)]:
            route.append((x,y,sin(rad(t)),-cos(rad(t)),z))
        def weave(h,d):return [(x+nx*d,y+ny*d,z+h) for x,y,nx,ny,z in route]
        rings('cream',[[a,b,c,d] for a,b,c,d in zip(weave(-4.25,-.17),weave(-4.25,.17),weave(4.25,.17),weave(4.25,-.17))],.075)
        for s in (-1,1):
            tube('paper',weave(s*4.11,.16),.14,n=6)
            tube('lagoon',weave(s*3.78,.17),.062,n=6)
            tube('sand',weave(s*3.53,.17),.05,n=6)
        for i in range(-9,10):tube('paper',weave(i*.345,.151),.052,n=5)
        for j in range(9):
            b=weave(0,.17)[-1]
            tube('sand',[(b[0]-.21,b[1]+.17,b[2]-3.6+j*.87),(b[0]-.21,b[1]+.17,b[2]-3.17+j*.87)],.062,n=6)
        # Cinta de papel estreita em torno do rolo
        cyl('rust',0,0,0,4.86,3.8,be=.14,n=64)
        for h in [-1.57,1.57]:cyl('coral',0,0,h,4.89,.16,be=.058,n=64)
        cross(0,-4.955,0,2.45)
        for x in [2.28,3.25]:
            box('steel',x,-4.99,.2,.39,.39,1.66,.14,rot=(0,0,10))
            for z in [-.42,.83]:cyl('silver',x,-5.22,z,.18,.16,'y',n=14)
        box('silver',2.76,-5.07,.2,1.28,.21,.65,.1)
    elif k=='lata':
        box('brass',0,0,0,15,4.7,9,2.3)
        box('gold',0,-1.85,0,15.2,1.5,9.2,.74)
        box('petrol',0,-2.45,0,14.42,.84,8.48,.41)
        box('cream',-.8,-2.93,0,11,.34,6.24,.15)
        panel('petrol',-1,-3.17,0,[(-4,0),(-2.6,1.3),(-1,1.6),(1,1.2),(2.3,.4),(4,1.7),(3.68,0),(4,-1.7),(2.3,-.4),(1,-1.2),(-1,-1.6),(-2.6,-1.3)],.27,.12)
        cyl('paper',-3.54,-3.31,.35,.36,.19,'y')
        for i in range(3):box('lagoon',-1.54+i*.85,-3.33,0,.34,.18,1.53,.08,18)
        loop('silver',5.12,-3.33,0,1.02,1.85,.32)
        cyl('silver',5.12,-3.31,1.7,.58,.76,'y')
        box('coral',0,0,0,14.95,4.99,3,1.36)
    elif k=='socorro':
        box('wine',0,0,0,22,10,16,3.3)
        box('red',0,-1.4,0,22,9,15.92,3.25)
        box('ink',0,-2,0,22.26,1.53,15.96,.72)
        box('coral',0,-5.94,0,13,1.12,11,.53)
        cross(0,-6.55,0,8.36)
        for s in [-1,1]:
            box('wine',8.55*s,-4.96,0,1.62,1.85,12,.78)
            box('silver',2*s,-2,8,2.5,1.59,1.15,.42)
            box('sand',3.65*s,-2.1,8.84,4.53,1.33,.79,.34,-13*s)
            box('rub',6*s,5,0,3.46,2.5,13,1.1)
        handle(0,1,7,9,3.5,'wine',.81)
        for s in (-1,1):
            for i in range(-4,5):box('sand',s*8.55,-5.89,i*1.04,.17,.14,.56,.06)
            loop('brass',s*4.75,-2.14,9.21,.66,.43,.13)
        for i in range(3):box('cream',i*.66-1,-6.47,-4.33,.32,.28,.62,.11,22)
    elif k=='bule':
        cyl('sea',0,0,0,5.27,24,be=1.26,n=64)
        cyl('rub',0,0,-10.97,5.51,2.53,be=.65)
        cyl('gold',0,0,9.12,5.4,1.78,be=.39)
        cyl('navy',0,0,12.77,5.51,6.86,be=.96)
        cyl('cream',0,0,10.14,5.53,.57)
        for z in [-6,-.3]:cyl('cream',0,0,z,5.31,.45,n=64)
        for i in range(10):
            t=i*pi/5
            for c,w,d in [('cream',2.24,5.3),('cobalt',1.45,5.52),('cream',.61,5.74)]:
                box(c,d*sin(t),-d*cos(t),-3.15,w,.34,w,.16,rot=(0,45,i*36))
        tube('cognac',[(4,0,7),(7,0,7),(8.4,0,6),(8.7,0,4),(8.7,0,-5),(8.2,0,-6.8),(7.2,0,-7.43),(4,0,-7.43)],.97)
        for z in [7,-7.43]:box('brass',5.3,0,z,2.26,3.5,2.95,.84)
        # Grão de café estampado no esmalte, ranhura curva em latão
        cyl('gold',0,-5.28,4.35,1.58,.44,ry=2.23,rot=(90,-24,0))
        tube('navy',[(-.78,-5.53,6.12),(-.74,-5.53,5.55),(-.52,-5.53,4.85),(.44,-5.53,4),(.77,-5.53,3.38),(.81,-5.53,2.61)],.134)
        for i in range(32):
            a=pi*i/16
            cyl('sea',5.49*cos(a),5.49*sin(a),14.02,.105,1.93,n=8)
    else: return False
    return True
def export(k):
    bpy.ops.object.select_all(action='SELECT')
    bpy.context.view_layer.objects.active=bpy.context.selected_objects[0]
    bpy.ops.object.join()
    ob=bpy.context.object;ob.name='SM_'+k
    mesh=ob.data
    centre=sum((V(c) for c in ob.bound_box),V())/8
    mesh.transform(Matrix.Scale(.01,4)@Matrix.Translation(-centre))
    uv=mesh.uv_layers.new(name='Surface')
    mesh.update()
    for f in mesh.polygons:
        a,b=[(1,2),(0,2),(0,1)][max(range(3),key=lambda j: abs(f.normal[j]))]
        for j in f.loop_indices:
            p=mesh.vertices[mesh.loops[j].vertex_index].co
            uv.data[j].uv=p[a]*4,p[b]*4
    mod=ob.modifiers.new('Planos','WEIGHTED_NORMAL');mod.weight=85;mod.keep_sharp=True
    bpy.ops.object.modifier_apply(modifier=mod.name)
    bpy.context.view_layer.update()
    bpy.ops.export_scene.fbx(filepath=str(dst/(ob.name+'.fbx')),use_selection=True,axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE',add_leaf_bones=False)
    bpy.ops.export_scene.gltf(filepath=str(glbs/(k+'.glb')),use_selection=True,export_format='GLB',export_yup=True)
    print('BAIA_OK',k,ob.dimensions[:])
    bpy.ops.object.delete()
for item in json.loads((root/'inventario.json').read_text(encoding='utf-8-sig')):
    k=item['id']
    if os.getenv('PECAS') and k not in os.environ['PECAS'].split(','):continue
    if build(k):
        details(k)
        export(k)
