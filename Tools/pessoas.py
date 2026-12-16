"""Fit and dress two original adult profiles with CC0 MakeHuman mesh data.
Blender 4.5 in background mode. See Assets/Personagens/Modelos/README.md for inputs.
"""
from pathlib import Path
import gzip, json, zipfile, re, sys, math
import numpy as np
ROOT=Path(__file__).resolve().parents[1]
CACHE=ROOT/'.artifacts/human-shadyport'
OUT=ROOT/'Assets/Personagens/Importacao'
MODEL=ROOT/'Assets/Personagens/Modelos'
for directory in (OUT, MODEL): directory.mkdir(exist_ok=True,parents=True)
pack=zipfile.ZipFile(CACHE/'system.zip')
tools=zipfile.ZipFile(CACHE/'mpfb.zip')
def data(path):
    return tools.read('mpfb2-master/src/mpfb/data/'+path)
def obj(blob):
    coords=[]; uv=[]; faces=[]; groups={}; group='default'
    for row in blob.decode('utf-8-sig').splitlines():
        bits=row.split()
        if not bits: continue
        if bits[0]=='v': coords.append([float(c) for c in bits[1:4]])
        if bits[0]=='vt': uv.append([float(c) for c in bits[1:3]])
        if bits[0]=='g': group=bits[1]
        if bits[0]=='f':
            face=[tuple(int(c)-1 for c in pair.split('/')[:2]) for pair in bits[1:]]
            groups.setdefault(group,set()).update(i[0] for i in face)
            if group=='body' or not group.startswith(('helper-','joint-')): faces.append(face)
    return np.array(coords),uv,faces,groups
raw,skin_uv,skin_faces,groups=obj(data('3dobjs/base.obj'))
rig=json.loads(data('rigs/standard/rig.game_engine.json'))
weights=json.loads(data('rigs/standard/weights.game_engine.json'))['weights']
names=list(weights)
W=np.zeros((len(raw),len(names)))
for k,vs in weights.items():
    for index,value in vs: W[index,names.index(k)]=value

def shape(sex):
    male=sex=='male'
    body=raw.copy()
    def morph(category,target,amount):
        blob=gzip.decompress(data(f'targets/{category}/{target}.target.gz'))
        a=np.array([line.split() for line in blob.splitlines() if line[:1].isdigit()],float)
        if a.size==0: return
        body[a[:,0].astype(int)]+=amount*a[:,1:4]
    morph('macrodetails',f'caucasian-{sex}-young',.73 if male else .94)
    morph('macrodetails',f'caucasian-{sex}-old',.27 if male else .06)
    for age,mix in [('young',.73 if male else .94),('old',.27 if male else .06)]:
        muscle=.47 if male else .22
        for strength,fraction in [('max',muscle),('average',1-muscle)]:
            morph('macrodetails',f'universal-{sex}-{age}-{strength}muscle-averageweight',mix*fraction)
    morph('chin','chin-width-incr' if male else 'chin-width-decr',.25 if male else .14)
    morph('nose','nose-curve-convex' if male else 'nose-curve-concave',.38 if male else .16)
    morph('nose','nose-point-width-incr',.15 if male else .08)
    morph('chin','chin-prominent-incr',.23 if male else .12)
    for side in ['r','l']:
        morph('cheek',side+'-cheek-bones-incr',.31 if male else .37)
        morph('cheek',side+'-cheek-volume-decr',.23 if male else .16)
        morph('eyes',side+'-eye-height1-decr',.18)
    morph('mouth','mouth-angles-up',.08 if male else .16)
    return body

def proxy(name,body):
    path=next(x for x in pack.namelist() if x.endswith('/'+name+'.mhclo'))
    spec=pack.read(path).decode('utf-8-sig')
    objpath=path.rsplit('/',1)[0]+'/'+re.search(r'(?m)^obj_file\s+(\S+)',spec)[1]
    base,uv,faces,_=obj(pack.read(objpath))
    scale=np.ones(3)
    for axis,i,j,length in re.findall(r'([xyz])_scale\s+(\d+)\s+(\d+)\s+([\d.]+)',spec):
        dim='xyz'.index(axis)
        scale[dim]=abs(body[int(i),dim]-body[int(j),dim])/float(length)
    rows=[]
    mask=set()
    for line in spec.split('verts 0',1)[1].split('delete_verts')[0].splitlines():
        fields=line.split()
        if not fields or not fields[0].isdigit(): continue
        if len(fields)==1: fields=[fields[0]]*3+[1,0,0,0,0,0]
        rows.append(fields[:9])
    if 'delete_verts' in spec:
        for i,j in re.findall(r'(\d+)(?:\s*-\s*(\d+))?',spec.split('delete_verts')[1]):
            mask.update(range(int(i),int(j or i)+1))
    arr=np.array(rows,float)
    assert len(arr)==len(base),name
    indices=arr[:,:3].astype(int)
    coeff=arr[:,3:6]
    pos=(body[indices]*coeff[:,:,None]).sum(1)+scale*arr[:,6:9]
    local=(W[indices]*coeff[:,:,None]).sum(1).clip(0,1)
    return pos,uv,faces,local,mask

def axes(coords):
    return coords[:,[0,2,1]]*np.array([.1,-.1,.1])

def sculpt_hair(body,eyes,male):
    from mathutils import Vector
    from mathutils.bvhtree import BVHTree

    # Project the cap onto the morphed scalp before transferring it to the game rig.
    gaze=eyes.mean(0)
    scalp=BVHTree.FromPolygons(axes(body).tolist(),[[v for v,_ in face] for face in skin_faces])
    centre=Vector((0.,gaze[1]+.067,gaze[2]+.025))
    vertices=[]
    uv=[]
    faces=[]

    def rings(columns,rows,point):
        offset=len(vertices)
        for row in range(rows):
            for col in range(columns):
                u,t=col/columns,row/(rows-1)
                vertices.append(tuple(point(math.tau*u,t)))
                uv.append((u,t))
                if row:
                    a=offset+(row-1)*columns+col
                    b=offset+(row-1)*columns+(col+1)%columns
                    faces.append(tuple((i,i) for i in [a,b,b+columns,a+columns]))

    def scalp_point(bearing,t):
        front=math.cos(bearing)
        hairline=-.48+.92*((front+1)*.5)**1.35
        temple=math.exp(-((abs(math.remainder(bearing,math.tau))-1.22)/.23)**2)
        hairline-=temple*(.28 if male else .19)
        hairline+=.10*math.sin(2*bearing)*max(0.,front)
        if male:
            fringe=math.exp(-(math.remainder(bearing+.33,math.tau)/.28)**2)
            hairline-=.24*fringe
            hairline+=.035*math.sin(12.*bearing)*max(0.,front)
        else:
            part=math.exp(-(math.remainder(bearing+.19,math.tau)/.16)**2)
            hairline+=.09*part-.07*math.sin(3.*bearing)*max(0.,front)
        elevation=hairline+(math.pi*.497-hairline)*t
        direction=Vector((math.sin(bearing)*math.cos(elevation),-front*math.cos(elevation),math.sin(elevation)))
        point,normal,_,_=scalp.ray_cast(centre,direction,.23)
        if point is None:
            point=centre+.088*direction
            normal=direction
        flow=bearing+(1.65 if male else .29)*t+.23*math.sin(bearing*2.)*t
        grooves=(.5+.5*math.sin((11 if male else 17)*flow))**2
        part=math.exp(-(math.remainder(bearing+.34-.72*t,math.tau)/.135)**2)*max(0.,front)
        height=.0035+.0024*max(0.,math.sin(elevation))
        height+=(.0087 if male else .0046)*grooves*math.cos(elevation)**2
        if male:
            quiff=math.exp(-(math.remainder(bearing+.21-.48*t,math.tau)/.71)**2)
            height+=.016*quiff*math.sin(math.pi*t)**2
        height-=part*(.005 if male else .003)*math.sin(math.pi*t)
        return point+normal*(-.001+min(1.,t*12.)*height)

    def pole(start,columns,point,texture_uv,top=True):
        tip=len(vertices)
        vertices.append(tuple(point))
        uv.append(texture_uv)
        for col in range(columns):
            pair=[start+col,start+(col+1)%columns]
            faces.append(tuple((i,i) for i in (pair if top else pair[::-1])+[tip]))

    rings(96,26,scalp_point)
    crown,_,_,_=scalp.ray_cast(centre,Vector((0.,0.,1.)),.23)
    pole(len(vertices)-96,96,crown+Vector((0.,0.,.005)),(.5,1.))
    if not male:
        # A low knot with broad overlapping ridges keeps the neck silhouette legible.
        back,_,_,_=scalp.ray_cast(centre,Vector((0.,1.,-.28)).normalized(),.23)
        back+=Vector((-.012,.009,-.009))

        def knot_point(azimuth,t):
            elevation=(t-.5)*math.pi*.98
            relief=1.+.065*math.sin(8.*azimuth+6.*elevation)
            radius=math.cos(elevation)*relief
            return back+Vector((.040*math.sin(azimuth)*radius,-.035*math.cos(azimuth)*radius,.031*math.sin(elevation)))

        knot_start=len(vertices)
        rings(48,19,knot_point)
        pole(len(vertices)-48,48,back+Vector((0.,0.,.031)),(.5,1.))
        pole(knot_start,48,back+Vector((0.,0.,-.031)),(.5,0.),top=False)

    hair_weights=np.zeros((len(vertices),len(names)))
    hair_weights[:,names.index('head')]=1.
    return np.array(vertices),uv,faces,hair_weights,None


def outfit(male):
    return 'male_casualsuit05' if male else 'male_casualsuit01'


def diffuse(model):
    return next(x for x in pack.namelist() if x.endswith(('/'+model+'_diffuse.png','/'+model+'.png')))


def pieces(sex):
    male=sex=='male'
    body=shape(sex)
    parts={}
    mask=set()
    for label,model,tex in [
        ('Coat',outfit(male),None),
        ('Shoes','shoes01' if male else 'shoes06',None),
        ('Eyes','high-poly','eyes/materials/bluegreen_eye.png' if male else 'eyes/materials/green_eye.png'),
        ('Brow','eyebrow008' if male else 'eyebrow002',None),
        ('Lash','eyelashes01' if male else 'eyelashes03',None)]:
        pos,uv,faces,local,hidden=proxy(model,body)
        if label in ('Eyes','Lash','Brow'):
            local[:]=0; local[:,names.index('head')]=1
        else: mask.update(hidden)
        if not tex:
            tex=diffuse(model)
        parts[label]=(axes(pos),uv,faces,local,tex)
    parts['Hair']=sculpt_hair(body,parts['Eyes'][0],male)
    # Omit the fully clothed torso and legs, including any hidden interior polygons.
    keep=[f for f in skin_faces if not all(i[0] in mask for i in f)]
    parts['Skin']=(axes(body),skin_uv,keep,W.copy(),f'skins/young_caucasian_{sex}/young_lightskinned_{sex}_diffuse.png')
    joints={name:axes(body[list(groups[bn['head']['cube_name']])]).mean(0) for name,bn in rig.items()}
    for label,(coords,uv,faces,w,tex) in parts.items():
        subset=np.unique([idx for face in faces for idx,uvindex in face])
        print(label,len(faces),np.round(coords[subset].min(0),3),np.round(coords[subset].max(0),3),sum(w[subset].sum(1)<.01))
    return parts,joints

def warp(parts,joints,armature):
    from mathutils import Vector
    target={bone.name:np.array(armature.matrix_world@bone.head_local) for bone in armature.data.bones}
    target['Root']=np.zeros(3)
    # Map the three thoracic pivots onto the five-spine game skeleton.
    rename={'Root':'root','spine_03':'spine_04','spine_02':'spine_03'}
    t={k:target.get(rename.get(k,k),target.get(k)) for k in names}
    rotations={}; scales={}
    height=(target['head'][2]+.16)/(joints['head'][2]-joints['Root'][2]+.16)
    for k in names:
        rot=np.identity(3); scale=height
        tail=None
        if k.startswith(('lowerarm','upperarm','calf','thigh','foot','hand')):
            tail={'lowerarm':'hand','upperarm':'lowerarm','calf':'foot','thigh':'calf','foot':'ball','hand':'middle_01'}[k[:-2]]+k[-2:]
        elif k.startswith(('index','middle','ring','pinky','thumb')) and k[-3] in '12':
            tail=k[:-3]+str(int(k[-3])+1)+k[-2:]
        elif k.startswith(('spine','pelvis','neck')):
            tail={'pelvis':'spine_01','spine_01':'spine_02','spine_02':'spine_03','spine_03':'neck_01','neck_01':'head'}[k]
        if tail:
            a=joints[tail]-joints[k]; b=t[tail]-t[k]
            rot=np.array(Vector(a).rotation_difference(Vector(b)).to_matrix())
            if k.startswith(('hand','lowerarm','upperarm','thigh','calf','foot','thumb','middle','index','pinky','ring')):
                scale=np.clip(np.linalg.norm(b)/np.linalg.norm(a),.84,1.19)
        if k.startswith(('spine','neck','pelvis','clavicle')): rot=np.identity(3)
        if k=='head': scale=1.018 if height>1.06 else 1.0
        rotations[k]=rot; scales[k]=scale
    for label,(coords,uv,faces,w,tex) in parts.items():
        w[w<.012]=0
        w/=np.maximum(1e-8,w.sum(1,keepdims=True))
        dst=np.zeros_like(coords)
        for column,k in enumerate(names):
            idx=w[:,column]>.0
            if not idx.any(): continue
            anchor=t[k]
            if k.startswith('clavicle'):
                # Preserve the shape at the neck instead of translating the clavicle ends inwards.
                anchor=t['neck_01']+height*(joints[k]-joints['neck_01'])
            if k.startswith(('pelvis','spine')):
                anchor=t['pelvis']+(joints[k]-joints['pelvis'])*(t['neck_01'][2]-t['pelvis'][2])/(joints['neck_01'][2]-joints['pelvis'][2])
            dst[idx]+=((coords[idx]-joints[k])@rotations[k].T*scales[k]+anchor)*w[idx,column,None]
        if label=='Shoes':
            floor=dst[:,2].min()
            dst[:,2]-=floor
            # Tuck the sock cuffs inside the fitted jeans.
            cuff=np.clip((dst[:,2]-.09)/.048,0,1)
            for side in (-1,1):
                take=side*dst[:,0]>0
                ankle=t['foot_l' if side>0 else 'foot_r']
                dst[take,:2]+=(ankle[:2]-dst[take,:2])*cuff[take,None]*.42
        coords[:]=dst
    return rename

ROUGHNESS={'Eyes':.48,'Skin':.79,'Hair':.87,'Coat':.91,'Shoes':.84,'Brow':.85,'Lash':.82,'Gloves':.89}
SPECULAR={'Eyes':.28,'Skin':.21}
TEXTURE_LIMIT={'Hair':64,'Brow':256,'Lash':256,'Eyes':512,'Shoes':512,'Coat':1024,'Skin':1024}


def clay_texture(bpy,name,kind,tex):
    path=OUT/('T_'+name+'.png')
    limit=TEXTURE_LIMIT[kind]
    male=name.startswith('Duarte')
    if kind=='Hair':
        image=bpy.data.images.new(path.name,limit,limit,alpha=False)
        hairline=np.linspace(0,1,limit,dtype=np.float32)[:,None]
        hair=np.array((.19,.137,.113) if male else (.26,.158,.126),dtype=np.float32)
        clay=np.ones((limit,limit,4),dtype=np.float32)
        clay[:,:,:3]=hair*(.91+.18*hairline[:,:,None])
    else:
        path.write_bytes(pack.read(tex))
        image=bpy.data.images.load(str(path))
        width,height=image.size
        factor=min(1.,limit/max(width,height))
        width,height=max(1,round(width*factor)),max(1,round(height*factor))
        image.scale(width,height)
        clay=np.empty(width*height*4,dtype=np.float32)
        image.pixels.foreach_get(clay)
        clay=clay.reshape(height,width,4)
        rgb=clay[:,:,:3]
        light=rgb@np.array((.2126,.7152,.0722),dtype=np.float32)
        luma=light[:,:,None]
        # Retain low-frequency variation from the atlas and soften painted surface noise.
        if kind in {'Skin','Coat','Shoes'}:
            low=light.copy()
            for step in (1,2,4):
                low=(low*4.+np.roll(low,step,0)+np.roll(low,-step,0)+np.roll(low,step,1)+np.roll(low,-step,1))/8.
            luma=(.30*light+.70*low)[:,:,None]
        if kind=='Skin':
            base=np.array((.68,.455,.337) if male else (.754,.523,.407),dtype=np.float32)
            warm=np.clip(rgb[:,:,0]-rgb[:,:,1]-.12,0,.24)[:,:,None]
            rgb[:]=base*(.68+.46*luma)+.24*(rgb-light[:,:,None])+warm*np.array((.04,-.10,-.09))
        elif kind=='Coat':
            base=np.array((.373,.424,.363) if male else (.548,.316,.259),dtype=np.float32)
            # Each atlas packs the two trouser panels away from the jacket islands.
            # Keep padding around the trouser UVs for filtering and mip generation.
            u=(np.arange(width)+.5)/width
            v=(np.arange(height)+.5)/height
            if male:
                trousers=(v[:,None]<.448)&(u[None,:]<.605)
            else:
                trousers=np.broadcast_to((u>.345)&(u<.718),(height,width))
            slate=np.array((.215,.247,.274),dtype=np.float32)
            bright=np.clip((luma-.13)*1.80,0.,1.)
            rgb[:]=base*(.45+.81*bright)+.12*(rgb-light[:,:,None])
            rgb[trousers]=slate*(.62+.51*bright[trousers])
        elif kind=='Shoes':
            base=np.array((.315,.264,.216) if male else (.289,.24,.221),dtype=np.float32)
            rgb[:]=base*(.60+.82*luma)+.10*(rgb-light[:,:,None])
        elif kind=='Eyes':
            # Warm off-white sclera, restrained chroma in the iris, a legible dark pupil.
            smooth=rgb.copy()
            for step in (1,2,3):
                smooth=(smooth*4.+np.roll(smooth,step,0)+np.roll(smooth,-step,0)+np.roll(smooth,step,1)+np.roll(smooth,-step,1))/8.
            softened=.17*rgb+.83*smooth
            tone=softened@np.array((.2126,.7152,.0722),dtype=np.float32)
            rgb[:]=tone[:,:,None]*.77+np.array((.056,.048,.036))+.36*(softened-tone[:,:,None])
        else:
            base=np.array((.214,.157,.129) if male else (.252,.157,.132),dtype=np.float32)
            rgb[:]=base*(.74+.39*luma)
    np.clip(clay,0.,1.,out=clay)
    image.pixels.foreach_set(clay.ravel())
    image.filepath_raw=str(path)
    image.file_format='PNG'
    image.save()
    print('CLAY_TEXTURE',name,tuple(image.size),path.stat().st_size,flush=True)
    return image


def material(name,tex):
    import bpy
    kind=name.rsplit('_',1)[1]
    mat=bpy.data.materials.new(name)
    mat.use_nodes=True
    nodes=mat.node_tree.nodes
    shader=nodes.get('Principled BSDF')
    shader.inputs['Roughness'].default_value=ROUGHNESS[kind]
    shader.inputs['Specular IOR Level'].default_value=SPECULAR.get(kind,.18)
    src=nodes.new('ShaderNodeTexImage')
    src.image=clay_texture(bpy,name,kind,tex)
    src.location=(-560,340)
    mat.node_tree.links.new(src.outputs['Color'],shader.inputs['Base Color'])
    if kind in {'Eyes','Brow','Lash'}:
        mat.surface_render_method='DITHERED'
        mat.node_tree.links.new(src.outputs['Alpha'],shader.inputs['Alpha'])
    return mat

def build(sex):
    import bpy
    from mathutils import Vector
    bpy.ops.wm.read_factory_settings(use_empty=True)
    male=sex=='male'
    key='Duarte' if male else 'Leonor'
    src='Manny' if male else 'Quinn'
    bpy.ops.import_scene.fbx(filepath=str(CACHE/(src+'.fbx')),use_anim=False)
    armature=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
    mw=armature.matrix_world.copy()
    armature.parent=None
    armature.matrix_world=mw
    for o in list(bpy.context.scene.objects):
        if o!=armature: bpy.data.objects.remove(o,do_unlink=True)
    parts,joints=pieces(sex)
    rename=warp(parts,joints,armature)
    objects=[]
    for label,(coords,uv,faces,w,tex) in parts.items():
        used=np.unique([idx for face in faces for idx,uvindex in face])
        translate=dict(zip(used,range(len(used))))
        mesh=bpy.data.meshes.new(key+'_'+label)
        mesh.from_pydata(coords[used].tolist(),[],[[translate[v] for v,t in f] for f in faces])
        mesh.update()
        uvl=mesh.uv_layers.new(name='UVMap')
        uvl.data.foreach_set('uv',np.asarray([uv[t] for f in faces for v,t in f],dtype=np.float32).reshape(-1))
        mesh.polygons.foreach_set('use_smooth',np.ones(len(mesh.polygons),dtype=bool))
        obj=bpy.data.objects.new(mesh.name,mesh)
        bpy.context.collection.objects.link(obj)
        mesh.materials.append(material(key+'_'+label,tex))
        for column,k in enumerate(names):
            values=w[used,column]
            if values.max()<=0: continue
            group=obj.vertex_groups.new(name=rename.get(k,k))
            for idx in np.nonzero(values>0)[0]:
                group.add([int(idx)],float(values[idx]),'REPLACE')
        if label in ['Coat','Skin','Shoes']:
            bpy.context.view_layer.objects.active=obj
            sd=obj.modifiers.new('Surface','SUBSURF')
            sd.levels=1
            sd.uv_smooth='PRESERVE_BOUNDARIES'
            bpy.ops.object.modifier_apply(modifier=sd.name)
        if label=='Skin':
            # A separate surface allows the customizer to tint the finger and wrist geometry.
            hand=bpy.data.materials.new(key+'_Gloves')
            hand.use_nodes=True
            shader=hand.node_tree.nodes.get('Principled BSDF')
            shader.inputs['Base Color'].default_value=(.057,.080,.092,1.)
            shader.inputs['Roughness'].default_value=ROUGHNESS['Gloves']
            shader.inputs['Specular IOR Level'].default_value=.18
            mesh=obj.data
            mesh.materials.append(hand)
            guards=[v.co.z<1.20 and abs(v.co.x)>.35 for v in mesh.vertices]
            for f in mesh.polygons:
                if all(guards[idx] for idx in f.vertices): f.material_index=1
        obj.parent=armature
        obj.matrix_parent_inverse=armature.matrix_world.inverted()
        obj.modifiers.new('Rig','ARMATURE').object=armature
        objects.append(obj)
    bpy.ops.object.select_all(action='DESELECT')
    for o in objects: o.select_set(True)
    bpy.context.view_layer.objects.active=objects[0]
    bpy.ops.object.join()
    character=bpy.context.object
    character.name='SK_'+key
    character.data.name=character.name
    armature.select_set(True)
    bpy.context.view_layer.update()
    print('HUMAN',key,character.dimensions,armature.scale,len(character.data.vertices),flush=True)
    bpy.ops.export_scene.fbx(filepath=str(OUT/('SK_'+key+'.fbx')),use_selection=True,object_types={'ARMATURE','MESH'},
        add_leaf_bones=False,bake_anim=False,mesh_smooth_type='FACE',use_armature_deform_only=False,
        use_mesh_modifiers=False,axis_forward='-Z',axis_up='Y',path_mode='STRIP')
    save_portable(bpy,key)


def save_portable(bpy,key):
    bpy.ops.export_scene.gltf(filepath=str(MODEL/(key+'.glb')),export_format='GLB',use_selection=True,
        export_animations=False,export_all_influences=False,export_yup=True)
    bpy.data.orphans_purge(do_recursive=True)
    bpy.ops.file.pack_all()
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(MODEL/(key+'.blend')),compress=True)


def refresh_coat(key):
    import bpy
    bpy.ops.wm.open_mainfile(filepath=str(MODEL/(key+'.blend')))
    material_name=key+'_Coat'
    material=bpy.data.materials[material_name]
    source=next(node for node in material.node_tree.nodes if node.type=='TEX_IMAGE')
    source.image=clay_texture(bpy,material_name,'Coat',diffuse(outfit(key=='Duarte')))
    save_portable(bpy,key)


if __name__=='__main__':
    if '--coat-colors' in sys.argv:
        for key in ('Duarte','Leonor'): refresh_coat(key)
    else:
        for sex in ('male','female'): build(sex)

