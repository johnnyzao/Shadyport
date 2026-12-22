"""Blender 4.5 background. Chest of drawers from drawn dimensions: three LODs, body + three drawers, one shared material."""
import bpy, json, sys, os
from mathutils import Vector
D=os.path.dirname(os.path.abspath(__file__)); R=json.load(open(D+'/regions.json')); N=1024
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene
m=bpy.data.materials.new('M_HouseFurniture'); m.use_nodes=True; m.use_backface_culling=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']
def tex(n,data):
    t=nt.nodes.new('ShaderNodeTexImage'); t.image=bpy.data.images.load(f'{D}/T_HouseFurniture_{n}.png'); t.image.colorspace_settings.name='Non-Color' if data else 'sRGB'; t.interpolation='Linear'; return t
c=tex('BaseColor',0); nt.links.new(c.outputs[0],b.inputs['Base Color'])
o=tex('ORM',1); s=nt.nodes.new('ShaderNodeSeparateColor'); nt.links.new(o.outputs[0],s.inputs[0]); nt.links.new(s.outputs[1],b.inputs['Roughness']); nt.links.new(s.outputs[2],b.inputs['Metallic'])
n=tex('Normal',1); nm=nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(n.outputs[0],nm.inputs['Color']); nt.links.new(nm.outputs[0],b.inputs['Normal'])
g=bpy.data.node_groups.new('glTF Material Output','ShaderNodeTree'); g.interface.new_socket('Occlusion',in_out='INPUT',socket_type='NodeSocketFloat'); gn=nt.nodes.new('ShaderNodeGroup'); gn.node_tree=g; nt.links.new(s.outputs[0],gn.inputs[0])
class Mesh:
    def __init__(s): s.f=[]
    def poly(s,p,n,uv):   # p points, n per-vertex normals, uv pixels
        p=[Vector(q) for q in p]; k=(p[1]-p[0]).cross(p[2]-p[0]); a=sum((Vector(q) for q in n),Vector())
        if k.dot(a)<0: p,n,uv=p[::-1],n[::-1],uv[::-1]
        s.f.append((p,[Vector(q) for q in n],uv))
    def make(s,name,pivot):
        vs=[];fs=[];ns=[];us=[]
        for p,n,u in s.f: fs.append(range(len(vs),len(vs)+len(p))); vs+=[q-Vector(pivot) for q in p]; ns+=n; us+=u
        me=bpy.data.meshes.new(name); me.from_pydata(vs,[],[list(f) for f in fs]); me.materials.append(m); l=me.uv_layers.new(name='UVMap')
        for i,(x,y) in enumerate(us): l.data[i].uv=(x/N,1-y/N)
        for q in me.polygons: q.use_smooth=True
        me.normals_split_custom_set(ns); ob=bpy.data.objects.new(name,me); ob.location=pivot; sc.collection.objects.link(ob); return ob
def P(reg,ua,va,uo=0,vo=0,ppm=None,su=1,sv=-1,fit=None):
    """Planar projection into a region of the sheet. fit=(length_u,length_v) stretches to it."""
    x,y,w,h=R[reg]; ku,kv=(w/fit[0],h/fit[1]) if fit else (ppm,ppm)
    return lambda q:(min(max(x+su*(q[ua]-uo)*ku,x-3),x+w+3),min(max(y+sv*(q[va]-vo)*kv,y-3),y+h+3))
AX={'-x':(0,0),'+x':(0,1),'-y':(1,0),'+y':(1,1),'-z':(2,0),'+z':(2,1)}
def nrm(f): v=[0,0,0]; v[AX[f][0]]=1 if AX[f][1] else -1; return tuple(v)
def box(M,lo,hi,c,uv,bevel=None):
    """uv: {face: projection}. Missing faces are not built. Bevels only between built faces; big faces keep flat normals."""
    lim=(lo,hi)
    def vert(f,g,h):  # corner of face f towards faces g and h
        q=[0,0,0]; q[AX[f][0]]=lim[AX[f][1]][AX[f][0]]
        for e in (g,h): a,s=AX[e]; q[a]=lim[s][a]+((-c if s else c) if e in uv else 0)
        return tuple(q)
    ax='xyz'
    for f in uv:
        a,b2=[k for k in range(3) if k!=AX[f][0]]; cs=[('-'+ax[a],'-'+ax[b2]),('+'+ax[a],'-'+ax[b2]),('+'+ax[a],'+'+ax[b2]),('-'+ax[a],'+'+ax[b2])]
        p=[vert(f,*k) for k in cs]; M.poly(p,[nrm(f)]*4,[uv[f](q) for q in p])
    if not c: return
    fs=list(uv)
    for i,f in enumerate(fs):
        for g in fs[i+1:]:
            if AX[f][0]==AX[g][0]: continue
            e=ax[3-AX[f][0]-AX[g][0]]; p=[vert(f,g,'-'+e),vert(f,g,'+'+e),vert(g,f,'+'+e),vert(g,f,'-'+e)]
            if bevel=='worn':
                x,y,w,h=R['bevel']; L=min(1,abs(p[0][3-AX[f][0]-AX[g][0]]-p[1][3-AX[f][0]-AX[g][0]])/.83)*w; t=[(x,y+2),(x+L,y+2),(x+L,y+h-2),(x,y+h-2)]
            else:
                own=f if bevel is None or bevel not in (f,g) else bevel; t=[uv[own](q) for q in p]
            M.poly(p,[nrm(f)]*2+[nrm(g)]*2,t)
    for X in ('-x','+x'):
        for Y in ('-y','+y'):
            for Z in ('-z','+z'):
                if X in uv and Y in uv and Z in uv:
                    p=[vert(X,Y,Z),vert(Y,X,Z),vert(Z,X,Y)]; x,y,w,h=R['bevel']
                    t=[(x+4,y+4),(x+8,y+4),(x+6,y+8)] if bevel=='worn' else [uv[bevel or X](q) for q in p]; M.poly(p,[nrm(X),nrm(Y),nrm(Z)],t)
W,DEP,Hh=.80,.48,.90; F=-.212; B=.24; PL=.07; T=.032; IN=W/2-T   # frame front, back, plinth, panel, inner half width
Z0=PL+.030; ZT=Hh-T; GAP=.004; FH=(ZT-Z0-2*GAP-.002)/3; SF=-.198   # slat front plane
ST=634/(2*IN); 
def body(lod):
    M=Mesh(); c=.003 if lod==0 else 0; ov=.003 if lod==0 else 0; BP=372/.48; bd=lambda uo,su=1:P('board',0,2,uo,Hh,BP,su)
    for sgn in (1,-1):
        lo,hi=((F,IN,PL),(B,W/2,Hh)) if sgn>0 else ((F,-W/2,PL),(B,-IN,Hh)); out,inn=('+y','-y') if sgn>0 else ('-y','+y')
        st='post' if sgn<0 else 'edge'
        # viewer's right is -y; the chip sits on the outer edge
        uv={out:bd(F if sgn<0 else B,1 if sgn<0 else -1),inn:P('dark',0,2,F,Hh,su=1,fit=(.46,.84)),'-x':P(st,2,1,Hh,(-W/2 if sgn<0 else IN),su=-1,sv=-1 if sgn<0 else 1,fit=(.83,T)),'+z':P('edge',0,1,F,lo[1],sv=1,fit=(.452,T))}
        if sgn<0: uv['-x']=(lambda q:(R['post'][0]+(Hh-q[2])/.83*622, R['post'][1]+28-(q[1]+W/2)/T*28))
        box(M,lo,hi,c,uv,'worn')
    tp=lambda q:(R['board'][0]+(q[0]-F)*BP, R['board'][1]+654-(q[1]+IN)*BP-40)
    uv={'+z':tp,'-x':P('edge',1,2,IN,Hh,su=-1,fit=(2*IN,T)),'-z':P('dark',1,0,IN,F,su=-1,sv=1,fit=(2*IN,.46))}
    if lod==2: uv.pop('-z')
    box(M,(F,-IN-ov,ZT),(B,IN+ov,Hh),c*.67,uv,'worn')
    uv={'+z':P('dark',1,0,IN,F,su=-1,sv=1,fit=(2*IN,.46)),'-x':P('rail',1,2,IN,Z0,su=-1,fit=(2*IN,.030)),'-z':P('dark',1,0,IN,F,su=-1,sv=1,fit=(2*IN,.46))}
    lip=P('rail',1,0,IN,F,su=-1,sv=1,ppm=622/(2*IN))
    if lod==2: uv.pop('-z')
    box(M,(F,-IN-ov,PL),(B,IN+ov,Z0),c,uv,'worn')
    M.poly([(B-.02,-IN,Z0),(B-.02,IN,Z0),(B-.02,IN,ZT),(B-.02,-IN,ZT)],[(-1,0,0)]*4,[P('dark',1,2,IN,ZT,su=-1,fit=(2*IN,ZT-Z0))(q) for q in [(0,-IN,Z0),(0,IN,Z0),(0,IN,ZT),(0,-IN,ZT)]])
    p=[(B,-W/2,PL),(B,W/2,PL),(B,W/2,Hh),(B,-W/2,Hh)]; M.poly(p,[(1,0,0)]*4,[P('back',1,2,-W/2,Hh,fit=(W,Hh-PL))(q) for q in p])
    pl={'-x':P('plinth',1,2,.365,PL,su=-1,fit=(.80,PL)),'-y':P('plinth',0,2,-.172,PL,fit=(.80,PL)),'+y':P('plinth',0,2,B,PL,su=-1,fit=(.80,PL)),'+x':P('plinth',1,2,-.365,PL,fit=(.80,PL))}
    box(M,(-.172,-.365,0),(B-.004,.365,PL),.002 if lod==0 else 0,pl)
    if lod==0:
        for i in range(3):   # fixed runner and its dark clip, just inside the frame
            z=Z0+i*(FH+GAP)+.001+.098
            for s in (1,-1):
                a,b_=sorted((s*IN,s*(IN-.0045))); f='-y' if s>0 else '+y'
                box(M,(-.135,a,z-.014),(.19,b_,z+.014),0,{f:P('runner',0,2,-.135,z+.014,fit=(.36,.028))})
    return M.make(f'SM_DrawerChest_Body_LOD{lod}',(0,0,0))
def drawer(i,lod):
    M=Mesh(); z=Z0+i*(FH+GAP)+.001; zt=z+FH; hw=IN-.0025; c=.0025 if lod==0 else 0; top=ZT-Z0; pz=(z+zt)/2
    sl=P('slats',1,2,IN,ZT,su=-1,fit=(2*IN,ZT-Z0)); uv={k:sl for k in('-x','+z','-z','-y','+y')}
    th=.020; back=SF+th
    uv={'-x':sl,'+z':lambda q:sl((0,q[1],zt+.0)) if 0 else (sl(q)[0],sl((0,0,zt))[1]+(q[0]-SF)*ST*.6),'-z':lambda q:(sl(q)[0],sl((0,0,z))[1]-(q[0]-SF)*ST*.6),
        '-y':lambda q:(sl((0,-hw,0))[0]-2-(q[0]-SF)*ST,sl(q)[1]),'+y':lambda q:(sl((0,hw,0))[0]+2+(q[0]-SF)*ST,sl(q)[1])}
    if lod==2: uv.pop('-z')
    if lod<2: uv['+x']=P('ply',1,2,-IN,zt,fit=(.75,.27))
    box(M,(SF,-hw,z),(back,hw,zt),c,uv,'-x')
    # handle: bar and two stand-offs, bare edges in the sheet
    hz=pz+.004; r=.012; hx=-.240; bx=hx+.011; hb={'-x':P('handle',1,2,.14,hz+r,su=-1,fit=(.28,.024)),'+z':P('metal',1,0,.14,bx,su=-1,fit=(.28,.011)),'-z':P('metal',1,0,.14,bx,su=-1,fit=(.28,.011))}
    e=lambda s:P('metal',0,2,hx,hz+r,fit=(.2,.024))
    hb['-y']=e(1);hb['+y']=e(1)
    if lod<2: hb['+x']=P('metal',1,2,.14,hz+r,su=-1,fit=(.28,.024))
    box(M,(hx,-.1402,hz-r-.0002),(bx,.1402,hz+r+.0002),.0012 if lod==0 else 0,hb)
    if lod<2:
        for s in (1,-1):
            a,b_=sorted((s*.14,s*.118)); fz=P('metal',1,0,b_,SF,su=-1,fit=(.10,.035)); fy=P('metal',0,2,bx,hz+r,fit=(.2,.024)); q={'+z':fz,'-y':fy,'+y':fy}
            if lod==0: q['-z']=fz
            box(M,(bx-.0013,a,hz-r),(SF,b_,hz+r),0,q)
    # tray
    ty=IN-.014; t=.012; x1=.195; zb=z+.022; zs=z+.205; tz=zb+.008
    sd=lambda su,uo:P('ply',0,2,uo,zs,372/.42,su)
    ed=P('plyedge',0,1,back,0,fit=(.40,.012))
    if lod==2:
        for s in (1,-1): p=[(back,s*ty,zb),(x1,s*ty,zb),(x1,s*ty,zs),(back,s*ty,zs)]; f=sd(1,back); [M.poly(p,[(0,k,0)]*4,[f(q) for q in p]) for k in (1,-1)]
    else:
        for s in (1,-1):
            a,b_=sorted((s*ty,s*(ty-t))); out,inn=('+y','-y') if s>0 else ('-y','+y')
            box(M,(back,a,zb),(x1,b_,zs),0,{out:sd(1,back),inn:sd(1,back),'+z':(lambda a:lambda q:(R['plyedge'][0]+(q[0]-back)/.40*622,R['plyedge'][1]+(q[1]-a)/t*12))(a)})
        w_=lambda q:(R['plyedge'][0]+(q[1]+ty)/.75*622,R['plyedge'][1]+(q[0]-x1+t)/t*12)
        box(M,(x1-t,-ty+t,zb),(x1,ty-t,zs),0,{'-x':P('ply',1,2,-ty,zs,372/.75),'+z':w_})
    y=ty-t if lod<2 else ty; p=[(back,-y,tz),(x1,-y,tz),(x1,y,tz),(back,y,tz)]; fl=P('ply',1,0,-ty,back,fit=(.75,.42),sv=1)
    M.poly(p,[(0,0,1)]*4,[fl(q) for q in p])
    if lod==0:
        zr=z+.098
        for s in (1,-1):
            a,b_=sorted((s*ty,s*(ty+.004))); f='+y' if s>0 else '-y'
            box(M,(back,a,zr-.0125),(.19,b_,zr+.0125),0,{f:P('runner',0,2,back,zr+.0125,fit=(.37,.025)),'+z':P('runner',0,1,back,a,fit=(.37,.2))})
            mt=lambda v:(R['metal'][0]+40+(v[0]-.07)*900+(abs(v[1])-ty)*700,R['metal'][1]+16+(v[2]-zr)*400+(abs(v[1])-ty)*300)
            a,b_=sorted((s*(ty+.0005),s*(ty+.0085))); box(M,(.066,a,zr-.016),(.102,b_,zr+.017),0,{f:mt,'-x':mt,'+z':mt})
    return M.make(f'SM_DrawerChest_Drawer{i}_LOD{lod}',(SF,0,pz))
tri=lambda o:sum(len(p.vertices)-2 for p in o.data.polygons); rep={}
for l in range(3):
    obs=[body(l)]+[drawer(i,l) for i in range(3)]; rep[f'LOD{l}']=dict(body=tri(obs[0]),drawer=tri(obs[1]),total=sum(map(tri,obs)),verts=sum(len(set((tuple(round(x,5) for x in v.co)) for v in o.data.vertices)) for o in obs))
    pts=[o.location+v.co for o in obs for v in o.data.vertices]; rep[f'LOD{l}']['size_cm']=[round((max(p[k] for p in pts)-min(p[k] for p in pts))*100,2) for k in range(3)]
    bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in obs]; bpy.context.view_layer.objects.active=obs[0]
    bpy.ops.export_scene.gltf(filepath=f'{D}/SM_DrawerChest_LOD{l}.glb',use_selection=True,export_tangents=True,export_apply=False,export_image_format='AUTO')
    for o in obs: o.hide_render=l>0; o.hide_set(l>0)
rep['motion']=dict(axis='-X Blender, +X Unreal',travel_cm=32.64,pivots_cm=[[round(v*100,2) for v in bpy.data.objects[f'SM_DrawerChest_Drawer{i}_LOD0'].location] for i in range(3)])
bpy.ops.file.pack_all(); bpy.ops.wm.save_as_mainfile(filepath=D+'/DrawerChest.blend'); json.dump(rep,open(D+'/report.json','w'),indent=1); print('REP',json.dumps(rep))
