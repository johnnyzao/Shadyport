from pathlib import Path
import bpy as b, bmesh, json
from mathutils import Vector as V
from math import sin,cos,tau
P=Path(__file__).resolve().parent
b.ops.wm.read_factory_settings(use_empty=True)
b.context.preferences.filepaths.save_version=0
colors=dict(Pot=(.19,.062,.032),Soil=(.055,.026,.014),Stem=(.13,.083,.026),Leaf=(.068,.26,.034),Fruit=(.58,.026,.009),Dry=(.34,.16,.035))
rough=dict(Pot=.68,Soil=.97,Stem=.84,Leaf=.55,Fruit=.48,Dry=.88)
mats={}
for k,c in colors.items():
    m=mats[k]=b.data.materials.new('M_'+k)
    m.diffuse_color=(*c,1)
    m.use_nodes=True
    shader=m.node_tree.nodes.get('Principled BSDF')
    shader.inputs['Base Color'].default_value=(*c,1)
    shader.inputs['Roughness'].default_value=rough[k]
    if k=='Leaf':
        im=b.data.images.new('T_CocaLeaf',128,128)
        pixels=[]
        for y in range(128):
            for x in range(128):
                t=y/127
                w=abs(x/63.5-1)
                g=.78+.22*t+.42*(w<.026)+.11*(abs(sin(29*t-4*w))<.13)
                pixels.extend([*(v*g for v in c),1])
        im.pixels[:]=pixels
        im.filepath_raw=str(P/'T_CocaLeaf.png')
        im.file_format='PNG'
        im.save()
        im.pack()
        node=m.node_tree.nodes.new('ShaderNodeTexImage')
        node.image=im
        m.node_tree.links.new(node.outputs[0],shader.inputs[0])
def part(k,vs,fs,uv=None):
    me=b.data.meshes.new(k)
    me.from_pydata([v*.01 for v in vs],[],fs)
    assert not me.validate()
    bm=bmesh.new()
    bm.from_mesh(me)
    if uv is None:
        bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
        assert all(e.is_manifold for e in bm.edges) and bm.calc_volume(signed=True)>0
    else:
        assert sum(e.is_boundary for e in bm.edges)==12
    bm.to_mesh(me)
    bm.free()
    me.update()
    assert min(p.area for p in me.polygons)>1e-10
    if uv:
        layer=me.uv_layers.new()
        for l in me.loops: layer.data[l.index].uv=uv[l.vertex_index]
    me.materials.append(mats[k])
    ob=b.data.objects.new(k,me)
    coll.objects.link(ob)
    ob.parent=root
    ob.select_set(True)
    return sum(len(p.vertices)-2 for p in me.polygons)
Z=V((0,0,1))
def turn(k,a,d,profile,n):
    x=d.orthogonal().normalized()
    y=d.cross(x).normalized()
    vs=[a+d*h+r*(x*cos(tau*i/n)+y*sin(tau*i/n)) for h,r in profile for i in range(n)]
    faces=[(j+i,j+(i+1)%n,j+n+(i+1)%n,j+n+i) for j in range(0,len(vs)-n,n) for i in range(n)]
    return part(k,vs,faces+[tuple(reversed(range(n))),tuple(range(len(vs)-n,len(vs)))])
def leaf(p,x,size,dry):
    y=Z.cross(x)
    vs=[]; uv=[]; fs=[]
    for i in range(7):
        t=i/6
        for j in ([0] if i in (0,6) else [-1,0,1]):
            vs.append(p+size*(x*t+y*j*.213*sin(t*3.14159)+Z*((-.93 if dry else .09)*t+.19*sin(3.14159*t)+.05*abs(j))))
            uv.append((.5+j*.5,t))
    for j in range(2):
        fs.extend([(0,2+j,1+j),(13+j,14+j,16)])
        for i in range(1,13,3): fs.append((i+j,i+j+3,i+j+4,i+j+1))
    return part('Dry' if dry else 'Leaf',vs,fs,uv)
report={}
for state,height,count in [('Empty',0,0),('Cutting',16,3),('Young',39,7),('Ready',68,14),('Harvested',68,14),('Dry',68,14),('Wild',68,14)]:
    b.ops.object.select_all(action='DESELECT')
    name='SM_Coca_'+state
    coll=b.data.collections.new(state)
    b.context.scene.collection.children.link(coll)
    root=b.data.objects.new(name,None)
    coll.objects.link(root)
    root.select_set(True)
    tris=0
    z=0 if state=='Wild' else 21
    if z:
        tris+=turn('Pot',V(),Z,[(0,11),(.6,11.6),(20,14.9),(20.3,16),(23.6,16),(24,15.6),(24,14.5),(23.6,14.2),(20,13.8),(1,10.6)],32)
        tris+=turn('Soil',V(),Z,[(19,13.7),(21,13.92)],32)
    if count:
        tris+=turn('Stem',Z*z,Z,[(0,.86),(height,.24)],9)
    for i in range(count):
        x=V((cos(i*2.4),sin(i*2.4),0))
        t=i/count
        p=Z*(z+height*(.18+.54*t))
        d=(x*(.21-.12*t)+Z*(.18+.095*t))*height
        tris+=turn('Stem',p,d,[(0,.36),(1,.13)],6)
        if state in ('Ready','Wild') and i%3==0:
            tris+=turn('Fruit',p+d*.64,Z,[(-2.2,.35),(-1.3,1),(-.35,.86),(.1,.26)],8)
        if state=='Harvested' or (state=='Dry' and i%3): continue
        for j in range(1 if state in ('Cutting','Dry') else 5):
            angle=[0,1,-1,1.35,-1.35][j]
            tris+=leaf(p+d*(1-.15*j),x*cos(angle)+Z.cross(x)*sin(angle),min(14,height*.45)*(1-.18*t),state=='Dry')
    assert tris<=10000
    report[name]=dict(tris=tris,height=z+height if count else 24,slots=sorted({o.data.materials[0].name for o in coll.objects if o.type=='MESH'}))
    b.ops.export_scene.gltf(filepath=str(P/(name+'.glb')),use_selection=True)
    b.ops.export_scene.fbx(filepath=str(P/(name+'.fbx')),use_selection=True,object_types={'MESH'},bake_anim=False,apply_scale_options='FBX_SCALE_UNITS')
    root.location.x=len(report)-1
b.ops.wm.save_as_mainfile(filepath=str(P/'Coca.blend'))
(P/'manifest.json').write_text(json.dumps(dict(states=report,colors=colors,rough=rough),indent=2))
