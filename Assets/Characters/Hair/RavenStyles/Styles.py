"""Procedural Raven styles. Run in a copy of the clean fitted scene."""
from pathlib import Path
import bpy, sys, json, hashlib, math
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

HERE = Path(__file__).resolve().parent
OUT = HERE.parents[3] / 'output/raven-hair-styles'
# Use the approved generator's curve builder, material and curtain construction.
source = (HERE.parent/'RavenV26/RavenHair.py').read_text(encoding='utf-8-sig')
exec(compile(source.split('# Edit Hair Controls')[0], 'RavenHair.py', 'exec'))
body = bpy.data.objects['Fitted body']
graph = bpy.context.evaluated_depsgraph_get()
mesh = body.evaluated_get(graph)
tree = BVHTree.FromObject(mesh, graph)
inverse = mesh.matrix_world.inverted()
origin = np.array([0., .65, 167.35])
axes = np.array([7., 9.35, 9.])

def unit(v):
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-8)

def vec(*args):
    return np.stack(np.broadcast_arrays(*args), -1)

def surface(directions):
    points = []
    for d in directions:
        ray = Vector(d).normalized()
        start = Vector(origin*.01) + ray*.17
        p = tree.ray_cast(inverse @ start, inverse.to_3x3() @ -ray, .17)[0]
        if p is None:
            raise ValueError(f'Scalp ray missed {d}')
        points.append(mesh.matrix_world @ p)
    return np.asarray(points)*100

def clearance(x):
    # Bilinear radial scalp envelope. Only the anchor belongs below the skin.
    if not hasattr(clearance, 'grid'):
        a,b = np.meshgrid(np.linspace(-np.pi,np.pi,401),np.linspace(-1.02,np.pi/2,191))
        dirs = vec(np.sin(a)*np.cos(b),-np.cos(a)*np.cos(b),np.sin(b))
        clearance.grid = np.linalg.norm(surface(dirs.reshape(-1,3))-origin,axis=1).reshape(a.shape)
    field = clearance.grid
    for start in range(0,len(x),5000):
        v=x[start:start+5000,1:]
        d=unit(v-origin)
        a,b,c=d.transpose(2,0,1)
        ix=(np.arctan2(a,-b)+np.pi)*400/(2*np.pi)
        iz=(np.arcsin(c)+1.02)*190/(np.pi/2+1.02)
        i,j=np.clip(ix.astype(int),0,399),np.clip(iz.astype(int),0,189)
        dx,dz=ix-i,np.clip(iz-j,0,1)
        skin=(field[j,i]*(1-dx)+field[j,i+1]*dx)*(1-dz)+(field[j+1,i]*(1-dx)+field[j+1,i+1]*dx)*dz
        dist=np.linalg.norm(v-origin,axis=2)
        v += d*np.maximum(0,skin+.065-dist)[:,:,None]
    return x

def cut(style, seed):
    rng = np.random.default_rng(seed)
    if style == 'Curtain':
        x, r = curtain_bob(body, seed=seed, locks=840, fibers=52, part=.16, lift=1.35)
        u = np.linspace(0,1,28)[None,:]
        px, py, pz = x.transpose(2,0,1)
        side = np.sign(px[:,-1:])
        tip = np.clip((168-pz)/11,0,1)*np.minimum(u*5,1)
        back = (py[:,-1:]>0) & (pz[:,-1:]<162)
        cheek = (py[:,-1:]<=0) & (pz[:,-1:]<162)
        wing = (pz[:,-1:]>=162)
        def group():
            return np.repeat(rng.normal(size=(840,1)),52,axis=0)
        layer = group()
        pz += tip*(back*(3.25+1.12*layer)+cheek*(1.15+.77*layer))
        px += side*(tip*(.65+.6*layer)+wing*(.62+.3*group())*u**5)
        py += tip*(.52+.5*group())+wing*(.6+.5*group())*u**4
        pz += wing*(.67*layer*u**3+1.35*u**9-1.08*u**2)
        px += side*np.sin(u*np.pi)*(.57+.23*group())
        py += back*np.sin(u*6.28)*.43
        # A diagonal second layer sweeps across the temple into the occiput.
        ix=np.flatnonzero(((abs(px[:,-1])>6.1)&(pz[:,-1]>163)&(py[:,-1]>-3.5)))
        ix=rng.choice(ix,3800)
        q=x[ix].copy()
        sign=side[ix]
        spread=rng.uniform(0,1,(len(ix),1))
        q[:,:,0]+=sign*(.39+.34*spread)*np.sin(u*np.pi)
        q[:,:,1]+=(1.4+3.3*spread)*np.sin(u*np.pi*.72)
        q[:,:,2]-=u**3*(1.9+3.5*spread)
        q[:,:,0]+=sign*.61*u**4
        x=np.concatenate([x,q])
        r=np.concatenate([r,r[ix]*.87])
        return clearance(x),r
    steps = {'Buzz':8,'Sweep':28,'Knot':40,'Crest':28}[style]
    count = {'Buzz':64000,'Sweep':43200,'Knot':40800,'Crest':56000}[style]
    t = np.linspace(0,1,steps)[None,:]
    def noise():
        return rng.normal(size=(count,1))
    def random():
        return rng.random((count,1))
    # Sample equal solid angles, then trim the hairline around each ear.
    a = rng.uniform(-np.pi,np.pi,(count*3,1))
    z = rng.uniform(-.84,1,a.shape)
    line = np.interp(abs(a),[0,.21,.51,.73,.92,1.08,1.27,1.39,1.53,1.82,1.98,2.14,2.38,2.76,3.15],
        [.49,.495,.47,.48,.39,.19,.12,-.17,.017,.024,-.12,-.49,-.69,-.74,-.70])
    keep = (z > line+rng.normal(0,.012,z.shape)).ravel()
    a,z = a[keep][:count], z[keep][:count]
    assert len(z)==count
    h = np.sqrt(1-z*z)
    root = vec(h*np.sin(a),-h*np.cos(a),z)
    skin = surface(root[:,0]*axes)
    root = unit((skin-origin)/axes)
    dx,dy,dz = root.T[:,:,None]
    n = unit(skin-origin)
    phase = random()*6.283
    radius = rng.uniform(.000034,.000054,(count,1))*(1-.94*t)**.62
    # Short fibres lean towards the occiput and down at the neckline.
    if style in ('Buzz','Crest'):
        flow = vec(-dx*.15,1.,-.16-.77*np.maximum(dy,0))[:,0]
        tangent = unit(flow-(flow*n).sum(-1,keepdims=True)*n)
        tangent = unit(tangent+rng.normal(0,.33,tangent.shape))
        length = (.62+.095*dz+.055*noise()).clip(.31,.77)
        x = skin[:,None]+(length*t)[:,:,None]*(tangent[:,None]*.95+n[:,None]*.42)
        x += n[:,None]*(.045*np.sin(np.pi*t))[:,:,None]
        radius *= 3.35
        if style=='Crest':
            top = ((dz>.37+.08*dx)&(dx>-.54)&(dx<.66)).ravel()
            u = t
            angle = np.arctan2(dy,dz)
            q = angle+(.75-.39*dy)*u+.10*u*noise()
            spread = np.sin(np.pi*u*.88)
            lateral = dx*(1-.63*u) + (.38+.055*noise())*u+.13*spread
            shape = unit(vec(lateral,np.sin(q),np.cos(q)))
            ridge = .23*np.sin(angle*22+dx*6)+.14*np.sin(dx*18)+.16*noise()
            volume = (2.56-1.27*dy+ridge+.30*np.sin(19*angle+dx*4))*spread+.5*u
            crest = origin+shape*(axes+volume[:,:,None])
            crest[:,:,0] += (.59+.23*noise())*u**3
            crest[:,:,2] -= (.79+.33*noise())*u**5
            crest += (skin-crest[:,0])[:,None]*(1-np.minimum(u*4,1))[:,:,None]**2
            x[top]=crest[top]
            radius[top]*=.27
        x[:,0]=skin-.018*n
        return clearance(x),radius
    # Long locks sweep around the cranium, keeping their own meridian.
    if style=='Sweep':
        angle = np.arctan2(dy,dz)
        angle = np.where((angle < -1.58)&(dy>0),angle+2*np.pi,angle)
        angle = np.minimum(angle,2.38)
        end = 2.37+.072*noise()-.13*abs(dx)
        rot = angle+(end-angle)*t
        lateral = dx*(1-.19*t**3)+.038*np.sin(phase+6*t)*t
        side = np.sqrt(np.maximum(.001,1-lateral**2))
        d = vec(lateral,side*np.sin(rot),side*np.cos(rot))
        height = np.sin(np.pi*t)**.68
        volume = (.72+.18*noise()+.28*np.sin(21*dx+3*angle))*height+.55*t
        x = origin+d*(axes+volume[:,:,None])
        x[:,:,2] -= (2.70+.39*noise()+.44*np.sin(27*dx))*t**5
        x[:,:,1] += (1.29+.21*noise()+.36*np.sin(22*dx))*t**5
        x[:,:,0] += dx*.72*t**3
        ear=np.exp(-((x[:,:,1]-1.9)/2.6)**2)*np.clip((abs(dx)-.64)/.24,0,1)
        x[:,:,2]+=ear*np.maximum(0,167.2-x[:,:,2])*np.minimum(1,t*9)
        x[:,:,1]-=.95*t**3
        x[:,:,2]+=.35*t**3
        # A fine S-shaped loose lock on the right of the front view.
        loose = ((dx>.34)&(dx<.46)&(dy<-.65)&(dz<.65)&(random()<.29)).ravel()
        b = noise()[loose]*.14
        controls = [skin[loose]]
        for xx,yy,zz in [(5.7,-8.5,174.8),(6.8,-7.4,170.1),(5.5,-8.4,167.2),(7.7,-5.7,164.5),(6.5,-5.3,161.4)]:
            controls.append(vec(xx+b,yy+b,zz+b*2)[:,0])
        p = np.stack(controls,1)[:,:,None]
        for _ in range(5):
            p = p[:,:-1]*(1-t[None,:,:,None])+p[:,1:]*t[None,:,:,None]
        x[loose] = p[:,0]
        radius[loose] *= .91
    else:
        # Converge on an elevated tie, then coil a tapered bundle around it.
        target = unit(np.array([0.,.84,.55]))
        u = np.minimum(t*1.85,1)
        theta = np.arccos(np.clip(root@target,-.99999,.99999))[:,None]
        d = unit(root[:,None]*np.sin(theta*(1-u))[:,:,None]+target*np.sin(theta*u)[:,:,None])
        az = np.arctan2(dx,dz*.84-dy*.55)
        rise = (.86+.12*noise()+.14*np.cos(az*26))*np.sin(np.pi*u)**.65
        x = origin+d*(axes+rise[:,:,None])
        cross = np.array([0.,-.55,.84])
        w = np.clip((t-1/1.85)/(1-1/1.85),0,1)
        turn = az+6.6*w+.24*np.sin(az*7)*w
        ring = (1.13+.16*noise())*u**5+(1.56+.31*np.sin(5*az)+.15*noise())*np.sin(np.pi*w)**.82
        ring *= 1-.97*w**6
        x += ring[:,:,None]*(vec(np.cos(turn),0.,0.)+cross*np.sin(turn)[:,:,None])
        x += target*(.4*u**4+4.4*w-.83*w**9+.18*np.sin(az*5)*w+.18*noise()*w)[:,:,None]
    x += (skin-x[:,0])[:,None]*(1-np.minimum(t*5,1))[:,:,None]**2
    x += np.sin(phase[:,:,None]+t[:,:,None]*8+np.array([0,2,4]))*(.045+.026*random())[:,:,None]*t[:,:,None]**.55
    x[:,0] = skin-.035*n
    return clearance(x),radius



def run(style, folder, final):
    seed = 217
    x,r = cut(style,seed)
    assert np.isfinite(x).all() and np.isfinite(r).all() and r.shape==x.shape[:2]
    if final:
        x2,r2 = cut(style,seed)
        assert np.array_equal(x,x2) and np.array_equal(r,r2)
        del x2,r2
    for ob in list(s.objects):
        if ob.type=='CURVES' and ob.get('raven_generator'):
            old=ob.data
            bpy.data.objects.remove(ob,do_unlink=True)
            if not old.users:
                bpy.data.hair_curves.remove(old)
    hair = strands(x,r,'Raven | '+style)
    hair['raven_generator']='raven_styles_v1'
    hair['style']=style
    if style in ('Buzz','Crest'):
        ramp=next(node for node in hair.data.materials[0].node_tree.nodes if node.type=='VALTORGB')
        for el in ramp.color_ramp.elements:
            el.color=tuple(v*(.21 if style=='Buzz' else .58) for v in el.color[:3])+(1.,)
    controller = bpy.data.objects['Raven Hair Controls']
    controller['style']=style
    controller['seed']=seed
    controller['samples']=x.shape[1]
    controller['strands']=len(x)
    data = dict(style=style, curves=len(x), points=x.shape[1], repeat=final,
        bounds=[x.min((0,1)).tolist(),x.max((0,1)).tolist()],
        sha256=hashlib.sha256(x.tobytes()+r.tobytes()).hexdigest())
    for i,name in [(0,'anchor'),(1,'first'),(-1,'tip')]:
        p=x[::13,i]
        signed=[]
        for pt in p:
            hit,normal,_,dist=tree.find_nearest(inverse@Vector(pt*.01))
            signed.append(np.sign((Vector(pt*.01)-hit).dot(normal))*dist*1000)
        data[name]=dict(mm=np.percentile(signed,[0,5,50,95,100]).tolist(),inside=int(np.sum(np.array(signed)<0)),sample=len(p))
    print(data,flush=True)
    if final:
        scene=bpy.data.scenes.new(style)
        scene.collection.objects.link(hair)
        scene.collection.objects.link(controller)
        bpy.data.libraries.write(str(HERE/(style+'.blend')),{scene},compress=True)
        bpy.data.scenes.remove(scene)
    (folder/(style+'.json')).write_text(json.dumps(data,indent=2))
    cam=s.camera
    cam.data.type='ORTHO'
    cam.data.ortho_scale=.325
    target=Vector((0,.012,1.655))
    s.render.resolution_x=s.render.resolution_y=512 if final else 360
    s.render.resolution_percentage=100
    s.cycles.samples=12 if final else 5
    s.cycles.use_denoising=not final
    s.render.use_persistent_data=True
    s.render.image_settings.file_format='PNG'
    for label,ang in [('front',0),('right',90),('back',180),('left',-90),('angle',45)]:
        if not final and label in ('angle','left'): continue
        a=math.radians(ang)
        cam.location=target+Vector((2*math.sin(a),-2*math.cos(a),0))
        cam.rotation_euler=(target-cam.location).to_track_quat('-Z','Y').to_euler()
        s.render.filepath=str(folder/(style+'-'+label+'.png'))
        bpy.ops.render.render(write_still=True)

args=sys.argv[sys.argv.index('--')+1:]
folder=OUT/args[0]
folder.mkdir(exist_ok=True,parents=True)
for style in args[1:]:
    run(style,folder,args[0]=='final')



