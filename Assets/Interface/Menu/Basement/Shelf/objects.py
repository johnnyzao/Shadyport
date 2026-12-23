"""The objects of the SHELF page as approved on 2026-12-22, in full detail. build.py bakes them into the light ones.

Metres, the wall is the plane Y = WY and the reader looks along +Y. SETS holds the parts of each object by name.
"""
import bpy, bmesh, math, os, random
from mathutils import Vector, Matrix, noise
HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/') + '/'
SRC = HERE + 'source/'; A = HERE + '../../../../'
D = bpy.data; S = bpy.context.scene; sin, cos, pi = math.sin, math.cos, math.pi; rnd = random.Random(3)
WY = 4.10; ZU, ZL = 1.36, .90
LAY = [dict(po='dust-top.png', W=1.86, H=.27), dict(po='dust-low.png', W=1.86, H=.38)]


def mat(n, col=(.5, .5, .5), rough=.5, metal=0):
    m = D.materials.new(n); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*col, 1); b.inputs['Roughness'].default_value = rough; b.inputs['Metallic'].default_value = metal; return m


def worn(n, col, rough=.5): return noisy(mat(n, col, rough), 60, .2)


def box(c, s, m, bev=.004, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(size=1, location=c, rotation=rot); o = bpy.context.object; o.scale = s
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True); o.data.materials.append(m)
    if bev:
        b = o.modifiers.new('b', 'BEVEL'); b.width = bev; b.segments = 2; b.limit_method = 'NONE'; o.data.shade_smooth(); o.modifiers.new('w', 'WEIGHTED_NORMAL')
    return o


def tube(a, b, r, m):
    a, b = Vector(a), Vector(b); bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=(b - a).length, location=(a + b) / 2, vertices=20)
    o = bpy.context.object; o.rotation_euler = (b - a).to_track_quat('Z', 'Y').to_euler(); o.data.materials.append(m); o.data.shade_smooth(); return o


# ---- the scene of the approved picture
def img(m,f,gain=1,alpha=False,cs='sRGB'):
    t=m.node_tree;i=t.nodes.new('ShaderNodeTexImage');i.image=D.images.load(SRC+f,check_existing=True);i.image.colorspace_settings.name=cs;i.extension='EXTEND';q=t.nodes.new('ShaderNodeVectorMath');q.operation='SCALE';q.inputs['Scale'].default_value=gain;t.links.new(i.outputs[0],q.inputs[0]);t.links.new(q.outputs[0],t.nodes['Principled BSDF'].inputs['Base Color'])
    if alpha:t.links.new(i.outputs[1],t.nodes['Principled BSDF'].inputs['Alpha'])
    return m
def picmat(n,f,rough=.6,gain=1,alpha=False):return img(mat(n,(1,1,1),rough),f,gain,alpha)
def noisy(m,scale,amt,dist=.001):
    t=m.node_tree;N,L=t.nodes.new,t.links.new;tc=N('ShaderNodeTexCoord');a=N('ShaderNodeTexNoise');a.inputs['Scale'].default_value=scale;a.inputs['Detail'].default_value=8;L(tc.outputs['Object'],a.inputs[0]);b=N('ShaderNodeBump');b.inputs['Strength'].default_value=amt;b.inputs['Distance'].default_value=dist;L(a.outputs[0],b.inputs['Height']);L(b.outputs[0],t.nodes['Principled BSDF'].inputs['Normal'])
    r=N('ShaderNodeMapRange');v=t.nodes['Principled BSDF'].inputs['Roughness'].default_value;r.inputs[1].default_value=.3;r.inputs[2].default_value=.7;r.inputs[3].default_value=max(.03,v-.1);r.inputs[4].default_value=v+.14;L(a.outputs[0],r.inputs[0]);L(r.outputs[0],t.nodes['Principled BSDF'].inputs['Roughness']);return m
def mesh(vs,fs,m,smooth=True,uv=None):
    me=D.meshes.new('m');me.from_pydata(vs,[],fs);me.materials.append(m)
    if uv:
        l=me.uv_layers.new(name='UVMap')
        for k in me.loops:l.data[k.index].uv=uv[k.vertex_index]
    if smooth:me.shade_smooth()
    o=D.objects.new('m',me);S.collection.objects.link(o);return o
def quad(w,h,m,n=1,f=None):
    """Upright card in XZ facing -Y, UV up, optional depth f(u,v)."""
    vs=[];uv=[];fs=[]
    for j in range(n+1):
        for i in range(n+1):u,v=i/n,j/n;vs.append(((u-.5)*w,-(f(u,v) if f else 0),v*h));uv.append((u,v))
    for j in range(n):
        for i in range(n):a=j*(n+1)+i;fs.append((a,a+1,a+n+2,a+n+1))
    return mesh(vs,fs,m,True,uv)
def lathe(p,m,n=64,sx=1,sy=1,pw=2):
    vs=[];fs=[]
    for r,z,*q in p:
        e=q[0] if q else pw
        for k in range(n):
            a=2*pi*k/n;c,s=cos(a),sin(a);g=(abs(c)**e+abs(s)**e)**(-1/e);b=q[1] if len(q)>1 else sy;vs.append((r*c*g*sx,r*s*g*b,z))
    for j in range(len(p)-1):
        for k in range(n):fs.append((j*n+k,j*n+(k+1)%n,(j+1)*n+(k+1)%n,(j+1)*n+k))
    return mesh(vs,fs,m)
def group(at,rot=(0,0,0),s=1):
    e=D.objects.new('g',None);S.collection.objects.link(e);e.location=at;e.rotation_euler=[math.radians(a) for a in rot];e.scale=(s,)*3
    def put(*os):
        for o in os:o.parent=e
        return os[0]
    return put
gold=noisy(mat('gold',(.86,.55,.16),.27,1),25,.03,.0004);oldgold=noisy(mat('oldgold',(.60,.36,.10),.38,1),90,.25,.0008);steel=mat('steel',(.42,.42,.43),.3,1);black=mat('black',(.014,.014,.016),.5);iron=worn('iron',(.03,.03,.033),rough=.5)
SETS={};_seen=set()
def mark(n):
    global _seen
    now=set(D.objects);SETS[n]=now-_seen;_seen=now
# ---- boards: worn wood, dust on top as painted by texturas.py
def woodmat(n,dust=None):
    m=mat(n,(.2,.1,.05),.6);t=m.node_tree;N,L=t.nodes.new,t.links.new;b=t.nodes['Principled BSDF'];C=A+'Equipment/CashTable/T_CashTable_Wood_'
    tc=N('ShaderNodeTexCoord');ge=N('ShaderNodeNewGeometry');sx=N('ShaderNodeSeparateXYZ');L(ge.outputs['Position'],sx.inputs[0]);ad0=N('ShaderNodeMath');L(sx.outputs[1],ad0.inputs[0]);L(sx.outputs[2],ad0.inputs[1]);mp=N('ShaderNodeCombineXYZ');k1=N('ShaderNodeMath');k1.operation='MULTIPLY_ADD';k1.inputs[1].default_value=.62;k1.inputs[2].default_value=.31;L(sx.outputs[0],k1.inputs[0]);k2=N('ShaderNodeMath');k2.operation='MULTIPLY';k2.inputs[1].default_value=2.6;L(ad0.outputs[0],k2.inputs[0]);L(k1.outputs[0],mp.inputs[0]);L(k2.outputs[0],mp.inputs[1])
    def im(s,cs):
        i=N('ShaderNodeTexImage');i.image=D.images.load(SRC+'wood.jpg',check_existing=True);i.image.colorspace_settings.name=cs;i.extension='MIRROR';L(mp.outputs[0],i.inputs[0]);return i
    d=im('BaseColor.png','sRGB');v=N('ShaderNodeVectorMath');v.operation='SCALE';v.inputs['Scale'].default_value=.9;L(d.outputs[0],v.inputs[0]);col=v.outputs[0];bp=N('ShaderNodeBump');bp.inputs['Strength'].default_value=.4;bp.inputs['Distance'].default_value=.002;L(d.outputs[0],bp.inputs['Height']);nor=bp.outputs[0]
    if dust:
        i=N('ShaderNodeTexImage');i.image=D.images.load(SRC+dust);i.image.colorspace_settings.name='Non-Color';i.extension='EXTEND';u=N('ShaderNodeUVMap');L(u.outputs[0],i.inputs[0])
        r=N('ShaderNodeMapRange');r.inputs[1].default_value=.0;r.inputs[2].default_value=1;r.inputs[3].default_value=0;r.inputs[4].default_value=.82;L(i.outputs[0],r.inputs[0])
        x=N('ShaderNodeMix');x.data_type='RGBA';x.inputs[7].default_value=(.31,.285,.25,1);L(r.outputs[0],x.inputs[0]);L(col,x.inputs[6]);col=x.outputs[2]
        q=N('ShaderNodeMapRange');q.inputs[3].default_value=.42;q.inputs[4].default_value=1;L(i.outputs[0],q.inputs[0]);L(q.outputs[0],b.inputs['Roughness'])
        f=N('ShaderNodeTexNoise');f.inputs['Scale'].default_value=420;L(tc.outputs['Object'],f.inputs[0]);ad=N('ShaderNodeMath');ad.operation='MULTIPLY_ADD';ad.inputs[1].default_value=.25;L(f.outputs[0],ad.inputs[0]);L(i.outputs[0],ad.inputs[2]);b2=N('ShaderNodeBump');b2.inputs['Strength'].default_value=.55;b2.inputs['Distance'].default_value=.0016;L(ad.outputs[0],b2.inputs['Height']);L(nor,b2.inputs['Normal']);nor=b2.outputs[0]
    L(col,b.inputs['Base Color']);L(nor,b.inputs['Normal']);return m
plain=woodmat('wood')
for z,l in((ZU,LAY[0]),(ZL,LAY[1])):
    w,h=l['W'],l['H'];box((0,WY-h/2,z-.0211),(w,h,.042),plain,.003);mesh([(-w/2+.002,WY-h+.002,z+.0002),(w/2-.002,WY-h+.002,z+.0002),(w/2-.002,WY,z+.0002),(-w/2+.002,WY,z+.0002)],[(0,1,2,3)],woodmat('dust'+l['po'],l['po']),False,[(0,0),(1,0),(1,1),(0,1)])
    for x in(-.70,.70):box((x,WY-h*.42,z-.046),(.03,h*.84,.006),iron,.001);box((x,WY-.004,z-.16),(.03,.006,.23),iron,.001);tube((x,WY-.012,z-.25),(x,WY-h*.74,z-.05),.007,iron)
def tape(f,x,board,rot=0):
    z,h=(ZU,LAY[0]['H']) if board else (ZL,LAY[1]['H']);o=quad(.168,.042,picmat(f,f+'.png',.75,.8,True),12,lambda u,v:.0004+.0008*noise.noise((u*5+x*9,v*2,x)));o.location=(x,WY-h-.0006,z-.0425);o.rotation_euler=(0,math.radians(rot),0)
YU,YL=WY-.14,WY-.19
mark('base')
# ---- lighthouse picture in its carved frame, leaning on the wall
def frame(w,h,put,m):
    prof=[(-.004,.004),(-.002,.014),(.006,.017),(.012,.012),(.020,.013),(.030,.024),(.040,.026),(.047,.018),(.052,.020),(.056,.010),(.056,.0)]
    cs=[(-w/2,0),(w/2,0),(w/2,h),(-w/2,h)];dg=[(-1,-1),(1,-1),(1,1),(-1,1)];vs=[];fs=[];n=140;P=len(prof)
    for e in range(4):
        a,b=cs[e],cs[(e+1)%4];da,db=dg[e],dg[(e+1)%4];b0=len(vs);Lg=math.hypot(b[0]-a[0],b[1]-a[1])
        for i in range(n+1):
            u=i/n;s=u*Lg
            for k,(o,d) in enumerate(prof):
                x=a[0]+(b[0]-a[0])*u+o*(da[0]+(db[0]-da[0])*u);z=a[1]+(b[1]-a[1])*u+o*(da[1]+(db[1]-da[1])*u)
                orn=.0035*abs(sin(s*pi/.021))*(4<=k<=7)+.0016*abs(sin(s*pi/.0065))*(k in(1,2));vs.append((x,-(d+orn),z))
        for i in range(n):
            for k in range(P-1):q=b0+i*P+k;fs.append((q,q+1,q+P+1,q+P))
    put(mesh(vs,fs,m))
    def scroll(cx,cz,ang,s=1):
        for t in(-1,1):
            c=D.curves.new('s','CURVE');c.dimensions='3D';c.bevel_depth=.0046*s;c.bevel_resolution=3;sp=c.splines.new('NURBS');sp.points.add(21);sp.order_u=3;sp.use_endpoint_u=True
            for k,q in enumerate(sp.points):a=k/21*pi*2.6;r=(.024-.0195*k/21)*s;x,z=.014*s+r*cos(a+pi)+.010*s,r*sin(a)*1;x*=t;q.co=(x*cos(ang)-z*sin(ang),-.030,x*sin(ang)+z*cos(ang),1);q.radius=1.15-.45*k/21
            c.materials.append(m);o=D.objects.new('s',c);S.collection.objects.link(o);o.location=(cx,0,cz);put(o)
        bpy.ops.mesh.primitive_uv_sphere_add(segments=20,ring_count=12,radius=.011*s,location=(cx,-.031,cz));o=bpy.context.object;o.data.materials.append(m);o.data.shade_smooth();put(o)
    e=.03;scroll(-w/2-e,-e,-pi/4,1.1);scroll(w/2+e,-e,pi/4,1.1);scroll(w/2+e,h+e,-pi/4+pi,1.1);scroll(-w/2-e,h+e,pi/4+pi,1.1);scroll(0,h+e,pi,.95);scroll(0,-e,0,.95);scroll(-w/2-e,h/2,-pi/2,.85);scroll(w/2+e,h/2,pi/2,.85)
p=group((-.60,WY-.085,ZU+.057),(-9,0,0));fw,fh=.33,.2475;frame(fw,fh,p,oldgold);p(quad(fw+.008,fh+.004,noisy(picmat('farol','lighthouse.jpg',.42,.62),140,.25,.0006)));o=p(box((0,.012,fh/2),(fw+.08,.018,fh+.08),plain,.001))
mark('farol')
# ---- camera
p=group((-.185,YU-.015,ZU),(0,0,14),1.25);lea=noisy(mat('leather',(.018,.018,.02),.62),900,.8,.0006);sil=noisy(mat('silver',(.55,.55,.54),.33,1),200,.05)
p(box((0,0,.024),(.128,.036,.047),lea,.008));p(box((0,0,.0035),(.130,.038,.007),sil,.003));p(box((0,0,.055),(.130,.038,.017),sil,.005));p(box((0,.001,.071),(.040,.034,.018),sil,.006));p(box((0,-.0165,.071),(.026,.002,.011),black,.001))
for x,r,h in((-.044,.0095,.009),(.036,.0085,.008),(.054,.006,.006)):p(tube((x,0,.063),(x,0,.063+h),r,sil))
lens=lathe([(.026,0),(.031,.001),(.031,.006),(.0285,.007),(.0285,.012),(.030,.013),(.030,.026),(.0275,.027),(.0275,.034),(.029,.035),(.029,.043),(.0265,.044),(.024,.043),(.021,.036),(.0,.034)],black);lens.rotation_euler=(pi/2,0,0);lens.location=(.004,-.017,.032);p(lens)
for z_ in(.0062,.0268):o=lathe([(.0312,0),(.0312,.0012)],sil);o.rotation_euler=(pi/2,0,0);o.location=(.004,-.017-z_,.032);p(o)
gl=mat('coat',(.02,.03,.07),.03);gl.node_tree.nodes['Principled BSDF'].inputs['Coat Weight'].default_value=1;gl.node_tree.nodes['Principled BSDF'].inputs['Coat Tint'].default_value=(.6,.5,1,1);o=lathe([(.0235,0),(.019,.0036),(.012,.0062),(.006,.0072),(.0,.0076)],gl);o.rotation_euler=(pi/2,0,0);o.location=(.004,-.0535,.032);p(o)
c=D.curves.new('strap','CURVE');c.dimensions='3D';c.extrude=.004;c.bevel_depth=.0006;sp=c.splines.new('NURBS');pts=[(.066,0,.056),(.086,-.012,.045),(.098,-.03,.006),(.080,-.052,.0045),(.030,-.075,.0046),(-.03,-.078,.0045),(-.085,-.055,.0048),(-.098,-.02,.02),(-.082,0,.05),(-.066,0,.056)];sp.points.add(len(pts)-1);sp.order_u=4;sp.use_endpoint_u=True
for q,a in zip(sp.points,pts):q.co=(*a,1)
c.materials.append(lea);o=D.objects.new('strap',c);S.collection.objects.link(o);p(o)
mark('camara')
# ---- emerald necklace on a velvet easel
p=group((.42,WY-.115,ZU+.002),(-13,0,0),1.08);vel=mat('velvet',(.012,.012,.02),.95);vel.node_tree.nodes['Principled BSDF'].inputs['Sheen Weight'].default_value=.6;p(box((0,.006,.115),(.175,.012,.23),vel,.005))
pts=[];n=150
for k in range(n+1):a=k/n*2*pi;x=.052*sin(a)*(1-.18*cos(a));z=.150+.056*cos(a)-.018*(1-abs(sin(a)))*(cos(a)<0);pts.append(Vector((x,-.0035,z)))
tor=None
for k in range(n):
    if tor is None:bpy.ops.mesh.primitive_torus_add(major_radius=.0017,minor_radius=.00055,major_segments=16,minor_segments=8);tor=bpy.context.object;tor.data.materials.append(gold);tor.data.shade_smooth();o=tor
    else:o=D.objects.new('t',tor.data);S.collection.objects.link(o)
    d=pts[k+1]-pts[k];o.location=pts[k];q=d.to_track_quat('X','Y');o.rotation_euler=(q.to_matrix()@Matrix.Rotation(pi/4 if k%2 else -pi/4,3,'X')).to_euler();o.scale=(1.25,.9,1);p(o)
em=mat('emerald',(.0,.42,.16),.02);b=em.node_tree.nodes['Principled BSDF'];b.inputs['Transmission Weight'].default_value=.75;b.inputs['IOR'].default_value=1.58;b.inputs['Coat Weight'].default_value=1
def gem(w,h,d,m):
    def oc(w,h,y):c=.32*w;return[(-w+c,y,-h),(w-c,y,-h),(w,y,-h+c),(w,y,h-c),(w-c,y,h),(-w+c,y,h),(-w,y,h-c),(-w,y,-h+c)]
    r=[oc(w*.35,h*.45,d*.8),oc(w*.8,h*.85,d*.25),oc(w,h,0),oc(w*.86,h*.89,-d*.22),oc(w*.62,h*.70,-d*.38)];vs=sum(r,[]);fs=[tuple(range(7,-1,-1)),tuple(range(32,40))]
    for j in range(4):
        for k in range(8):fs.append((j*8+k,j*8+(k+1)%8,j*8+8+(k+1)%8,j*8+8+k))
    o=mesh(vs,fs,m,False);bm=bmesh.new();bm.from_mesh(o.data);bmesh.ops.recalc_face_normals(bm,faces=bm.faces);bm.to_mesh(o.data);return o
gz=.044;o=gem(.0135,.018,.010,em)
b.inputs['Transmission Weight'].default_value=.35
for k,q in enumerate(((.0,.34,.13),(.0,.06,.027),(.01,.55,.25),(.0,.16,.06))):
    e2=mat('em%d'%k,q,.05);e2.node_tree.nodes['Principled BSDF'].inputs['Coat Weight'].default_value=1;o.data.materials.append(e2)
for f in o.data.polygons:f.material_index=1+(f.index*7+f.index//3)%4
o.data.polygons[1].material_index=4
o.location=(0,0,0);o.location=(0,-.012,gz);p(o)
for k in range(30):
    a=k/30*2*pi;c_,s_=cos(a),sin(a);g=(abs(c_)**5+abs(s_)**5)**(-1/5);bpy.ops.mesh.primitive_uv_sphere_add(segments=12,ring_count=8,radius=.0021,location=(.0165*c_*g,-.010,gz+.021*s_*g));o=bpy.context.object;o.data.materials.append(gold);o.data.shade_smooth();p(o)
p(box((0,-.006,gz),(.031,.006,.040),gold,.0022));p(tube((0,-.006,gz+.020),(0,-.006,gz+.033),.003,gold))
mark('colar')
# ---- bottle from the yacht
p=group((-.77,YL,ZL),(0,0,-12),1.12);glass=mat('glass',(.93,.80,.62),.02);b=glass.node_tree.nodes['Principled BSDF'];b.inputs['Transmission Weight'].default_value=1;b.inputs['IOR'].default_value=1.48
liq=mat('rum',(.85,.30,.04),.0);b=liq.node_tree.nodes['Principled BSDF'];b.inputs['Transmission Weight'].default_value=1;b.inputs['IOR'].default_value=1.36
bw,bd=.050,.034;body=[(.0,.001,5,.66),(.044,.0,5,.66),(.049,.003,5,.66),(.050,.008,5,.66),(.050,.135,5,.66),(.047,.150,4.2,.70),(.036,.163,3,.82),(.022,.172,2.3,.95),(.0155,.180,2,1),(.0145,.200,2,1),(.0165,.203,2,1),(.0165,.210,2,1),(.0145,.212,2,1),(.0145,.222,2,1)]
p(lathe([(r,z,e,s) for r,z,e,s in body],glass,96));ins=[(.0,.006,5,.62),(.043,.0062,5,.62),(.0462,.011,5,.62),(.0462,.118,5,.62),(.0,.1181,5,.62)];p(lathe(ins,liq,96))
p(lathe([(.0165,.214),(.0175,.216),(.0175,.246),(.016,.249),(0,.2492)],noisy(mat('cap',(.02,.018,.018),.4),300,.1)));lb=quad(.074,.060,noisy(picmat('rotulo','bottle-label.jpg',.7,.75),200,.15),8,lambda u,v:.0346-.0012*abs(2*u-1)**6);lb.location=(0,0,.040);p(lb)
mark('garrafa')
# ---- gold bar
def ingot(at,rot,txt=True):
    p=group(at,rot);bm=bmesh.new();l,w,h=.125,.040,.037;t,q=.109,.0275;v=[bm.verts.new(c) for c in((-l,-w,0),(l,-w,0),(l,w,0),(-l,w,0),(-t,-q,h),(t,-q,h),(t,q,h),(-t,q,h))]
    for f in((3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)):bm.faces.new([v[k] for k in f])
    me=D.meshes.new('i');bm.to_mesh(me);me.materials.append(gold);o=D.objects.new('i',me);S.collection.objects.link(o);b=o.modifiers.new('b','BEVEL');b.width=.0045;b.segments=4;me.shade_smooth();o.modifiers.new('w','WEIGHTED_NORMAL');p(o)
    if txt:
        fo=D.fonts.load(HERE+'../../../../../Content/Slate/Fonts/ArchivoBlack.ttf')
        for s,x,y,z in(('BAY BANK',-.004,-.0095,.027),):
            c=D.curves.new('t','FONT');c.body=s;c.font=fo;c.size=z;c.align_x='CENTER';c.extrude=.0004;c.bevel_depth=.00025;c.materials.append(mat('stamp',(.16,.075,.015),.6,1));o=D.objects.new('t',c);S.collection.objects.link(o);o.location=(x,y,h+.0002);p(o)
ingot((-.505,YL-.035,ZL),(0,0,-9))
mark('ouro')
# ---- antique coins
bz=noisy(mat('bronze',(.46,.27,.09),.36,1),160,.5,.0009)
def coin(at,rot=(0,0,0)):
    at=(-.25+(at[0]+.352)*1.4,YL-.03+(at[1]-YL+.03)*1.4,ZL+(at[2]-ZL)*1.4);r=.0185;P_=[(0,.0004),(r*.5,.0006),(r*.80,.0002),(r*.86,.0008),(r*.97,.0010),(r,.0004),(r,-.0016),(r*.97,-.0022),(0,-.002)];o=lathe(P_[::-1],bz,72);o.location=at;o.scale=(1.4,)*3;o.rotation_euler=[math.radians(a) for a in rot]
    for v in o.data.vertices:
        rr=math.hypot(v.co.x,v.co.y);a=math.atan2(v.co.y,v.co.x)
        if rr<r*.62 and v.co.z>0:v.co.z+=.0007*max(0,noise.noise((v.co.x*190+at[0]*99,v.co.y*190,3)))
z=ZL+.0024
for k in range(9):coin((-.345+rnd.uniform(-.002,.002),YL-.01+rnd.uniform(-.002,.002),z),(rnd.uniform(-1,1),rnd.uniform(-1,1),k*50));z+=.0033
z=ZL+.0024
for k in range(4):coin((-.388+rnd.uniform(-.003,.003),YL-.035+rnd.uniform(-.003,.003),z),(0,0,k*70));z+=.0033
coin((-.318,YL-.062,ZL+.0024),(0,0,20));coin((-.362,YL-.078,ZL+.0024),(0,0,80));coin((-.321,YL-.032,ZL+.0165),(62,0,24))
mark('moedas')
# ---- watch on a cushion
p=group((-.025,YL-.02,ZL),(0,0,-10),1.4);cu=noisy(mat('cushion',(.17,.13,.09),.95),500,.5);o=lathe([(0,-.045),(.018,-.044),(.026,-.036),(.029,-.018),(.0295,0),(.029,.018),(.026,.036),(.018,.044),(0,.045)],cu,48);o.rotation_euler=(0,pi/2,0);o.location=(0,0,.0295);p(o)
st=noisy(mat('strapb',(.13,.045,.02),.5),500,.5,.0005);vs=[];fs=[];n=64
for k in range(n):
    a=2*pi*k/n
    for x,r in((-.0100,.0303),(-.0092,.0326),(.0092,.0326),(.0100,.0303)):vs.append((x,r*cos(a),.0295+r*sin(a)))
for k in range(n):
    for j in range(3):fs.append((k*4+j,k*4+j+1,((k+1)%n)*4+j+1,((k+1)%n)*4+j))
p(mesh(vs,fs,st));w=group((0,0,0));tilt=math.radians(48)
wo=D.objects.new('w',None);S.collection.objects.link(wo);p(wo);wo.location=(0,-.0315*cos(tilt),.0295+.0315*sin(tilt));wo.rotation_euler=(pi/2-tilt,0,0)
def on(o):o.parent=wo
on(lathe([(0,-.003),(.0185,-.003),(.0205,-.001),(.0208,.003),(.0195,.0062),(.0172,.0066),(.0165,.0045)],gold,72))
di=mesh([(0,0,.0042)]+[(.0168*cos(k*pi/24),.0168*sin(k*pi/24),.0042) for k in range(48)],[(0,1+k,1+(k+1)%48) for k in range(48)],picmat('mostrador','dial.jpg',.25,1),True,[(.5,.5)]+[(.5+.47*cos(k*pi/24),.5+.47*sin(k*pi/24)) for k in range(48)]);on(di)
for a,l,q in((-55,.0085,.0011),(58,.0130,.0008)):
    a=math.radians(a);o=box((l/2*sin(a),l/2*cos(a),.0050),(q,l,.0004),gold,0,(0,0,-a));on(o)
on(tube((.0205,0,.0015),(.0245,0,.0015),.0024,gold))
for y in(-1,1):
    for x in(-1,1):on(box((x*.0095,y*.0205,-.001),(.0035,.008,.005),gold,.0012))
mark('relogio')
# ---- sealed evidence bag leaning on the wall, a pistol magazine and shells of light inside
p=group((.80,WY-.105,ZL+.002),(-17,0,3));pl=mat('plastic',(.75,.80,.86),.09);b=pl.node_tree.nodes['Principled BSDF'];b.inputs['Alpha'].default_value=.17;b.inputs['Specular IOR Level'].default_value=1
fold=lambda s:(lambda u,v:s*(.013*sin(pi*u)**.6*sin(pi*min(1,v*1.05+.02))**.6+.0045*abs(noise.noise((u*5+s,v*6,s*3)))+.0040*abs(noise.noise((u*9+v*6,v*4-u*7+s,1)))+.0012*noise.noise((u*22,v*25+s,1))))
p(quad(.20,.25,pl,90,fold(1)));p(quad(.20,.25,pl,60,fold(-1)))
ft=fold(1);red=mat('redtape',(.55,.012,.015),.35)
def patch(w,h,x,z,m,n=30,rot=0,off=.0012):
    vs=[];uv=[];fs=[];c_,s_=cos(math.radians(rot)),sin(math.radians(rot))
    for j in range(n+1):
        for i in range(n+1):u,v=i/n,j/n;a,b_=(u-.5)*w,(v-.5)*h;X,Z=x+a*c_-b_*s_,z+a*s_+b_*c_;vs.append((X,-(max(ft(min(1,max(0,X/.20+.5)),Z/.25),.001)+off),Z));uv.append((u,v))
    for j in range(n):
        for i in range(n):q=j*(n+1)+i;fs.append((q,q+1,q+n+2,q+n+1))
    p(mesh(vs,fs,m,True,uv))
patch(.198,.016,0,.205,red);patch(.108,.080,.012,.088,picmat('prova','evidence-label.jpg',.7,.8),30,-3,.0018)
sl=lathe([(0,.006),(.012,.005),(.016,.0065),(.021,.0055),(.0235,.003),(.0225,0)],noisy(mat('wax',(.42,.008,.010),.28),220,.5,.001),40)
for v in sl.data.vertices:
    a=math.atan2(v.co.y,v.co.x);k=1+.06*noise.noise((cos(a)*2,sin(a)*2,5))+.02*sin(a*9);v.co.x*=k;v.co.y*=k
sl.rotation_euler=(pi/2,0,0);sl.location=(-.052,-(ft(.24,.82)+.002),.205);p(sl)
ghost=mat('ghost',(.085,.09,.10),.30);patch(.078,.030,-.018,.160,ghost,24,17,.0006);patch(.026,.050,-.050,.130,ghost,24,9,.0006)
mark('prova')
# ---- the picture still missing: clean patch and its nail
o=quad(.56,.448,picmat('grime','wall-mark.png',1,1,True));o.location=(.13,WY-.0015,1.515);tube((.13,WY+.01,1.822),(.13,WY-.022,1.827),.0018,steel);tube((.13,WY-.021,1.8268),(.13,WY-.0235,1.8272),.0045,steel)
mark('base2')
# ---- red sails, the picture that fills the clean patch
p=group((.13,WY-.013,1.650),(-3,0,0),.8);frame(.35,.225,p,oldgold);p(quad(.358,.229,noisy(picmat('velas','sails.jpg',.42,.62),140,.25,.0006)));p(box((0,.008,.1125),(.42,.010,.295),plain,.001));mark('velas')
# ---- violin lying on its back
import numpy as np
def pch(x,y):
    x,y=np.array(x),np.array(y);h=np.diff(x);d=np.diff(y)/h;m=np.zeros(len(x));m[0],m[-1]=d[0],d[-1]
    for i in range(1,len(x)-1):
        if d[i-1]*d[i]>0:w1,w2=2*h[i]+h[i-1],h[i]+2*h[i-1];m[i]=(w1+w2)/(w1/d[i-1]+w2/d[i])
    def f(q):
        i=min(len(h)-1,max(0,int(np.searchsorted(x,q)-1)));t=(q-x[i])/h[i];return float((2*t**3-3*t*t+1)*y[i]+(t**3-2*t*t+t)*h[i]*m[i]+(3*t*t-2*t**3)*y[i+1]+(t**3-t*t)*h[i]*m[i+1])
    return f
BW=pch([0,.006,.03,.08,.115,.142,.150,.158,.185,.215,.222,.232,.27,.315,.345,.356],[.0,.045,.085,.103,.099,.086,.090,.070,.055,.066,.079,.074,.083,.070,.036,.013]);X0=-.29
p=group((.385,WY-.21,ZL),(0,0,8));RB=.034
def ztop(u,y):q=min(1,abs(y)/max(.001,BW(u)));e=min(1,min(u,.356-u)/.05);return RB+.016*(1-q**2.4)*e**.6
var=mat('varnish',(.45,.13,.025),.22);tt=var.node_tree;N,L=tt.nodes.new,tt.links.new;b=tt.nodes['Principled BSDF'];b.inputs['Coat Weight'].default_value=.8;b.inputs['Coat Roughness'].default_value=.08
tc=N('ShaderNodeTexCoord');mp=N('ShaderNodeMapping');mp.inputs['Scale'].default_value=(4,130,4);a=N('ShaderNodeTexNoise');a.inputs['Detail'].default_value=6;L(tc.outputs['Object'],mp.inputs[0]);L(mp.outputs[0],a.inputs[0]);a2=N('ShaderNodeTexNoise');a2.inputs['Scale'].default_value=9;L(tc.outputs['Object'],a2.inputs[0]);mm=N('ShaderNodeMath');mm.operation='MULTIPLY_ADD';mm.inputs[1].default_value=.5;L(a.outputs[0],mm.inputs[0]);L(a2.outputs[0],mm.inputs[2])
rp=N('ShaderNodeValToRGB');rp.color_ramp.elements[0].position=.55;rp.color_ramp.elements[0].color=(.13,.026,.006,1);rp.color_ramp.elements[1].position=.95;rp.color_ramp.elements[1].color=(.62,.20,.035,1);L(mm.outputs[0],rp.inputs[0]);L(rp.outputs[0],b.inputs['Base Color'])
nu,nv=180,40;vs=[];fs=[]
for i in range(nu+1):
    u=.356*i/nu
    for j in range(nv+1):y=(2*j/nv-1)*BW(u);vs.append((u+X0,y,ztop(u,y)))
for i in range(nu):
    for j in range(nv):a=i*(nv+1)+j;fs.append((a,a+nv+1,a+nv+2,a+1))
p(mesh(vs,fs,var))
rim=[(u,BW(u)) for u in np.linspace(0,.356,220)];rim=rim+[(u,-y) for u,y in rim[::-1]];K=len(rim)
vs=[(u+X0,y*.965,z) for z in(.002,RB-.002) for u,y in rim];p(mesh(vs,[(k,(k+1)%K,K+(k+1)%K,K+k) for k in range(K)],var))
vs=[(u+X0,y,z) for z in(RB-.0032,RB+.0006) for u,y in rim];p(mesh(vs,[(k,(k+1)%K,K+(k+1)%K,K+k) for k in range(K)],var))
def line(pts,rad,m,flat=1):
    c=D.curves.new('l','CURVE');c.dimensions='3D';c.bevel_depth=rad;c.bevel_resolution=3;c.use_fill_caps=True;s=c.splines.new('POLY');s.points.add(len(pts)-1)
    for q,a in zip(s.points,pts):q.co=(*a[:3],1);q.radius=a[3] if len(a)>3 else 1
    c.materials.append(m);o=D.objects.new('l',c);S.collection.objects.link(o);p(o);return o
dk=mat('ebony',(.012,.010,.010),.32);line([(u+X0,y*.93,ztop(u,y*.93)+.0001) for u,y in rim[3:-3] if .008<u<.350],.0005,dk)
for s_ in(-1,1):
    pts=[]
    for k in range(41):t_=k/40;u=.132+.070*t_;y=s_*(.040-.017*t_+.0065*sin(2*pi*t_)*-1);pts.append((u+X0,y,ztop(u,y)+.0002,.55+1.1*sin(pi*t_)))
    line(pts,.0016,dk)
    for q,d in((0,.005),(-1,-.005)):bpy.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=8,radius=.0036,location=(pts[q][0],pts[q][1]+s_*d*.6,pts[q][2]-.0022));o=bpy.context.object;o.data.materials.append(dk);p(o)
def wedge(u0,u1,w0,w1,z0,z1,th,m,crown=.0):
    vs=[];fs=[];n=10
    for i in range(2):
        u,w,z=((u0,w0,z0),(u1,w1,z1))[i]
        for j in range(n+1):v=2*j/n-1;vs.append((u+X0,v*w,z+crown*(1-v*v)))
        for j in range(n+1):v=2*j/n-1;vs.append((u+X0,v*w,z-th))
    M=2*(n+1)
    for j in range(n):fs+=[(j,M+j,M+j+1,j+1),(n+1+j,n+2+j,M+n+2+j,M+n+1+j),(j,j+1,n+2+j,n+1+j),(M+j,M+n+1+j,M+n+2+j,M+j+1)]
    fs+=[(0,n+1,M+n+1,M),(n,M+n,M+2*n+1,2*n+1)];o=mesh(vs,fs,m,False);p(o);return o
wedge(.226,.487,.0205,.0120,.0655,.0590,.006,dk,.003);wedge(.340,.492,.0125,.0105,.0595,.0530,.020,var);wedge(.018,.100,.011,.021,.0530,.0600,.006,dk,.003);wedge(.487,.4905,.0120,.0120,.0615,.0615,.008,dk,.002)
o=box((.160+X0,0,.0615),(.0035,.042,.031),mat('maple',(.50,.31,.13),.5),.001);p(o)
for s_ in(-1,1):wedge(.490,.566,.0,.0,.056,.050,.018,var) if False else p(box((.528+X0,s_*.0095,.047),(.078,.0040,.021),var,.0015,(0,math.radians(5),0)))
p(box((.528+X0,0,.039),(.078,.019,.004),var,.001,(0,math.radians(5),0)))
line([(.578+X0-.0165*(1-.72*k/50)*cos(k/50*pi*3.6)*-1-.004,0,.044+.0165*(1-.72*k/50)*sin(k/50*pi*3.6),1.5-.7*k/50) for k in range(51)],.0062,var)
p(tube((.578+X0,-.017,.044),(.578+X0,.017,.044),.0052,var))
for u,s_ in((.516,1),(.539,1),(.516,-1),(.539,-1)):
    p(tube((u+X0,-s_*.012,.049),(u+X0,s_*.026,.049),.0032,dk));bpy.ops.mesh.primitive_uv_sphere_add(segments=20,ring_count=12,radius=.0085,location=(u+X0,s_*.032,.049));o=bpy.context.object;o.scale=(1,.85,.42);o.data.materials.append(dk);o.data.shade_smooth();p(o)
for k in range(4):y=(k-1.5);line([(.097+X0,y*.0085,.0635),(.160+X0,y*.0105,.0785-.0011*y*y),(.488+X0,y*.0050,.0630),(.520+X0,y*.003,.050)],.00042,steel)
ch=lathe([(0,.007),(.030,.0085),(.040,.012),(.043,.0105),(.040,.004),(0,.0)],dk,48,1,.70);ch.location=(.044+X0,-.058,.049);ch.rotation_euler=(math.radians(5),0,math.radians(25));p(ch)
mark('violino')
# ---- the crown of the auction, on its ring in the dust
import crown
mark('coroa')
# ---- the bronze horse that came in with a shipment
import statuette
mark('estatueta')
