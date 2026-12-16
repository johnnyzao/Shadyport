"""Generate eight facial presets and streetwear for the Shadyport avatar meshes.

Run from the root with Blender 4.5 in background mode. The input Blender files
are the original C2 editions, preserved in the previous edition folder. Exports
remain in .artifacts/human-shadyport/rostos until their review is complete.
"""
from pathlib import Path
import math
import sys
import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

ROOT=Path.cwd()
OUTPUT=ROOT/'.artifacts/human-shadyport/rostos'
FBX=OUTPUT/'FBX'
INPUT=OUTPUT/'C2'
for folder in (OUTPUT,FBX):
    folder.mkdir(exist_ok=True,parents=True)

# jaw width, cheekbone width, chin length, nose depth, brow height, skull width, mouth width
FACES=(
    (.105,.025,.004,.002,-.002,.036,.025),
    (-.095,-.025,.010,.005,.002,-.042,-.050),
    (.066,.065,-.006,-.003,-.002,.055,.070),
    (-.065,.070,.001,.004,.003,-.024,.082),
    (.110,-.030,.006,-.004,.001,.052,-.060),
    (.005,0.,0.,.00024,0.,0.,0.),
    (-.070,.034,-.009,.002,.005,.028,.045),
    (.040,-.065,.010,-.004,-.003,-.047,.062),
)
NEUTRAL=5

def clamp(x):
    return np.clip(x,0.,1.)

def smooth(low,high,x):
    t=clamp((x-low)/(high-low))
    return t*t*(3.-2.*t)

def bell(x,centre,width):
    return np.exp(-((x-centre)/width)**2)

def coordinates(mesh):
    xyz=np.empty(len(mesh.vertices)*3,dtype=np.float32)
    mesh.vertices.foreach_get('co',xyz)
    return xyz.reshape(-1,3)

def preset(xyz,p,sex,baseline=False):
    """Apply a continuous warp to the face, sockets, eyelashes and scalp."""
    male=sex=='Duarte'
    x,y,z=xyz.T
    z=z+(0 if male else .009)
    y=y-(0 if male else .014)
    jaw,cheek,chin,nose,brow,skull,mouth=p
    taper=smooth(1.544,1.608,z)
    front=1.-smooth(-.09,-.02,y)
    j=bell(z,1.612,.034)
    c=bell(z,1.651,.034)
    s=smooth(1.668,1.748,z)
    a=np.abs(x)
    chin_mask=bell(a,0,.048)*bell(z,1.606,.019)*front
    br=bell(a,.034,.027)*bell(z,1.675,.016)*front
    nose_mask=bell(a,0,.032)*bell(z,1.647,.029)*front
    lips=bell(a,0,.04)*bell(z,1.625,.008)*front
    d=np.zeros_like(xyz)
    if baseline:
        jaw+=.185 if male else .075
        cheek+=.075 if male else .08
        chin+=.006 if male else .003
        skull+=.035
        brow-=.002
        # The inner eyebrow sits lower. The outer third of each brow arches.
        d[:,2]+=(.006*smooth(.018,.047,a)-.004)*(br if male else .65*br)
        d[:,1]-=.0023*br
        d[:,1]-=.0050*chin_mask
        d[:,2]-=.0014*bell(a,.026,.008)*bell(z,1.623,.008)*front
        d[:,0]+=.0012*bell(z,1.64,.045)*taper
    ear_protect=1.-.83*smooth(.063,.080,a)*bell(z,1.643,.039)
    face_shape=(jaw*j*(.34+.66*front)+cheek*c*(.32+.68*front))*ear_protect
    d[:,0]+=taper*x*(face_shape+skull*s+mouth*lips)
    d[:,1]-=nose*nose_mask+.23*chin*chin_mask
    d[:,2]-=chin*chin_mask
    d[:,2]+=brow*br
    d[:,1]-=.009*cheek*c*bell(a,.053,.027)*front
    return xyz+d

def one_slot_vertices(mesh,slot):
    return {i for face in mesh.polygons if face.material_index==slot for i in face.vertices}

def image_for(material):
    return next(node.image for node in material.node_tree.nodes if node.type=='TEX_IMAGE')

def pixels(im):
    x,y=im.size
    values=np.empty(x*y*4,dtype=np.float32)
    im.pixels.foreach_get(values)
    return values.reshape(y,x,4)

def save_pixels(im,color,path):
    im.pixels.foreach_set(np.clip(color,0.,1.).astype(np.float32).ravel())
    im.filepath_raw=str(path)
    im.file_format='PNG'
    if im.packed_file:
        im.unpack(method='REMOVE')
    im.save()

def positions_in_uv(mesh,slot,size,xyz):
    """Rasterize position into an atlas. Island padding is filled afterwards."""
    atlas=np.full((size,size,3),np.nan,dtype=np.float32)
    uv=np.empty(len(mesh.loops)*2,dtype=np.float32)
    mesh.uv_layers.active.data.foreach_get('uv',uv)
    uv=uv.reshape(-1,2)*size-.5
    mesh.calc_loop_triangles()
    for tri in mesh.loop_triangles:
        if tri.material_index != slot:
            continue
        uv0,uv1,uv2=uv[list(tri.loops)]
        a=uv1-uv0
        b=uv2-uv0
        det=a[0]*b[1]-a[1]*b[0]
        if abs(det)<.001:
            continue
        low=np.maximum(0,np.floor(np.min([uv0,uv1,uv2],0)).astype(int))
        high=np.minimum(size-1,np.ceil(np.max([uv0,uv1,uv2],0)).astype(int))
        xx,yy=np.meshgrid(np.arange(low[0],high[0]+1),np.arange(low[1],high[1]+1))
        dx=xx-uv0[0]
        dy=yy-uv0[1]
        s=(dx*b[1]-dy*b[0])/det
        t=(a[0]*dy-a[1]*dx)/det
        valid=(s>=-.005)&(t>=-.005)&(s+t<=1.005)
        v0,v1,v2=xyz[list(tri.vertices)]
        atlas[yy[valid],xx[valid]]=v0+s[valid,None]*(v1-v0)+t[valid,None]*(v2-v0)
    for repeat in range(7):
        for axis,step in ((0,1),(1,1),(0,-1),(1,-1)):
            miss=np.isnan(atlas[...,0])
            shifted=np.roll(atlas,step,axis)
            fill=miss & np.isfinite(shifted[...,0])
            atlas[fill]=shifted[fill]
    return np.nan_to_num(atlas)

def paint_skin(mesh,slot,xyz,name):
    mat=mesh.materials[slot]
    im=image_for(mat)
    rgba=pixels(im)
    if name=='Duarte':
        x,y,z=np.moveaxis(positions_in_uv(mesh,slot,im.size[0],xyz),-1,0)
        a=np.abs(x)
        front=1.-smooth(-.054,-.031,y)
        cheek_curve=smooth(.024,.068,a)
        beard_top=1.579+.036*cheek_curve
        beard_bottom=1.547+.028*cheek_curve
        jaw=smooth(beard_bottom-.011,beard_bottom+.007,z)
        jaw*=1.-smooth(beard_top-.006,beard_top+.007,z)
        jaw*=1.-smooth(.066,.082,a)
        moustache=.67*bell(z,1.601,.0041)*bell(a,.012,.014)
        sideburn=.30*bell(a,.068,.009)*bell(z,1.619,.020)
        lips=bell(z,1.59,.008)*bell(a,0,.024)
        beard=clamp(.65*jaw+moustache+sideburn)*(1.-.86*lips)
        rng=np.random.default_rng(550)
        grain=rng.random(x.shape)
        shade=clamp(front*beard*(.59+.24*grain+.25*(grain>.87)))
        rgb=rgba[...,:3]
        rgb[:]=rgb*(1.-shade[...,None]*.63)+shade[...,None]*np.array([.055,.046,.039])
        face=clamp(front*(bell(a,.048,.019)*bell(z,1.651,.018)+.34*bell(a,.016,.014)*bell(z,1.646,.011)))
        rgb[:]+=face[...,None]*np.array([.020,-.010,-.014])
    save_pixels(im,rgba,FBX/('T_'+mat.name+'.png'))

def paint_coat(mesh,slot,xyz,name):
    mat=mesh.materials[slot]
    im=image_for(mat)
    size=im.size[0]
    rgba=pixels(im)
    x,y,z=np.moveaxis(positions_in_uv(mesh,slot,size,xyz),-1,0)
    a=np.abs(x)
    male=name=='Duarte'
    brightness=np.sum(rgba[...,:3]*np.array([.2126,.7152,.0722]),axis=2)
    variation=clamp(.65+1.15*brightness)
    graphite=np.array([.193,.222,.236]) if male else np.array([.217,.206,.239])
    fabric=np.array([.127,.477,.548]) if male else np.array([.199,.443,.491])
    trousers=np.array([.151,.179,.20])
    # Angled color blocking across the chest and upper sleeves.
    height=z+.18*a
    band=smooth(1.198,1.204,height)*(1.-smooth(1.377,1.383,height))
    piping=bell(height,1.190,.002)*.68
    garment=graphite+(band+.65*piping)[...,None]*(fabric-graphite)
    leg=1.-smooth(.765,.79,z)
    garment=garment*(1.-leg[...,None])+trousers*leg[...,None]
    neck_line=(1.-smooth(.008,.015,a-(z-1.42)*.55))*smooth(1.405,1.435,z)
    underlayer=neck_line*(1.-smooth(-.043,-.021,y))*(1.-smooth(1.565,1.602,z))
    garment+=(np.array([.72,.73,.705])-garment)*underlayer[...,None]
    welt=bell(a,.012,.0028)*(1.-smooth(-.076,-.049,y))*smooth(1.02,1.13,z)*(1.-smooth(1.40,1.45,z))
    teeth=.54+.29*np.cos(z*math.tau/.0035)
    garment+=(np.array([.435,.452,.467])-garment)*(welt*teeth)[...,None]
    rgba[...,:3]=np.clip(garment*variation[...,None],0.,1.)
    # Reserve the first 32 pixels of height for the accessory swatches.
    old=rgba.copy()
    row=np.linspace(0,size-1,size-32).round().astype(int)
    rgba[32:]=old[row]
    swatches=((.177,.202,.216),(.283,.301,.311),(.120,.145,.164),(.69,.7,.675),(.237,.254,.268))
    for k,color in enumerate(swatches):
        start=int(k*size/len(swatches))
        end=int((k+1)*size/len(swatches))
        rgba[:32,start:end,:3]=color
        rgba[:32,start:end,3]=1
    save_pixels(im,rgba,FBX/('T_'+mat.name+'.png'))
    for polygon in mesh.polygons:
        if polygon.material_index==slot:
            for li in polygon.loop_indices:
                uv=mesh.uv_layers.active.data[li].uv
                uv.y=(32.+(size-32.)*uv.y)/size

def augment_mesh(character,name,coat_slot,skin_slot):
    from mathutils.kdtree import KDTree
    mesh=character.data
    xyz=coordinates(mesh)
    skin_polys=[list(p.vertices) for p in mesh.polygons if p.material_index==skin_slot]
    coat_polys=[list(p.vertices) for p in mesh.polygons if p.material_index==coat_slot]
    coat=BVHTree.FromPolygons(xyz.tolist(),coat_polys)
    skin=BVHTree.FromPolygons(xyz.tolist(),skin_polys)
    hair_slot=next(i for i,m in enumerate(mesh.materials) if m.name.endswith('_Hair'))
    # The cap for Duarte follows the scalp with a millimetre of relief.
    def scalp():
        center=Vector((0.,-.013,1.677))
        coords=[]
        quads=[]
        uvs=[]
        cols,rows=96,25
        for ri in range(rows):
            t=ri/(rows-1)
            for ci in range(cols):
                u=ci/cols
                angle=math.tau*u
                front=math.cos(angle)
                spread=abs(math.sin(angle))
                edge=-.36+.81*((front+1)*.5)**1.4
                edge+=.15*bell(spread,.80,.20)*max(front,0.)
                edge-=.09*bell(spread,.96,.08)*max(front,0.)
                edge+=.013*math.sin(5*angle)
                pitch=edge+(math.pi*.497-edge)*t
                direction=Vector((math.sin(angle)*math.cos(pitch),-front*math.cos(pitch),math.sin(pitch)))
                point,normal,_,_=skin.ray_cast(center,direction,.20)
                if point is None:
                    point=center+.092*direction
                    normal=direction
                height=.0007+.0016*min(1,t/.35)+.00013*math.cos(61*angle+121*t)
                coords.append(point+direction*height)
                uvs.append((u,t))
                if ri:
                    a=(ri-1)*cols+ci
                    b=(ri-1)*cols+(ci+1)%cols
                    quads.append([a,b,b+cols,a+cols])
        pole,_,_,_=skin.ray_cast(center,Vector((0,0,1)),.2)
        coords.append(pole+Vector((0,0,.00235)))
        uvs.append((.5,1.))
        for ci in range(cols):
            quads.append([(rows-1)*cols+ci,(rows-1)*cols+(ci+1)%cols,len(coords)-1])
        return coords,quads,uvs

    def add_part(label,points,faces,uvs,material,groups):
        part=bpy.data.meshes.new(label)
        part.from_pydata(points,[],faces)
        part.update()
        uv=part.uv_layers.new(name=mesh.uv_layers.active.name)
        for f in part.polygons:
            f.use_smooth=True
            for i in f.loop_indices:
                uv.data[i].uv=uvs[part.loops[i].vertex_index]
        obj=bpy.data.objects.new(label,part)
        bpy.context.scene.collection.objects.link(obj)
        part.materials.append(material)
        for group,weights in groups.items():
            vg=obj.vertex_groups.new(name=group)
            for i,w in enumerate(weights):
                if w>0.0001:
                    vg.add([i],float(w),'REPLACE')
        obj.select_set(True)
        return obj

    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=character
    character.select_set(True)
    materials=list(mesh.materials)
    if name=='Duarte':
        coords,quads,uvs=scalp()
        # Delete only the prior hair polys and their exclusive vertices.
        import bmesh
        editable=bmesh.new()
        editable.from_mesh(mesh)
        faces=[f for f in editable.faces if f.material_index==hair_slot]
        verts=list({v for f in faces for v in f.verts})
        bmesh.ops.delete(editable,geom=verts,context='VERTS')
        editable.to_mesh(mesh)
        editable.free()
        add_part(name+'Cabelo',coords,quads,uvs,materials[hair_slot],{'head':[1.]*len(coords)})
    size=image_for(materials[coat_slot]).size[0]
    swatch=lambda c:((c+.5)/5.,14./size)

    def fitted_part(label,points,faces,uvs):
        inds=one_slot_vertices(mesh,coat_slot)
        lookup=KDTree(len(inds))
        for i in inds:
            lookup.insert(mesh.vertices[i].co,i)
        lookup.balance()
        groups={}
        for j,point in enumerate(points):
            near=lookup.find_n(point,3)
            weights=np.array([1./(d+.006)**2 for _,_,d in near])
            for (_,idx,_),mix in zip(near,weights/weights.sum()):
                for grp in mesh.vertices[idx].groups:
                    bone=character.vertex_groups[grp.group].name
                    groups.setdefault(bone,np.zeros(len(points)))[j]+=mix*grp.weight
        add_part(label,points,faces,uvs,materials[coat_slot],groups)

    # Utility sling follows the existing chest drape. An asymmetric dark teal
    # edge and stitched webbing tie the strap to the Shadyport workwear.
    coords=[]
    quads=[]
    uvs=[]
    for i in range(27):
        t=i/26
        for j in range(5):
            across=(j-2)/2
            x=-.167+.317*t+.019*across
            z=(1.143 if name=='Duarte' else 1.122)+.380*t-.011*across
            ray=Vector((x,-.45,z))
            hit,_,_,_=coat.ray_cast(ray,Vector((0,1,0)),.66)
            if hit is None:
                hit,_,_,_=skin.ray_cast(ray,Vector((0,1,0)),.66)
            depth=hit.y if hit is not None else -.074
            coords.append((x,depth-.006-.002*(1.-abs(across)),z))
            uvs.append(swatch(1 if j in (0,4) else 2))
            if i and j:
                a=(i-1)*5+j-1
                quads.append([a,a+1,a+6,a+5])
    strip=np.asarray(coords).reshape(27,5,3)
    depth=strip[:,:,1].copy()
    for i in range(1,len(depth)-1):
        stripe=.25*depth[i-1]+.50*depth[i]+.25*depth[i+1]
        strip[i,:,1]=np.minimum(depth[i]+.001,stripe)-.004
    fitted_part(name+'Alça',strip.reshape(-1,3),quads,uvs)

    coords=[]
    uvs=[]
    quads=[]
    # The standing back collar ends at the sides of the chest.
    for i in range(4):
        t=i/3
        for j in range(41):
            a=math.radians(42+276*j/40)
            radius=1.-.23*t
            x=.107*math.sin(a)*radius
            y=.020-.096*math.cos(a)*radius
            top=1.574-(.060 if name=='Duarte' else .073)*max(0.,math.cos(a))**2
            z=1.468+t*(top-1.468)
            coords.append((x,y,z))
            uvs.append(swatch(0))
            if i and j:
                k=(i-1)*41+j-1
                quads.append([k,k+41,k+42,k+1])
    fitted_part(name+'Gola',coords,quads,uvs)
    bpy.context.view_layer.objects.active=character
    bpy.ops.object.join()
    character.data.update()



def document(name):
    bpy.ops.wm.open_mainfile(filepath=str(INPUT/(name+'.blend')))
    character=next(o for o in bpy.context.scene.objects if o.type=='MESH')
    return character,character.parent

def export_model(name):
    character,armature=document(name)
    mesh=character.data
    xyz=coordinates(mesh)
    slots={m.name.rsplit('_',1)[1]:i for i,m in enumerate(mesh.materials)}
    paint_coat(mesh,slots['Coat'],xyz,name)
    paint_skin(mesh,slots['Skin'],xyz,name)
    augment_mesh(character,name,slots['Coat'],slots['Skin'])

    mesh=character.data
    face=np.zeros(len(mesh.vertices),dtype=bool)
    for surface in ('Skin','Eyes','Brow','Lash','Hair'):
        index=next(i for i,m in enumerate(mesh.materials) if m.name.endswith('_'+surface))
        face[list(one_slot_vertices(mesh,index))]=True

    # All geometry sharing the scalp warp follows the presets, including the eyes.
    original=coordinates(mesh)
    baseline=original.copy()
    baseline[face]=preset(original[face],(0.,)*7,name,baseline=True)
    mesh.vertices.foreach_set('co',baseline.ravel())
    character.shape_key_add(name='Basis',from_mix=False)
    for i,params in enumerate(FACES):
        key=character.shape_key_add(name=f'Rosto{i+1:02}',from_mix=False)
        variant=baseline.copy()
        variant[face]=preset(baseline[face],params,name)
        key.data.foreach_set('co',variant.ravel())
    mesh.update()

    # Each rigged asset continues to have exactly the legacy material slots.
    assert len(armature.data.bones)==88
    assert len(mesh.materials)==8
    for m in mesh.materials:
        kind=m.name.rsplit('_',1)[1]
        if kind in {'Skin','Coat','Gloves'}:
            continue
        im=image_for(m)
        rgba=pixels(im)
        if kind=='Hair' and name=='Duarte':
            rng=np.random.default_rng(42)
            # Fine peppering gives the buzz cut a dry appearance at close range.
            gy,gx=np.mgrid[0:128,0:128]
            data=np.empty((128,128,4),dtype=np.float32)
            noise=.76+.24*rng.random((128,128))+.028*np.cos(1.31*gx+1.79*gy)
            data[...,:3]=np.array([.213,.164,.143])*noise[...,None]
            data[...,3]=1
            im.scale(128,128)
            rgba=data
        save_pixels(im,rgba,FBX/('T_'+m.name+'.png'))
    for m in mesh.materials:
        if m.name.endswith(('_Skin','_Coat','_Gloves')):
            continue
        for tex in m.node_tree.nodes:
            if tex.type=='TEX_IMAGE':
                tex.image.reload()

    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=character
    character.select_set(True)
    armature.select_set(True)
    bpy.context.view_layer.update()
    print('EXPORT_ASSET',name,len(mesh.vertices),len(armature.data.bones),
          list(mesh.shape_keys.key_blocks.keys()),flush=True)
    bpy.ops.export_scene.fbx(filepath=str(FBX/('SK_'+name+'.fbx')),
        use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,
        bake_anim=False,mesh_smooth_type='FACE',use_armature_deform_only=False,
        use_mesh_modifiers=False,axis_forward='-Z',axis_up='Y',path_mode='STRIP')
    bpy.ops.export_scene.gltf(filepath=str(OUTPUT/(name+'.glb')),export_format='GLB',
        use_selection=True,export_animations=False,export_all_influences=False,export_yup=True,
        export_morph=True,export_morph_normal=False)
    bpy.data.orphans_purge(do_recursive=True)
    bpy.ops.file.pack_all()
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(OUTPUT/(name+'.blend')),compress=True)
    print('ROSTOS_OK',name,flush=True)

def refresh_skin(name):
    character,_=document(name)
    mesh=character.data
    slot=next(i for i,m in enumerate(mesh.materials) if m.name.endswith('_Skin'))
    paint_skin(mesh,slot,coordinates(mesh),name)
    path=OUTPUT/(name+'.blend')
    bpy.ops.wm.open_mainfile(filepath=str(path))
    character=next(o for o in bpy.context.scene.objects if o.type=='MESH')
    material=next(m for m in character.data.materials if m.name.endswith('_Skin'))
    source=next(node for node in material.node_tree.nodes if node.type=='TEX_IMAGE')
    source.image=bpy.data.images.load(str(FBX/('T_'+material.name+'.png')),check_existing=False)
    bpy.ops.export_scene.gltf(filepath=str(OUTPUT/(name+'.glb')),export_format='GLB',
        use_selection=True,export_animations=False,export_all_influences=False,export_yup=True,
        export_morph=True,export_morph_normal=False)
    bpy.data.orphans_purge(do_recursive=True)
    bpy.ops.file.pack_all()
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True)
    print('SKIN_OK',name,flush=True)

def point_at(obj,target):
    obj.rotation_euler=(Vector(target)-obj.location).to_track_quat('-Z','Y').to_euler()

def render_tiles(name):
    bpy.ops.wm.open_mainfile(filepath=str(OUTPUT/(name+'.blend')))
    character=next(o for o in bpy.context.scene.objects if o.type=='MESH')
    mesh=character.data
    # Build the miniature from the head, neck and eyes, omitting scalp hair and eyelashes.
    allowed=[slot for slot,m in enumerate(mesh.materials) if m.name.endswith(('_Skin','_Eyes'))]
    polygons=[list(f.vertices) for f in mesh.polygons
              if f.material_index in allowed and min(mesh.vertices[i].co.z for i in f.vertices)>1.49]
    indices=np.unique([i for polygon in polygons for i in polygon])
    offset=dict(zip(indices,range(len(indices))))
    faces=[[offset[i] for i in polygon] for polygon in polygons]
    bits=[]
    scene=bpy.context.scene
    scene.render.engine='BLENDER_WORKBENCH'
    scene.display.shading.light='STUDIO'
    scene.display.shading.studio_light='paint.sl'
    scene.display.shading.color_type='SINGLE'
    scene.display.shading.single_color=(.54,.56,.58)
    scene.display.shading.show_cavity=True
    scene.display.shading.cavity_type='BOTH'
    scene.display.shading.cavity_ridge_factor=.82
    scene.display.shading.cavity_valley_factor=.71
    scene.display.shading.show_shadows=True
    scene.display.shading.show_specular_highlight=True
    scene.render.film_transparent=True
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGBA'
    scene.render.resolution_x=scene.render.resolution_y=256
    scene.render.resolution_percentage=100
    scene.display.render_aa='16'
    character.hide_render=True
    bpy.ops.object.camera_add(location=(.47,-1.23,1.67))
    cam=scene.camera=bpy.context.object
    cam.data.type='ORTHO'
    cam.data.ortho_scale=.291
    point_at(cam,(0.,-.016,1.644))
    mini_mesh=bpy.data.meshes.new('Rosto')
    base=coordinates(mesh)
    mini_mesh.from_pydata(base[indices].tolist(),[],faces)
    mini_mesh.update()
    mini_mesh.polygons.foreach_set('use_smooth',np.ones(len(faces),dtype=bool))
    mini=bpy.data.objects.new('Miniatura',mini_mesh)
    scene.collection.objects.link(mini)
    tile_dir=OUTPUT/'miniaturas'
    tile_dir.mkdir(exist_ok=True)
    for i in range(len(FACES)):
        key=mesh.shape_keys.key_blocks[f'Rosto{i+1:02}']
        xyz=np.empty(len(mesh.vertices)*3,dtype=np.float32)
        key.data.foreach_get('co',xyz)
        mini_mesh.vertices.foreach_set('co',xyz.reshape(-1,3)[indices].ravel())
        mini_mesh.update()
        image_path=tile_dir/(name+f'-{i+1:02}.png')
        scene.render.filepath=str(image_path)
        bpy.ops.render.render(write_still=True)
        im=bpy.data.images.load(str(image_path))
        bits.append(pixels(im))
        bpy.data.images.remove(im)
    strip=np.concatenate(bits,axis=1)
    sheet=bpy.data.images.new(name+'Rostos',2048,256,alpha=True)
    save_pixels(sheet,strip,tile_dir/(name+'.png'))

def paint_atlas():
    # Pixel data are stored bottom-to-top. Duarte is the upper row in the PNG.
    bpy.ops.wm.read_factory_settings(use_empty=True)
    pieces=[]
    for name in ('Leonor','Duarte'):
        im=bpy.data.images.load(str(OUTPUT/'miniaturas'/(name+'.png')))
        pieces.append(pixels(im))
    atlas=bpy.data.images.new('Rostos',2048,512,alpha=True)
    save_pixels(atlas,np.concatenate(pieces,axis=0),OUTPUT/'Rostos.png')
    print('ATLAS_OK',flush=True)

def render_portrait(name):
    from mathutils import Matrix
    bpy.ops.wm.open_mainfile(filepath=str(OUTPUT/(name+'.blend')))
    scene=bpy.context.scene
    arm=next(o for o in scene.objects if o.type=='ARMATURE')
    for side,sign in [('l',1),('r',-1)]:
        bone=arm.pose.bones['upperarm_'+side]
        pose=bone.matrix.copy()
        base=Matrix.Translation(pose.to_translation())
        bone.matrix=base@Matrix.Rotation(sign*math.radians(24),4,'Y')@base.inverted()@pose
    bpy.context.view_layer.update()
    scene.render.engine='CYCLES'
    scene.cycles.samples=10
    scene.cycles.max_bounces=4
    scene.cycles.use_denoising=True
    scene.render.image_settings.file_format='PNG'
    scene.world=bpy.data.worlds.new("Atmosfera")
    scene.world.color=(.064,.074,.09)
    focus=(0.,-.05,1.520)
    for pos,power,size,rgb in (
        ((-.85,-1.30,2.38),62,.80,(1,.83,.72)),
        ((1.05,-1.4,1.68),23,.9,(.68,.83,1)),
        ((.90,.57,2.38),61,.58,(.70,.86,1)),
    ):
        bpy.ops.object.light_add(type='AREA',location=pos)
        lamp=bpy.context.object
        lamp.data.energy=power
        lamp.data.color=rgb
        lamp.data.shape='DISK'
        lamp.data.size=size
        point_at(lamp,focus)
    bpy.ops.object.camera_add(location=(.295,-1.67,1.615))
    cam=scene.camera=bpy.context.object
    cam.data.lens=93
    point_at(cam,focus)
    scene.render.resolution_x=680
    scene.render.resolution_y=780
    scene.render.filepath=str(OUTPUT/(name+'-validacao.png'))
    bpy.ops.render.render(write_still=True)
    print('PORTRAIT_OK',name,flush=True)

if __name__=='__main__':
    argv=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
    names=[n for n in ('Duarte','Leonor') if not any(k in argv for k in ('Duarte','Leonor')) or n in argv]
    if '--atlas' in argv:
        for name in names:
            render_tiles(name)
        if len(names)==2:
            paint_atlas()
    elif '--skin-only' in argv:
        for name in names:
            refresh_skin(name)
    elif '--portrait' in argv:
        for name in names:
            render_portrait(name)
    else:
        for name in names:
            export_model(name)

