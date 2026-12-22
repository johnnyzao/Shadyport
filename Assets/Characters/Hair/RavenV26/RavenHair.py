import bpy,numpy as np,sys,math
from pathlib import Path
from mathutils import Vector

s=bpy.context.scene
def material():
 m=bpy.data.materials.new('Silver ash • root to tip');m.use_nodes=True;m.diffuse_color=(.42,.43,.45,1)
 nodes=m.node_tree.nodes;nodes.clear();link=m.node_tree.links.new
 hair=nodes.new('ShaderNodeHairInfo');r=nodes.new('ShaderNodeValToRGB')
 e=r.color_ramp.elements;e[0].color=(.015,.016,.02,1);e[1].color=(.62,.65,.69,1)
 e.new(.35).color=(.34,.36,.39,1)
 bs=nodes.new('ShaderNodeBsdfPrincipled')
 bs.inputs['Roughness'].default_value=.52
 link(hair.outputs['Intercept'],r.inputs[0])
 mix=nodes.new('ShaderNodeMixRGB');mix.blend_type='MULTIPLY';mix.inputs[0].default_value=.82
 link(r.outputs[0],mix.inputs[1]);link(hair.outputs['Random'],mix.inputs[2]);link(mix.outputs[0],bs.inputs['Base Color'])
 link(bs.outputs[0],nodes.new('ShaderNodeOutputMaterial').inputs[0])
 return m
def strands(pos,rad,label):
 m=bpy.data.hair_curves.new(label);m.add_curves([pos.shape[1]]*len(pos))
 m.position_data.foreach_set('vector',(pos*.01).astype('f').ravel())
 a=m.attributes.new('radius','FLOAT','POINT');a.data.foreach_set('value',np.broadcast_to(rad,pos.shape[:2]).astype('f').ravel())
 o=bpy.data.objects.new(label,m);s.collection.objects.link(o);m.materials.append(material());m.update_tag()
 return o
# Independent curtain bob in Blender. Dimensions in cm, Z up, face towards -Y.
import bpy, numpy as np
from mathutils.bvhtree import BVHTree
from mathutils import Vector
def curtain_bob(head, seed=217, locks=880, fibers=54, steps=28, part=.49, lift=1., length=1.):
    rng=np.random.default_rng(seed)
    obj=head.evaluated_get(bpy.context.evaluated_depsgraph_get())
    bvh=BVHTree.FromObject(obj,bpy.context.evaluated_depsgraph_get())
    # Angles are measured from the front. Build a parting line over the crown.
    N=locks*fibers
    def rand(sd):return np.repeat(rng.normal(0,sd,locks),fibers)
    def jitter(sd):return rng.normal(0,sd,N)
    side=np.repeat(np.where(np.arange(locks)%2==0,-1.,1.),fibers)
    a=np.repeat(np.linspace(.06,3.13,locks),fibers)+rand(.018)+jitter(.022)
    a=np.clip(a,.025,3.14)
    def profile(vals):return np.interp(a,[0,.36,.78,1.08,1.38,1.68,2.1,2.6,3.14],vals)
    sy=profile([-5.85,-5.45,-5.1,-4.8,-3.3,-1.7,.3,2.1,4.4])+rand(.15)+jitter(.18)
    sx=part+.12*np.sin(sy*.74)+side*rng.uniform(-.26,.14,N)
    sz=167.5+9.2*np.sqrt(np.maximum(.1,1-((sy-.25)/9.45)**2))
    def pt(x,y,z):return np.stack(np.broadcast_arrays(x,y,z),axis=-1)
    ends=profile([166.45,165.96,165.5,165.3,164.4,156.1,155.2,155.1,154.9])
    ends=np.where((a>1.36)&(a<1.78),np.where(np.repeat(rng.random(locks),fibers)<(a-1.36)/.42,156.3,165.35),ends)
    ends+=np.where(a>1.92,.22,0)
    ends=166+(ends-166)*length+rand(.4)+jitter(.27)
    outer=np.repeat(rng.random(locks),fibers)
    offset=np.clip(outer**2*.72+jitter(.018),0,.74)
    offset*=.35+.65*np.clip((a-.24)/.76,0,1)
    long=ends<161
    bridge=(a>1.31)&(a<2.1)&(np.repeat(rng.random(locks),fibers)<.49)
    temple=long & (a<1.89)
    ends+=np.where(temple,2.47,0)
    a=np.where(long,np.maximum(a-.32+.53*np.clip((a-1.6)/1.54,0,1),.98),a)
    a=np.where(temple,1.17+.27*(a-1.6)+rand(.04),np.where(long,np.maximum(a,1.71),a))
    a=np.where(bridge,1.34+1.15*(a-1.31),a)
    radius=np.where(long,8.56,10.59)+rand(.32)+jitter(.15)-offset*.72
    tx=side*radius*np.sin(.69+.78*a)
    ty=.35-(radius+.9)*np.cos(.69+.78*a)
    tx=np.where(long,side*radius*np.sin(a),tx);ty=np.where(long,.45-(radius+.6)*np.cos(a),ty)
    ty=np.where(long,ty,np.minimum(ty,-2.2))
    ty=np.where(long,ty-1.45*np.exp(-((a-1.19)/.28)**2),ty)
    tx-=side*np.where(~long,1.1*np.maximum(0,.58-a),0)
    tx+=side*np.where(long,np.where(temple,-1.62,-1.31)*np.sin(a),.06)
    tx=np.where(bridge,side*(8.18+rand(.31)+jitter(.17)),tx)
    ty=np.where(bridge,(a-1.5)*11+rand(.42)+jitter(.21),ty)
    ends=np.where(bridge,165.18+(a-1.4)*2.02+rand(.42)+jitter(.21),ends)
    long=long & ~bridge
    end=pt(tx,ty,ends)
    vol=lift*(1.-offset)+rand(.14)+jitter(.1)
    ax=side*profile([1.15,3.4,5.65,6,6.7,7.1,6.2,4.1,-.95])
    ay=profile([-9.2,-8.7,-7.8,-5.7,-4,-1.6,3.7,8.3,9.86])
    az=profile([173.20,173.45,173.85,173.5,173.4,173.3,173.3,172,171.1])
    crown=pt(ax*.39+sx*.67,sy*.64+ay*.36,sz+.66*vol-.14)
    upper=pt(ax*(1+.07*vol),ay*(1+.075*vol),az+vol)
    mid=pt(tx*.47+ax*.54,ty*.48+ay*.55,np.where(long,167.1,169.2)+vol*.45)
    mid[bridge,0]=side[bridge]*7.81
    mid[bridge,1]=(a[bridge]-1.49)*9.25
    mid[:,0]-=side*np.maximum(0,.70-a)*1.12
    mid[:,0]+=side*np.where(long,1.25,.21)*np.sin(a)
    mid[:,1]-=np.where(long,1.6,1.1)*np.cos(a)
    lower=pt(tx*.73+mid[:,0]*.28,ty*.92+mid[:,1]*.1,np.where(long,160.8,167.42))
    lower[bridge,0]=side[bridge]*8.13
    lower[:,0]-=side*np.where(temple,-.26,np.where(long,-.15,.13))
    lower[:,0]+=side*np.where(long,.71,-.41)*np.sin(a)
    lower[:,1]-=np.where(long,.8,1.05)*np.cos(a)
    start=pt(sx,sy,sz)
    p=np.stack([start,crown,upper,mid,lower,end],axis=1)
    # Interpolate distinct layers along the sweep and plant each root on the actual scalp.
    def sample(t):
        k=np.minimum(t.astype(int),4);u=(t-k)[...,None];i=np.arange(N)[:,None]
        b=p[i,k];c=p[i,k+1];v=(c-p[i,np.maximum(k-1,0)])*.5;w=(p[i,np.minimum(k+2,5)]-b)*.5
        return b+u*(v+u*(3*(c-b)-2*v-w+u*(2*(b-c)+v+w)))
    u=np.linspace(0,1,steps)[None,:,None]
    x=sample(offset[:,None]*3.65+(5-offset[:,None]*3.65)*u[:,:,0])
    center=Vector((0,.003,1.672));inv=obj.matrix_world.inverted()
    roots=[]
    for r in x[:,0]:
        ray=(Vector(r*.01)-center).normalized()
        hit=bvh.ray_cast(inv@(center+ray*.17),inv.to_3x3()@(-ray),.17)[0]
        if hit is None:raise ValueError('Scalp ray missed')
        roots.append((obj.matrix_world@hit-ray*.00065)*100)
    x+=(np.asarray(roots)-x[:,0])[:,None,:]*(1-np.clip(u/.36,0,1))**2
    for _ in range(5):
        x[:,1:-1]=.25*x[:,:-2]+.5*x[:,1:-1]+.25*x[:,2:]
    x[:,:,0]+=side[:,None]*np.where(temple & ~bridge,.38,0)[:,None]*np.sin(u[:,:,0]*np.pi)
    # A few short wisps frame the brow without filling the part.
    wisp=(a<.87)&(rng.random(N)<.19)
    x[wisp,:,0]-=side[wisp,None]*(u[:,:,0]**2)*rng.uniform(.28,2.4,(wisp.sum(),1))
    x[wisp,:,1]-=.18*np.sin(np.pi*u[:,:,0])
    x[wisp,:,2]-=.78*(u[:,:,0]**2)
    x[:,:,0]+=side[:,None]*np.where(long,.65,.08)[:,None]*np.sin(u[:,:,0]*np.pi)
    x[:,:,2]+=np.where(long,.30,.25)[:,None]*rand(1)[:,None]*u[:,:,0]**3
    # Finish the nape in groups and break up the reflection on the part.
    back=long & ~temple
    kick=rand(.4)+.52
    x[:,:,1]+=back[:,None]*(kick[:,None]*u[:,:,0]**8-.34*np.sin(u[:,:,0]*7.5))
    x[:,:,0]+=back[:,None]*(rand(.25)[:,None]*np.sin(u[:,:,0]*8)+side[:,None]*kick[:,None]*u[:,:,0]**7)
    x[:,:,2]+=back[:,None]*rand(.29)[:,None]*u[:,:,0]**6
    # Short temple cover follows the skull just above the ears.
    tuck=bridge & (rng.random(N)<.42)
    x[tuck,:,0]+=side[tuck,None]*.21*np.sin(np.pi*u[:,:,0])
    x[tuck,:,1]+=1.45*np.sin(np.pi*u[:,:,0])
    x[tuck,:,2]+=.35*u[:,:,0]
    # Feather the fringe in grouped arcs and fan out the shortest locks.
    fringe=~(long|bridge)
    edge=u[:,:,0]
    x[:,:,0]+=fringe[:,None]*side[:,None]*(rand(.26)[:,None]*edge**2+.34*edge**8)
    x[:,:,2]+=fringe[:,None]*(.23*np.sin(edge*np.pi)-.4*edge**4+.31*edge**9)
    x[:,:,0]+=np.exp(-a[:,None]**2/.54)*edge*(1-edge)*1.12
    x[:,:,0]+=side[:,None]*temple[:,None]*.34*edge**3
    x[:,:,1]+=temple[:,None]*.34*edge**2
    # Inward curve followed by an uneven, outward flick at the nape.
    group=rand(.49)+.55
    x[:,:,0]+=back[:,None]*side[:,None]*(-.66*edge**3+group[:,None]*edge**10)
    x[:,:,1]+=back[:,None]*(-.68*edge**3+group[:,None]*edge**10)
    x[:,:,2]+=back[:,None]*(rand(.39)[:,None]+.41+.17*np.sin(12*a[:,None]))*edge**5
    # Ease the locks at the ear and sweep individual short ends behind it.
    behind=bridge & (rng.random(N)<.15)
    x[behind,:,1]+=3.1*edge**4
    x[behind,:,2]+=.67*edge**3
    x[:,:,0]+=side[:,None]*temple[:,None]*rand(.29)[:,None]*edge**3
    x[:,:,2]+=temple[:,None]*rand(.38)[:,None]*edge**4
    # A separate fan of baby hairs follows the hairline and bridges the centre.
    fan=a<.29
    fan_count=int(fan.sum())
    z0=x[fan,0]
    sign=side[fan]
    k=rng.uniform(0,1,fan_count)**.60
    spread=rand(.16)[fan]+jitter(.065)[fan]
    def fp(dx,y,z):
        return np.stack([part+sign*dx+spread,np.broadcast_to(y,(fan_count,)),np.broadcast_to(z,(fan_count,))],1)
    ctrl=np.stack([z0,fp(.07+k*1.72,-7.95-k*.47,175.18+k*1.76),
        fp(.18+3.46*k,-9.24-.14*k,173.38+2.01*k),
        fp(1.38+3.86*k,-9.28+.43*k,170.23+1.55*k),
        fp(3.39+5.33*k,-8.72+2.25*k,168.18-2.88*k+rand(.45)[fan])],axis=1)
    t=u
    ctrl=ctrl[:,:,None,:]
    for _ in range(4):
        ctrl=ctrl[:,:-1]*(1-t[:,None,:,:])+ctrl[:,1:]*t[:,None,:,:]
    x[fan]=ctrl[:,0]
    x[fan,:,1]+=rand(.21)[fan,None]*np.sin(np.pi*t[:,:,0])
    x[fan,:,0]+=rand(.2)[fan,None]*np.sin(np.pi*t[:,:,0])
    phase=rng.random((N,1,3))*6.283
    x+=np.sin(phase+u*8)*u**.55*rng.uniform(.05,.19,(N,1,1))
    r=rng.uniform(.000032,.000053,(N,1))*(1-u[:,:,0]*.94)**.62
    r*=1-.54*np.exp(-(a[:,None]/.50)**2)*(1-edge)**2
    r*=1-.36*fringe[:,None]*edge**3
    r[fan]*=(.18+.81*k[:,None])
    # Follow the rounded forehead instead of a square bend above each temple.
    px,py,pz=x.transpose(2,0,1)
    front=np.clip((-py-2.7)/3.9,0,1)*np.clip((pz-163)/4,0,1)
    front*=np.clip(edge*6,0,1)
    bend=front*np.exp(-((pz-174.4)/2.9)**2)
    x[:,:,1]+=1.47*bend+.36*front*np.exp(-((pz-168.3)/3.2)**2)
    x[:,:,0]-=np.tanh(px/2.7)*(.54*bend+.14*front)
    x[:,:,2]-=.25*bend
    # Keep a continuous fine cover across the part, with roots fixed.
    cap=np.exp(-((pz-176.1)/1.4)**2)*np.exp(-((px-part)/1.7)**2)*np.clip(edge*12,0,1)
    x[:,:,2]+=.36*cap
    x[:,:,0]-=side[:,None]*.16*cap
    x[:,:,1]+=np.where(temple & ~bridge,.85,0)[:,None]*edge**2
    x[:,:,0]+=np.where(temple & ~bridge,.28,0)[:,None]*side[:,None]*edge**2
    # Blend the contour into the crown, preserving both endpoints.
    weight=np.clip((-py-1.6)/4,0,1)*np.clip((pz-167)/5,0,1)
    for _ in range(6):
        x[:,1:-1]+=.22*weight[:,1:-1,None]*(x[:,:-2]-2*x[:,1:-1]+x[:,2:])
    # Keep strands clear of the forehead with a measured scalp surface.
    cx=np.linspace(-8.6,8.6,87);cz=np.linspace(164,177,66)
    field=np.full((66,87),-20.)
    for iz,hz in enumerate(cz):
        for ix,hx in enumerate(cx):
            start=Vector((hx*.01,-.16,hz*.01))
            hit=bvh.ray_cast(inv@start,inv.to_3x3()@Vector((0,1,0)),.16)[0]
            if hit is not None:field[iz,ix]=-(obj.matrix_world@hit).y*100
    ix=np.clip((px+8.6)*5,0,85.999)
    iz=np.clip((pz-164)*5,0,64.999)
    i=ix.astype(int);j=iz.astype(int);dx=ix-i;dz=iz-j
    skin=(field[j,i]*(1-dx)+field[j,i+1]*dx)*(1-dz)+(field[j+1,i]*(1-dx)+field[j+1,i+1]*dx)*dz
    clear=np.clip((skin+py+.12),0,.72)*np.clip((edge-.04)*9,0,1)*np.clip((-py-3)/2,0,1)*np.clip((pz-165)/3,0,1)
    x[:,:,1]-=clear
    # Turn the temple tips towards the cheek and separate the outermost flyaways.
    cheek=(temple & ~bridge)[:,None]
    x[:,:,0]-=cheek*.48*edge**6*side[:,None]
    x[:,:,1]-=cheek*.76*edge**6
    tips=(fringe & (a>.74))[:,None]
    x[:,:,0]-=side[:,None]*tips*.36*edge**2
    x[:,:,2]+=tips*.23*edge**4
    x[:,:,2]+=back[:,None]*(rand(.19)[:,None]-.13)*edge**7
    # Sculpt overlapping waves and recessed channels across the occiput.
    h=np.clip((175-x[:,:,2])/20,0,1)
    w=back[:,None]*np.minimum(edge*6,1)
    phi=a[:,None]*25+side[:,None]*1.3+1.6*h
    ridge=.235*np.sin(phi)+.15*np.sin(phi*1.72)+.11*rand(1)[:,None]
    sweep=np.sin(np.pi*h)**1.4
    radial=w*(ridge*(.2+.8*sweep)+.18*sweep-.37*np.exp(-((h-.89)/.11)**2))
    x[:,:,0]+=side[:,None]*(radial*np.sin(a[:,None]) + w*(.29*np.sin(6*h-1)*sweep+.55*edge**10))
    x[:,:,1]-=radial*np.cos(a[:,None])
    x[:,:,2]+=w*(.27*np.sin(phi)+.19*rand(1)[:,None]+.36*np.sin(a[:,None])-.08)*edge**6
    # Taper the outline near the ears and fan a few locks towards the back.
    x[:,:,0]+=side[:,None]*cheek*(.32*edge**3-.12*edge**7+rand(.22)[:,None]*edge**4)
    x[:,:,1]+=cheek*(.51+rand(.33)[:,None])*edge**4
    x[:,:,2]+=cheek*(rand(.39)[:,None]-.09)*edge**5
    flick=(fringe & (a>.93))[:,None]
    x[:,:,0]-=side[:,None]*flick*.22*edge**3
    x[:,:,1]+=flick*(.77+rand(.56)[:,None])*edge**4
    x[:,:,2]+=flick*rand(.32)[:,None]*edge**5
    loose=(flick & (rng.random((N,1))<.055))
    x[:,:,1]+=loose*3.15*edge**5
    x[:,:,2]+=loose*(.8+rand(.4)[:,None])*edge**4
    x[:,:,0]+=loose*side[:,None]*.32*edge**3
    # Stagger the last few centimetres into tapered, independently curling groups.
    tail=back[:,None]*np.clip((161.8-x[:,:,2])/6.6,0,1)
    fanout=np.repeat(rng.random(locks),fibers)[:,None]**4
    curl=fanout*1.52+rand(.30)[:,None]+jitter(.09)[:,None]
    x[:,:,1]+=tail**2*(curl-.42)+tail**4*.27
    x[:,:,0]+=side[:,None]*tail**2*(.64*curl-.43+rand(.22)[:,None])
    x[:,:,2]+=tail**2*(.36+rand(.32)[:,None]+.41*fanout+jitter(.08)[:,None])
    x[:,:,0]+=tail*np.sin(6*tail+rand(3)[:,None])*.13
    # Sweep the outer layer over the ear, keeping the roots in place.
    ear=back[:,None]*np.exp(-((a[:,None]-1.71)/.40)**2)
    height=x[:,:,2]
    x[:,:,1]+=ear*(2.25*np.exp(-((height-164)/4.3)**2)+1.32*tail)
    x[:,:,1]+=cheek*1.35*np.sin(edge*np.pi)**2*edge
    x[:,:,1]+=bridge[:,None]*edge**3*1.49
    x[:,:,2]+=bridge[:,None]*edge**3*.62
    x[:,:,1]+=loose*2.35*edge**4
    x[:,:,2]-=loose*2.1*edge**5
    x[:,:,1]+=back[:,None]*.63*np.exp(-((height-170)/3.3)**2)*edge
    x[:,:,2]+=tail**3*(.52-.58*np.sin(a[:,None]))
    # Spread the temple cover across the gap above the helix.
    cover=bridge[:,None]*np.exp(-((height-168.6)/2.75)**2)*np.minimum(edge*4,1)
    x[:,:,0]+=side[:,None]*cover*1.04
    x[:,:,1]-=cover*(1.46+rand(.46)[:,None])
    x[:,:,1]+=cheek*1.13*edge**2
    x[:,:,1]+=cheek*.57*np.sin(np.pi*edge)
    x[:,:,2]-=back[:,None]*tail**2*.23
    # Recomb the bridge as a continuous diagonal veil with two fine ear wisps.
    ids=np.flatnonzero(bridge)
    b=side[ids]
    k=rng.uniform(0,1,len(ids))
    fine=k<.065
    low=k<.032
    d=rand(.14)[ids]+jitter(.07)[ids]
    d[fine]*=.42
    def guide(xx,yy,zz):
        return np.stack(np.broadcast_arrays(b*(xx+d),yy+d,zz+d),axis=1)
    end=guide(8.7-.85*k,1.8+6*k,166.4-2.0*k+rand(.35)[ids])
    end[fine]=guide(9.1,3.8+.6*low,164.6-2.15*low)[fine]
    p=np.stack([x[ids,0],guide(3.55,-6+4*k,179.6),guide(8.9,-6.1+3.9*k,176.8),
        guide(9.25,-4.8+4*k,169.6-3*fine),guide(9.35,-1+5*k,167.9-3*fine-1.6*low),end],axis=1)[:,:,None,:]
    for _ in range(5):p=p[:,:-1]*(1-u[:,None])+p[:,1:]*u[:,None]

    r[ids[fine]]*=.62
    x[ids]=p[:,0]+.07*np.sin(phase[ids]+8*u)*u
    x[:,:,1]+=cheek*(1.01*np.exp(-((height-162.8)/2.9)**2)-.48*edge**6)
    x[:,:,1]+=fringe[:,None]*.63*edge**2
    x[:,:,2]+=fringe[:,None]*.37*edge**3
    x[:,:,1]+=tail**3*(.36+rand(.39)[:,None])
    x[:,:,2]+=tail**3*rand(.28)[:,None]
    # Relax sharp bends while keeping all strand anchors.
    for _ in range(3):
        x[:,1:-1]+=.21*(x[:,:-2]-2*x[:,1:-1]+x[:,2:])
    assert np.isfinite(x).all()
    return x,r

# Edit Hair Controls custom properties in Blender and run this text again.
controller=bpy.data.objects.get("Raven Hair Controls")
if controller is None:
    controller=bpy.data.objects.new("Raven Hair Controls",None)
    s.collection.objects.link(controller)
    controller.empty_display_size=.01
    for name,value,lo,hi in [('seed',217,1,100000),('locks',880,100,1200),('fibers',54,5,70),('part',.49,-1.2,1.2),('lift',1.,.6,1.6),('length',1.,.75,1.25)]:
        controller[name]=value
        controller.id_properties_ui(name).update(min=lo,max=hi)
settings={k:controller[k] for k in ('seed','locks','fibers','part','lift','length')}
x,r=curtain_bob(bpy.data.objects['Fitted body'],**settings)
old=next((ob for ob in s.objects if ob.get('raven_generator')=='bob_v1'),None)
created=strands(x,r,'Raven | Procedural silver bob')
created['raven_generator']='bob_v1'
if old:
    data=old.data
    mat=data.materials[0]
    bpy.data.objects.remove(old,do_unlink=True)
    if not data.users:bpy.data.hair_curves.remove(data)
    if not mat.users:bpy.data.materials.remove(mat)
created.name='Raven | Procedural silver bob'
bpy.ops.object.select_all(action='DESELECT')
controller.select_set(True)
bpy.context.view_layer.objects.active=controller
print('Generated',len(created.data.curves),'curves')

