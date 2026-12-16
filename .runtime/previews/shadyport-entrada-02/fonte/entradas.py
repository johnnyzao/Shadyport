# blender -b -P entradas.py -- <trabalho> <entrada> <destino> [fotogramas]   (na raiz do FUGA, Blender 4.5)
import bpy,json,math,random,sys,os
from mathutils import Vector,Matrix,Euler
A=sys.argv[sys.argv.index('--')+1:];W,NOME,DEST=A[:3];SO=[int(x) for x in A[3].split(',')] if len(A)>3 else None
RAIZ=os.getcwd().replace('\\','/')+'/';FPS=60
bpy.ops.wm.read_factory_settings(use_empty=True);S=bpy.context.scene;C=S.collection
lin=lambda h:tuple((v/12.92 if v<=.04045 else((v+.055)/1.055)**2.4) for v in(int(h[i:i+2],16)/255 for i in(1,3,5)))+(1,)
def mat(n,c,r=.7,m=0,e=0,img=None):
    k=bpy.data.materials.new(n);k.use_nodes=True;b=k.node_tree.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=lin(c);b.inputs['Roughness'].default_value=r;b.inputs['Metallic'].default_value=m
    if e:b.inputs['Emission Color'].default_value=lin(c);b.inputs['Emission Strength'].default_value=e
    if img:
        t=k.node_tree.nodes.new('ShaderNodeTexImage');t.image=bpy.data.images.load(img);k.node_tree.links.new(t.outputs[0],b.inputs['Base Color'])
        if e:k.node_tree.links.new(t.outputs[0],b.inputs['Emission Color'])
    return k
SAL=mat('sal','#FFFFFF',.6,0,.42);SOL=mat('sol','#FFC01A',.5);OURO=mat('ouro','#F2AE12',.35,.35);NOITE=mat('noite','#14233A',.7);ACO=mat('aco','#3A4A5E',.4,.5);LATAO=mat('latao','#E0A23C',.3,.6);COBRE=mat('cobre','#C4673A',.35,.5);PRETO=mat('preto','#0A1019',.8);NOTA=mat('nota','#8FC7A0',.8,0,.08,W+'/nota.png');PAPEL=mat('papel','#CFE3CF',.85);FOGO=mat('fogo','#FFE9A0',.5,0,14);FITA=mat('fita','#FF6B3D',.7);CIANO=mat('ciano','#4AD8E8',.5,0,2)
CARA=mat('cara','#FFC01A',.6,0,.35,RAIZ+'Assets/Interface/Menu/T_Lookout.png')
def ob(n,d,p=None):
    o=bpy.data.objects.new(n,d);C.objects.link(o);o.parent=p;return o
def vazio(n,p=None):return ob(n,None,p)
def malha(n,v,f,m,p=None,uv=None,suave=False):
    k=bpy.data.meshes.new(n);k.from_pydata(v,[],f);k.update()
    for x in(m if isinstance(m,list) else [m]):k.materials.append(x)
    if uv:
        u=k.uv_layers.new()
        for l in k.loops:u.data[l.index].uv=uv(k.vertices[l.vertex_index].co)
    if suave:
        for q in k.polygons:q.use_smooth=True
    return ob(n,k,p)
def caixa(n,s,m,p=None,loc=(0,0,0),b=.03):
    x,y,z=[q/2 for q in s];o=malha(n,[(i*x,j*y,k*z) for i in(-1,1) for j in(-1,1) for k in(-1,1)],[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)],m,p);o.location=loc
    if b:
        q=o.modifiers.new('b','BEVEL');q.width=b;q.segments=3
        for f in o.data.polygons:f.use_smooth=True
        o.modifiers.new('w','WEIGHTED_NORMAL')
    return o
def torno(n,perfil,m,p=None,N=48):
    """perfil [(raio, y)] a rodar em torno de Y"""
    v=[];f=[]
    for r,y in perfil:
        for i in range(N):a=2*math.pi*i/N;v.append((r*math.cos(a),y,r*math.sin(a)))
    for j in range(len(perfil)-1):
        for i in range(N):a,b=j*N+i,j*N+(i+1)%N;f.append((a,b,b+N,a+N))
    o=malha(n,v,f,m,p,suave=True);e=o.modifiers.new('e','EDGE_SPLIT');e.split_angle=math.radians(40);return o
# moeda: raio 1, face para -Y
def moeda(p=None):
    r=vazio('moeda',p);torno('corpo',[(0,.1),(.9,.1),(.93,.13),(1.02,.13),(1.06,.09),(1.06,-.09),(1.02,-.13),(.93,-.13),(.91,-.1),(0,-.1)],OURO,r,72)
    for s in(-1,1):
        v=[(.93*math.cos(a),s*.105,.93*math.sin(a)) for a in(2*math.pi*i/72 for i in range(72))]
        malha('face',v,[tuple(range(72)) if s<0 else tuple(reversed(range(72)))],CARA,r,uv=lambda c,s=s:(.5-s*c.x/.93*.482,.5+c.z/.93*.482))
    return r
# letras
J=json.load(open(W+'/letras.json'));K=5.28/J['w'];LET=[];ALVO=[]
for i,l in enumerate(J['letras']):
    X=[p[0] for q in l[0][1] for p in q];cx=(min(X)+max(X))/2;e=vazio('L%d'%i)
    for r,cs in l:
        cu=bpy.data.curves.new('c','CURVE');cu.dimensions='2D';cu.fill_mode='BOTH';cu.extrude=.1 if r=='ink' else .085;cu.bevel_depth=.008 if r=='ink' else 0;cu.bevel_resolution=2;cu.offset=-.008 if r=='ink' else 0
        for c in cs:
            s=cu.splines.new('POLY');s.points.add(len(c)-1);s.use_cyclic_u=True
            for q,p in zip(s.points,c):q.co=((p[0]-cx)*K,(344-p[1])*K,0,1)
        cu.materials.append(SAL if r=='ink' else SOL);o=ob('l',cu,e);o.rotation_euler=(math.pi/2,0,0);o.location=(0,.11,0)
    LET.append(e);ALVO.append(Vector(((cx-J['w']/2)*K,0,0)))
IO=6;RO=356*K
bm=bpy.data.materials.new('baia');bm.use_nodes=True;nt=bm.node_tree;nt.nodes.clear();im=nt.nodes.new('ShaderNodeTexImage');im.image=bpy.data.images.load(RAIZ+'.runtime/previews/shadyport-entrada-02/fonte/baia.jpg');BE=nt.nodes.new('ShaderNodeEmission');BE.inputs[1].default_value=0;nt.links.new(im.outputs[0],BE.inputs[0]);nt.links.new(BE.outputs[0],nt.nodes.new('ShaderNodeOutputMaterial').inputs[0])
BAIA=malha('baia',[(-5.5,4.9,-3.094),(5.5,4.9,-3.094),(5.5,4.9,3.094),(-5.5,4.9,3.094)],[(0,1,2,3)],bm,uv=lambda c:(c.x/11+.5,c.z/6.188+.5))
fundo=malha('fundo',[(-30,5,-20),(30,5,-20),(30,5,20),(-30,5,20)],[(0,1,2,3)],mat('parede','#13243A',.95))
def nota(n,curva,p=None,s=.5):
    N=10;v=[];f=[];h=s*.449
    for i in range(N+1):
        x=(i/N-.5);v+=[(x*s,curva*s*(x*x*4-.4)+curva*.25*s*math.sin(x*9),-h/2),(x*s,curva*s*(x*x*4-.4)+curva*.25*s*math.sin(x*9+.8),h/2)]
    for i in range(N):f.append((2*i,2*i+2,2*i+3,2*i+1))
    return malha(n,v,f,NOTA,p,uv=lambda c:(c.x/s+.5,c.z/h+.5),suave=True)
def maco(p=None,s=.62):
    r=vazio('maco',p);caixa('m',(s,s*.449,s*.2),PAPEL,r,b=.008)
    for z,q in((s*.1015,1),):
        malha('t',[(-s/2,-s*.2245,z),(s/2,-s*.2245,z),(s/2,s*.2245,z),(-s/2,s*.2245,z)],[(0,1,2,3)],NOTA,r,uv=lambda c:(c.x/s+.5,c.y/(s*.449)+.5))
    caixa('f',(s*.2,s*.46,s*.215),FITA,r,b=.005);return r
def arma(n,larg):
    a=set(bpy.data.objects);bpy.ops.import_scene.gltf(filepath=RAIZ+'Assets/Armas/Estaleiro/Modelos/%s.glb'%n);N=[o for o in bpy.data.objects if o not in a];bpy.context.view_layer.update()
    P=[o.matrix_world@Vector(c) for o in N if o.type=='MESH' for c in o.bound_box];lo=Vector([min(p[k] for p in P) for k in range(3)]);hi=Vector([max(p[k] for p in P) for k in range(3)])
    r=vazio(n);e=vazio('e',r);k=larg/(hi.x-lo.x);e.scale=(k,)*3;e.location=-(lo+hi)/2*k
    for o in N:
        if o.parent is None:o.parent=e
    r['l']=larg;return r
def clarao():
    v=[(0,0,0)];n=18;rd=random.Random(4)
    for i in range(n):a=2*math.pi*i/n;q=(1 if i%2 else .34)*(.7+.5*rd.random());v.append((q*math.cos(a),0,q*math.sin(a)))
    return malha('clarao',v,[(0,i,i%n+1) for i in range(1,n+1)],FOGO)
def bala(p=None,s=1):
    r=vazio('bala',p);torno('cx',[(0,.0),(.2,.0),(.22,.02),(.22,.06),(.18,.08),(.18,.12),(.21,.15),(.21,.95),(.2,1)],LATAO,r,28);torno('pt',[(.2,.98),(.2,1.1),(.17,1.3),(.1,1.46),(0,1.53)],COBRE,r,28);r.scale=(s,)*3;return r
# luz e câmara
def luz(t,e,loc,alvo,tam,cor):
    l=bpy.data.lights.new('l',t);l.energy=e;l.color=lin(cor)[:3]
    if t=='AREA':l.size=tam
    o=ob('l',l);o.location=loc;o.rotation_euler=(Vector(alvo)-Vector(loc)).to_track_quat('-Z','Y').to_euler();return o
luz('AREA',620,(-5,-8,6),(0,0,0),4,'#FFF3DD');luz('AREA',520,(0,-9,1),(0,0,0),6,'#FFFFFF');luz('AREA',300,(7,-5,-2),(0,0,0),5,'#8FDDF0');luz('AREA',420,(3,3,6),(0,0,0),3,'#FFC98A');RELE=luz('POINT',0,(0,-1.5,0),(0,0,0),1,'#FFD27A')
w=bpy.data.worlds.new('w');S.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=lin('#5B7392');w.node_tree.nodes['Background'].inputs[1].default_value=.95
cam=bpy.data.cameras.new('c');CAM=ob('c',cam);S.camera=CAM;cam.lens=50;CAM.location=(0,-10,0);CAM.rotation_euler=(math.pi/2,0,0)
# ritmo
cl=lambda v:max(0,min(1,v));pr=lambda t,a,b:cl((t-a)/(b-a))
sm=lambda t,a,b:(lambda u:u*u*(3-2*u))(pr(t,a,b));sai=lambda t,a,b,n=3:1-(1-pr(t,a,b))**n;ent=lambda t,a,b,n=3:pr(t,a,b)**n
def mola(t,a,b,k=1.5):u=pr(t,a,b)-1;return 1+(k+1)*u**3+k*u*u
mix=lambda a,b,u:a+(b-a)*u;V=Vector
def ver(o,v):
    for q in [o]+list(o.children_recursive):q.hide_render=not v
R=random.Random(7);MO=moeda();CLS=[clarao(),clarao()];TRE=[]
def fogo(t,ts,pos,s):
    """clarão curto em cada tempo de ts"""
    on=[(t-a,p) for a,p in zip(ts,pos) if 0<=t-a<.085];RELE.data.energy=0
    for i,CL in enumerate(CLS):
        ver(CL,i<len(on))
        if i<len(on):
            d,p=on[-1-i];u=d/.085;CL.location=V(p);CL.scale=(s*(.6+u*.7)*(1-u*.4),)*3;CL.rotation_euler=(0,i*2+p[0]*9,0);RELE.location=V(p)+V((0,-1,0));RELE.data.energy=500*(1-u)
def tremer(t,ts,f=.07):
    x=z=0
    for a in ts:
        if t>=a:d=math.exp(-(t-a)*13)*f;x+=d*math.sin((t-a)*95);z+=d*math.cos((t-a)*80)
    return V((x,0,z))
def virar(t,a,b,pos,raio,giro=0):
    """a moeda vira de face e fica o O. devolve True depois de virada"""
    u=sm(t,a,b);ang=math.pi*u;cara=ang<math.pi/2;ver(MO,cara);ver(LET[IO],not cara)
    if cara:MO.location=pos;MO.rotation_euler=(0,0,ang+giro);MO.scale=(raio/1.06,)*3
    else:
        LET[IO].location=pos+V((0,0,0));LET[IO].rotation_euler=(0,0,ang-math.pi);LET[IO].scale=(raio/RO,)*3
def explosao(N,origem,seed,s=.52):
    r=random.Random(seed);o=[]
    for i in range(N):
        n=nota('n%d'%i,r.uniform(-.35,.35),s=s*r.uniform(.8,1.15));a=r.uniform(0,2*math.pi);v=r.uniform(2.2,6.5)
        o.append((n,V((math.cos(a)*v*1.35,r.uniform(-5,1.2),math.sin(a)*v+1.6)),V([r.uniform(-7,7) for _ in range(3)]),V([r.uniform(0,6) for _ in range(3)]),r.uniform(0,.12)))
    def f(t,t0,pos):
        for n,v,w,r0,at in o:
            d=t-t0-at;ver(n,d>0)
            if d>0:
                k=(1-math.exp(-2.1*d))/2.1;n.location=V(pos)+v*k+V((.12*math.sin(d*5+r0.x),0,-1.5*d*d));n.rotation_euler=r0+w*k*1.4;n.scale=(min(1,d*9),)*3
    return f
OUT=[i for i in range(9) if i!=IO]
def de_tras(t,t0,org,passo=.045,dur=.5):
    for i in OUT:
        k=abs(i-IO);u=mola(t,t0+k*passo,t0+k*passo+dur,1.1);vis=t>t0+k*passo;ver(LET[i],vis);LET[i].location=V((mix(org.x,ALVO[i].x,u),.35*(1-cl(u)),mix(org.z,0,cl(u))));LET[i].rotation_euler=(0,0,(1-u)*1.1*(1 if i>IO else -1));LET[i].scale=(mix(.5,1,cl(u)),)*3
# ---------- entradas
DUR=5.2
if NOME=='duelo':
    G1=arma('Brasa',2.35);G2=arma('Brasa',2.35);ex=explosao(46,0,3);T0=1.62
    def quadro(t):
        c=V((0,-1.2,0));sobe=sai(t,0,.95,2.4);gira=t*13*(1-sm(t,.75,1.15)*.0)
        rot=mix(0,6*math.pi,sai(t,0,1.15,2.2));rr=.8
        if t<T0:
            ver(LET[IO],False);ver(MO,True);MO.location=V((0,-1.2,mix(-4.2,0,sobe)+.03*math.sin(t*9)));MO.rotation_euler=(rot,0,0);MO.scale=(rr/1.06,)*3
        else:
            u=sm(t,T0+.05,T0+1.05);p=c.lerp(ALVO[IO],u);virar(t,T0+.35,T0+1.15,p,mix(rr,RO,u),0)
            if t<T0+.35:MO.rotation_euler=(0,0,.5*math.sin((t-T0)*40)*math.exp(-(t-T0)*9))
        for g,s in((G1,-1),(G2,1)):
            e=mola(t,.55,1.1,1.2);re=math.exp(-(t-T0)*7)*.5*sm(t,T0,T0+.03) if t>=T0 else 0;f=ent(t,T0+.14,T0+.62,2.2)
            g.location=V((s*(mix(6.4,2.22,e)+re*.5+f*5.5),-1.2,-.3+re*.2-f*.6));g.rotation_euler=(0,s*(re*.75+f*.5),0 if s>0 else math.pi)
            if s<0:g.rotation_euler=Euler((0,re*.75+f*.5,math.pi))
        fogo(t,[T0,T0],[(-.98,-1.5,.12),(.98,-1.5,.12)],.6);ex(t,T0,(0,-1.1,0));de_tras(t,T0+.5,c.lerp(ALVO[IO],.6));CAM.location=V((0,mix(-10.6,-10,sm(t,0,T0)),0))+tremer(t,[T0])
elif NOME=='mala':
    M=vazio('mala');b=vazio('base',M);caixa('b',(4.2,.5,2.7),SOL,b,(0,.35,0),.16);caixa('i',(3.86,.08,2.36),PRETO,b,(0,.09,0),.08);tampa=vazio('tampa',M);tampa.location=(0,.1,-1.35);caixa('t',(4.2,.34,2.7),SOL,tampa,(0,-.17,1.35),.16);caixa('forro',(3.8,.05,2.3),NOITE,tampa,(0,.0,1.35),.05)
    for x in(-1.62,1.62):caixa('canto',(.2,.4,2.72),OURO,tampa,(x,-.17,1.35),.05)
    al=vazio('alca',M);al.location=(0,.2,1.35)
    for x in(-.55,.55):caixa('a',(.15,.18,.36),NOITE,al,(x,0,.12),.04)
    caixa('a',(1.28,.2,.17),NOITE,al,(0,0,.34),.07);FE=[]
    for x in(-1.1,1.1):f=vazio('fe',M);f.location=(x,-.3,1.22);caixa('f',(.36,.12,.34),ACO,f,(0,0,-.1),.04);FE.append(f)
    MA=[]
    for i in range(5):
        for j in range(3):
            if j==1 and 1<=i<=3:continue
            m=maco(b,.7);m.location=((i-2)*.74,.02,(j-1)*.72);m.rotation_euler=(math.pi/2,0,0);m.scale=(1,1.35,1);MA.append(m)
    P1=arma('Brasa',1.75);P1.parent=b;P1.location=(0,-.06,0);ex=explosao(70,0,11,.6);T0=1.5
    def quadro(t):
        q=ent(t,0,.34,2);z=mix(5,0,q)+(abs(math.sin(pr(t,.34,.78)*math.pi))*.32*(1-pr(t,.34,.78)) if t>.34 else 0);f=ent(t,2.0,2.75,2.2)
        M.location=(0,mix(0,1.2,f),z-f*7);M.rotation_euler=(f*.5,.07*math.sin(t*30)*math.exp(-max(0,t-.34)*8) if t>.34 else .1*(1-q),0)
        tampa.rotation_euler=(mola(t,1.36,1.95,.8)*math.radians(112),0,0)
        for f1,a in zip(FE,(.92,1.1)):f1.rotation_euler=(-mola(t,a,a+.12,2)*1.9,0,0)
        u=sm(t,1.95,2.85);k=sai(t,1.36,1.8);c=V((0,mix(-.42,-1.5,k),(z if t<1.36 else 0)+1.5*k));virar(t,2.2,2.95,c.lerp(ALVO[IO],u),mix(mix(.78,.5,k),RO,u))
        h=sm(t,1.5,2.0);P1.location=(0,-.06-1.3*h,.1*h);P1.rotation_euler=(0,-.16*h,0);P1.scale=(1+.35*h,)*3
        if t<2.2:MO.rotation_euler=(0,M.rotation_euler.y,sai(t,1.36,2.2)*2*math.pi)
        ex(t,T0,(0,-.4,-.1));de_tras(t,2.2,V((0,0,0)).lerp(ALVO[IO],.4));fogo(t,[],[],1)
        CAM.location=V((0,mix(-11,-10,sm(t,1.2,2.4)),0))+tremer(t,[.34],.1)+tremer(t,[.92,1.1],.025)
elif NOME=='tambor':
    D=vazio('tambor');N=8;RT=1.28
    torno('d',[(.62,.5),(1.82,.5),(1.9,.42),(1.9,-.12),(1.82,-.2),(.95,-.2),(.9,-.14),(.62,-.14)],ACO,D,96);CAM8=[]
    for i in range(N):
        a=math.pi/2-2*math.pi*i/N;p=V((RT*math.cos(a),0,RT*math.sin(a)));q=torno('furo',[(0,-.205),(.31,-.205)],PRETO,D,32);q.location=p;q2=torno('aro',[(.3,-.2),(.31,-.225),(.35,-.225),(.36,-.2)],LATAO,D,32);q2.location=p;CAM8.append(p)
        r=caixa('estria',(.16,.5,.3),PRETO,D,(1.86*math.cos(a+math.pi/N),.14,1.86*math.sin(a+math.pi/N)),.05);r.rotation_euler=(0,-(a+math.pi/N),0)
    BA=[bala(None,1.15) for _ in range(N)];ORD=[0,1,2,3,4,5,7,8];TT=[2.02+i*.125 for i in range(N)]
    def quadro(t):
        e=mola(t,0,.4,1.1);f=ent(t,2.95,3.45,2);cen=V((0,mix(1.2,0,e)+f*2+2.2*sm(t,1.6,2.02),0)).lerp(V((ALVO[IO].x,2,0)),f);pas=sum(mola(t,.36+i*.15,.36+i*.15+.12,1.6) for i in range(N));ang=pas*2*math.pi/N+ent(t,1.62,2.02,2)*2*math.pi+max(0,t-2.02)*7
        D.location=cen;D.rotation_euler=(0,ang,0);D.scale=(max(.001,e*(1-f)),)*3;D.rotation_euler=(.0,ang,0)
        M3=Matrix.Rotation(ang,3,'Y')
        for i,b in enumerate(BA):
            a=.3+i*.15;u=ent(t,a,a+.15,2);furo=cen+M3@CAM8[i]*max(.001,e*(1-f));T=TT[i];ver(b,a<t<T+.17)
            if t<T:b.location=furo+V((0,mix(-4.5,-.28,u),0));b.rotation_euler=(0,0,0);b.scale=(1.15*e,)*3
            else:
                v=pr(t,T,T+.16);b.location=furo.lerp(ALVO[ORD[i]]+V((0,-.4,0)),v)+V((0,-1.6*math.sin(v*math.pi),0));b.rotation_euler=(0,0,0)
                d=(ALVO[ORD[i]]-furo);b.rotation_euler=V((d.x,0,d.z)).to_track_quat('Y','Z').to_euler();b.scale=(.8,)*3
            l=LET[ORD[i]];ok=t>T+.14;ver(l,ok);k=mola(t,T+.14,T+.36,2.4);l.location=ALVO[ORD[i]]+V((0,-.9*(1-k),0));l.scale=(mix(1.5,1,k),)*3;l.rotation_euler=(0,0,0)
        fogo(t,[x+.14 for x in TT],[tuple(ALVO[ORD[i]]+V((0,-.5,0))) for i in range(N)],.62)
        u=sm(t,2.9,3.5);virar(t,3.05,3.75,(cen if t<2.9 else V((0,0,0)))*(1-u)+V((0,-.35,0))*(1-u)+ALVO[IO]*u,mix(.84*max(.01,e),RO,u))
        if t<3.05:MO.rotation_euler=(0,0,0)
        CAM.location=V((0,-10,0))+tremer(t,[x+.14 for x in TT],.045)+tremer(t,[.45+i*.15 for i in range(N)],.012)
elif NOME=='cortina':
    r=random.Random(21);NO=[];T0=1.35;VB=8.6
    for i in range(230):
        n=nota('n%d'%i,r.uniform(-.3,.3),s=r.uniform(.72,1.0));x=r.uniform(-4.3,4.3);z=r.uniform(-2.5,2.5);NO.append((n,x,z,r.uniform(-1.4,.2),r.uniform(0,.75),V([r.uniform(-.5,.5),r.uniform(-.6,.6),r.uniform(-.35,.35)]),r.uniform(0,6),r.uniform(.8,1.3)))
    B=bala(None,1.35);riscos=[caixa('r',(1,.015,.015),CIANO,None,b=0) for _ in range(5)]
    def quadro(t):
        # tempo da bala: abranda no centro
        tb=t-T0;xb=mix(-6,-.9,sai(t,T0,T0+.35,2))+.95*pr(t,T0+.35,T0+1.0)+ent(t,T0+1.0,T0+1.35,2)*7;ver(B,T0<t<T0+1.36);B.location=(xb,-2.2,0);B.rotation_euler=Euler((0,t*9,-math.pi/2),'XYZ')
        for i,q in enumerate(riscos):
            ver(q,T0<t<T0+1.36);L=1.2+.6*math.sin(i*2.3);q.location=(xb-.1-L/2-i*.12,-2.2,(i-2)*.085);q.scale=(L,1,1)
        for n,x,z,y,at,rr,f,v in NO:
            q=sai(t,at*.9,at*.9+.75,2.2);ver(n,t>at*.9);zz=mix(z+5.4,z,q)+.05*math.sin(t*2+f)
            a=max(0,(xb-x)/VB) if t>T0 else 0;d=T0+.02+(x+4.3)*.035+.0;k=max(0,t-d)if t>T0 and xb>x-.6 else 0
            # a passagem rasga a cortina para cima e para baixo
            if t>T0:
                td=tempo(x);k=max(0,t-td);s=1 if z>=0 else -1;p=sai(t,td,td+.5,3);q2=ent(t,td+.25+abs(z)*.03,td+1.15,1.8);zz+=s*(p*1.15*math.exp(-abs(z)*.35)+q2*6.5);xx=x+p*.5+q2*1.2;w=p*1.6+q2*5
            else:xx=x;w=0
            n.location=(xx+.06*math.sin(t*1.7+f),y-1.0*(min(1,w)),zz);n.rotation_euler=(rr.x+w*v+.12*math.sin(t*3+f)+(1-q)*4,rr.y+w*.35,rr.z+w*.5*(1 if f>3 else -1))
        for i in OUT:
            ver(LET[i],True);td=tempo(ALVO[i].x);u=mola(t,td+.1,td+.6,1.3);LET[i].location=ALVO[i]+V((0,2.2*(1-u),0));LET[i].rotation_euler=((1-u)*-.5,0,0);LET[i].scale=(1,)*3
            ver(LET[i],t>td-.1)
        u=sm(t,T0+.95,T0+1.6);p=V((.0,-1.5,0)).lerp(ALVO[IO],u)
        g=mola(t,T0+.62,T0+1.0,1.2) if t>T0+.62 else 0;virar(t,T0+1.15,T0+1.85,p,max(.01,mix(.95*g,RO,u)))
        if t<T0+1.15:MO.rotation_euler=(0,0,(1-g)*-4);ver(MO,g>0)
        fogo(t,[],[],1);CAM.location=V((0,mix(-10.4,-10,sm(t,0,2.5)),0))+tremer(t,[T0+.02,T0+1.0],.05)
    def tempo(x):
        # instante em que a bala passa por x
        if x<-.9:
            u=(x+6)/5.1;return T0+.35*(1-math.sqrt(max(0,1-u)))
        if x<.05:return T0+.35+.65*(x+.9)/.95
        return T0+1.0+.35*math.sqrt(min(1,(x-.05)/7))
elif NOME=='arsenal':
    NA=['Norte','Vaga','Salina','Brasa','Duna','Basalto','Falesia'];LG=[1.75,2.05,1.85,1.45,2.0,2.1,2.2];GG=[arma(n,l) for n,l in zip(NA,LG)];MS=[maco(None,.6) for _ in range(7)];ex=explosao(44,0,9,.5);T0=2.15
    for o in MS:o.rotation_euler=(math.pi/2,0,0)
    def quadro(t):
        e=mola(t,0,.35,1.4);roda=ent(t,1.65,T0,2.4)*1.5+.06*t;fo=ent(t,T0,T0+.55,1.5)
        for i,g in enumerate(GG):
            a=math.pi/2-2*math.pi*i/7+roda*-1;ti=.32+i*.16;u=mola(t,ti,ti+.2,1.2);ver(g,t>ti);R1=.98+g['l']/2;rr=mix(6.5,R1,u)-.1*math.sin(math.pi*pr(t,1.7,T0))*1.5+fo*7
            # cano para fora; a arma aponta para -X no modelo
            g.location=(rr*math.cos(a),-.2,rr*math.sin(a));flip=math.cos(a)>0;g.rotation_euler=Euler((math.pi if flip else 0,math.pi-a+fo*.8,0),'XYZ');g.scale=(1,)*3
            b=a-math.pi/7;tm=ti+.1;k=mola(t,tm,tm+.18,1.5);m=MS[i];ver(m,t>tm);q=mix(1.42,1.36,k)+fo*8;m.location=(q*math.cos(b),mix(-5,-.35,k),q*math.sin(b));m.rotation_euler=Euler((math.pi/2,-(b-math.pi/2)+fo*3,0),'XYZ');m.scale=(.82,)*3
        u=sm(t,T0+.1,T0+.95);virar(t,T0+.4,T0+1.15,V((0,-.5,0)).lerp(ALVO[IO],u),max(.01,mix(.86*e*(1+.12*math.sin(math.pi*pr(t,1.75,T0+.1))),RO,u)))
        if t<T0+.4:MO.rotation_euler=(0,-roda*4*(1-sm(t,T0,T0+.35)) if t<T0 else -(6+.06*T0*4)*(1-sai(t,T0,T0+.38)),0)
        ex(t,T0,(0,-.3,0));fogo(t,[T0,T0+.05],[(0,-.7,0),(0,-.7,0)],1.5);de_tras(t,T0+.42,V((0,0,0)).lerp(ALVO[IO],.5));CAM.location=V((0,mix(-12.6,-10,sm(t,1.9,T0+.7)),0))+tremer(t,[.32+i*.16+.1 for i in range(7)],.022)+tremer(t,[T0],.1)
R1=S.render;R1.engine='BLENDER_EEVEE_NEXT';R1.resolution_x=1280;R1.resolution_y=720;R1.fps=FPS;S.eevee.taa_render_samples=8;S.view_settings.view_transform='Standard';S.frame_start=0;S.frame_end=int(DUR*FPS)-1
def passo(sc,*_):
    t=sc.frame_current/FPS;quadro(t);u=sm(t,3.55,4.5);BAIA.hide_render=u<=0;BE.inputs[1].default_value=.5*u
bpy.app.handlers.frame_change_pre.append(passo)
if SO:
    R1.resolution_percentage=40
    for f in SO:S.frame_set(f);R1.filepath=f'{DEST}/{NOME}-{f:03d}.png';bpy.ops.render.render(write_still=True)
else:
    R1.image_settings.file_format='FFMPEG';q=R1.ffmpeg;q.format='MPEG4';q.codec='H264';q.constant_rate_factor='HIGH';q.gopsize=10;q.ffmpeg_preset='GOOD';R1.filepath=f'{DEST}/{NOME}.mp4';bpy.ops.render.render(animation=True)
print('FEITO',NOME)
