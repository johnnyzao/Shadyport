"""Adapted from LamboCabin. Local seat, door and instrument stations are fitted in the final transforms."""
import numpy as np
from collections import defaultdict

BLACK='onyx'
GRAPHITE='Bay252D38'
SUEDE='Bay414D59'
METAL='Bay9EAAB6'
RED='BayB7252C'
ICE='Bay95E6F5'


def cabin(body,bay,lod):
    from FleetPanels import box
    from AurochConfig import STEERING
    batches=defaultdict(list)
    def face(key,vertices,inside,part=0):
        p=np.asarray(vertices,float)
        for i in range(1,len(p)-1):
            t=p[[0,i,i+1]]
            n=np.cross(t[1]-t[0],t[2]-t[0])
            length=np.linalg.norm(n)
            if length<1.e-6:continue
            n/=length
            # FVC uses clockwise fronts with outward shading normals.
            if n@(t.mean(0)-inside)>0:t=t[::-1]
            else:n=-n
            batches[family,part,key].append(np.column_stack((t,np.tile(n,(3,1)),np.full((3,2),-1.))))
    def loft(key,rings,part=0,loop=False):
        rings=np.asarray(rings,float)
        centres=rings.mean(1)
        if not loop:
            face(key,rings[0],centres[1],part)
            face(key,rings[-1],centres[-2],part)
        for k in range(0 if loop else 1,len(rings)):
            a,b=rings[k-1:k+1] if k else (rings[-1],rings[0])
            for j in range(len(a)):
                face(key,[a[j-1],a[j],b[j],b[j-1]],(centres[k-1]+centres[k])/2,part)
    def pad(key,c,size,part=0,tilt=0):
        x,y,z=c
        dx,dy,dz=np.array(size)*.5
        loft(key,[[(x+u+tilt*h,y+v,z+h) for u,v in
                   [(-dx,-dy),(dx,-dy),(dx,dy),(-dx,dy)]] for h in [-dz,dz]],part)
    def back(key,y,stations):
        # x, z, half width, depth. Follow the measured rake of each bucket.
        loft(key,[[(x-d,y-w,z),(x,y-w,z),(x+.9,y-w*.78,z),
                   (x+.9,y+w*.78,z),(x,y+w,z),(x-d,y+w,z)] for x,z,w,d in stations])
    family="seat"
    for side in (-1,1):
        cy=35*side
        back(SUEDE,cy,[(-9,33,12,6),(-14,50,12,5),(-22,68,11,5),(-28,80,10,5)])
        back(GRAPHITE,cy,[(-31,83,10,6),(-32,96,11,8),(-34,103,8,7)])
        pad(RED,(-31.25,cy,95),(1,9,1.3),tilt=-.12)
        for hand in (-1,1):
            back(GRAPHITE,cy+hand*15,[(-6,32,4,10),(-9,48,5,11),(-18,68,5,10),
                                      (-24,79,5,9),(-30,87,3,7)])
            back(RED,cy+hand*12,[(-5,34,.55,2),(-8,48,.65,2),(-17,68,.65,2),(-23,79,.5,2)])
            pad(BLACK,(-27,cy+hand*6,81),(2,8,3),tilt=-.42)
            # Buckle at the inside of the cushion.
        pad(BLACK,(-5,side*16,36),(5,4,11),tilt=.2)
        pad(RED,(-4,side*16,42),(4,3,1.5))
        loft(SUEDE,[[(x,cy-w,h-5),(x,cy-w,h),(x,cy+w,h),(x,cy+w,h-5)]
                    for x,w,h in [(-11,13,35),(1,14,28),(14,14,30),(29,12,35)]])
        for hand in (-1,1):
            y=cy+hand*16
            loft(GRAPHITE,[[(x,y-w,z-8),(x,y-w,z-2),(x,y,z),(x,y+w,z-2),(x,y+w,z-8)]
                           for x,w,z in [(-13,4,41),(3,4,36),(20,4,39),(31,3,37)]])
        for h,x in [(43,-10),(52,-14),(61,-18),(70,-22)]:
            pad(GRAPHITE,(x,cy,h),(2,21,.58),tilt=-.45)
        # Trapezoidal door insert, release, side bolster and armrest. All
        # coordinates are pre-hinge, each insert is batched on its own door.
        family="door"
        door=6 if side<0 else 7
        def door_pad(key,outline,depth,thickness):
            loft(key,[[(x,side*y,z) for x,z in outline] for y in [depth,depth+thickness]],door)
        door_pad(GRAPHITE,[(-28,37),(51,37),(64,56),(41,69),(-34,74)],55.9,3.3)
        door_pad(SUEDE,[(-26,55),(2,56),(22,64),(-32,69)],55,1.3)
        door_pad(RED,[(-33,70),(21,65),(32,65),(21,66),(-33,71)],54.65,1.3)
        door_pad(BLACK,[(-17,47),(21,48),(34,57),(11,53),(-20,53)],51.5,5)
        door_pad(METAL,[(15,59),(26,60),(34,64),(17,62)],53.3,3)
        pad(BLACK,(43,side*54.8,46),(13,2.4,8),door)
        for h in [44,46,48]:pad(SUEDE,(43,side*53.5,h),(10,.6,.55),door)
        # Recessed floor mats with a narrow raised edge.
        family="seat"
        pad(BLACK,(45,cy,23),(42,39,2))
        for y in [cy-17,cy+17]:pad(GRAPHITE,(45,y,24.3),(38,1,1))
    family="dash"
    # Passenger fascia and instrument cowl follow the original dashboard.
    loft(GRAPHITE,[[(x,y,z-15),(x-3,y,z-6),(x,y,z),(x+18,y,z+1),(x+18,y,z-16)]
                   for y,x,z in [(-57,48,78),(-30,45,80),(-10,43,78),(12,42,78),(45,45,79),(57,48,78)]])
    pad(BLACK,(44,32,70),(5,42,10))
    pad(METAL,(41.3,32,73.5),(.7,41,.8))
    pad(RED,(41.2,32,66.1),(.6,41,.7))
    for y in [-51,-8,8,49]:
        pad(BLACK,(39,y,77),(7,10,6))
        for z in [75.6,77.2,78.8]:pad(SUEDE,(35.2,y,z),(.9,9,.5))
    # Driver display. A tachometer arc, telltales and a redline segment.
    pad(GRAPHITE,(48,-35,83),(8,31,17),tilt=.25)
    pad(BLACK,(43,-35,83),(2,28,14),tilt=.25)
    for i,a in enumerate(np.linspace(-2.05,2.05,15)):
        h=83+5*np.cos(a)
        pad(ICE if i<12 else RED,(41.6+.25*(h-83),-35+10*np.sin(a),h),(.7,.95,1.1),tilt=.25)
    for y in [-39,-35,-31]:pad(ICE,(41,y,81.5),(1,2.5,.75),tilt=.25)
    # Flat-bottom wheel, three spokes, hub, thumb controls and twelve-o'clock band.
    family="wheel"
    rings=[]
    for a in np.arange(28)*np.pi/14:
        sn,cs=np.sin(a),np.cos(a)
        rings.append([(26+.21*max(-14,16*cs)+2*np.cos(b),-35+(16+2*np.sin(b))*sn,
                       71+max(-14,16*cs)+2*np.sin(b)*cs) for b in np.arange(6)*np.pi/3])
    loft(BLACK,rings,loop=True)
    pad(RED,(29.3,-35,87),(4.25,2.3,3.8))
    pad(BLACK,(27,-35,71),(12,13,11),tilt=.21)
    pad(METAL,(20.7,-35,71),(1,4,4),tilt=.21)
    for side in (-1,1):
        pad(GRAPHITE,(25.8,-35+side*10,71),(4,11,4.7),tilt=.21)
        pad(METAL,(23.6,-35+side*10,69.5),(.6,9,.65),tilt=.21)
        pad(ICE,(23.5,-35+side*9,71.5),(.5,1.2,.7))
    pad(GRAPHITE,(24.2,-35,62),(3,4,10),tilt=.21)
    family="console"
    # Faceted transmission tunnel, switch bank and sloping central display.
    loft(GRAPHITE,[[(x,-10,h-10),(x,-10,h-2),(x,-8,h),(x,8,h),(x,10,h-2),(x,10,h-10)]
                   for x,h in [(-27,56),(4,53),(18,58),(32,62),(45,76)]])
    pad(BLACK,(-12,0,55),(25,16,5))
    pad(BLACK,(32,0,68),(4,19,15),tilt=.72)
    pad(SUEDE,(29.8,0,68),(.6,16,12),tilt=.72)
    for h,w in [(72,12),(69,9),(66,11)]:
        pad(ICE,(29.35+.72*(h-68),0,h),(.55,w,.6),tilt=.72)
    pad(BLACK,(15,0,56),(26,16.5,8))
    for y in [-8,8]:
        pad(METAL,(16,y,59),(24,.7,1.5))
    for y in [-6,-3,0,3,6]:pad(BLACK,(22,y,61),(3,1.9,2.1))
    pad(RED,(13,0,61),(7,6,3))
    pad(GRAPHITE,(6,0,61),(5,6,3))
    def put(slots,key,t):
        slots[key]=np.vstack([slots[key],t]) if key in slots else t
    def transform(t,scale,shift):
        a=t.copy()
        a[:,:,:3]=t[:,:,:3]*scale+shift
        a[:,:,3:6]/=scale
        return a
    for (family,part,key),batch in batches.items():
        t=np.asarray(batch)
        if family=='seat':
            for dx,dy,dz in [(1,2,17.4),(-88,4,18.4)]:
                a=transform(t,[1,1,1.22],[dx,0,dz-6.16])
                a[:,:,1]+=np.sign(a[:,:,1])*dy
                put(body[0][2],key,a)
        elif family=='door':
            side=-1 if part==6 else 1
            for index,scale,x in [(part,.98,17),(part+2,.68,-70)]:
                put(body[index][2],key,transform(t,[scale,1,1],[x,side*27,28]))
        elif family=='wheel':
            a=t.copy()
            v=a[:,:,:3]-[26,-35,71]
            v[:,:,0]-=.21*v[:,:,2]
            v[:,:,1:]*=1.01875
            angle=np.deg2rad(22)
            c,s=np.cos(angle),np.sin(angle)
            rotation=np.array([[c,0,s],[0,1,0],[-s,0,c]])
            a[:,:,:3]=v@rotation.T+STEERING
            a[:,:,3:6]=a[:,:,3:6]@rotation.T
            put(body[0][2],'Bay272A30',a)
        elif family=='dash':
            put(body[0][2],key,transform(t,[1.1,1.24,1],[9,0,29]))
        else:
            put(body[0][2],key,transform(t,[1.2,1.15,1.35],[1,0,5]))
    fixed=body[0][2]
    for b in [(-4,0,32,204,163,6),(-1,0,47,87,23,26),(12,0,65,57,22,18),(-68,0,40,70,21,14),(-134,0,44,86,118,3),(80,0,68,31,136,68),
              (-8,0,38,53,117,9),(-97,0,38,56,120,10),(47,-37,101,28,8,8)]:
        put(fixed,'Bay242932',box(*b))
    for side in (-1,1):
        put(fixed,'Bay414D59',box(-3,side*82,38.5,189,8,1.4))
        put(fixed,'Bay242932',box(-99,side*69,49,17,28,30))
        put(fixed,'Bay242932',box(80,side*72,62,20,18,55))
        put(fixed,'Bay252D38',box(-28,side*74,118,7,6,19))
        for x in (-27,):
            put(fixed,'Bay242932',box(x,side*78,73,6,8,79))
        put(fixed,'Bay242932',box(-3,side*83,33,197,17,10))
    for b in [(159,0,59,103,103,4),(-186,0,48,90,110,5),(159,0,68,65,68,14)]:
        put(bay[0][2],'rubber',box(*b))
    for y in [-42,-30,-15,0,15,30,42]:
        put(bay[0][2],'aluminium',box(163,y,75.2,42,1.2,1.1))
        put(bay[0][2],'rubber',box(-183,y,51,75,1,1))
    for label,(x,y,z),slots in bay[1:]:
        if label.startswith('base'):
            slots['Bay414D59']=box(x,y,z+16.5,2.25,2.25,33)
            slots['aluminium']=box(x,y,z+32.5,2.6,2.6,1.5)
            put(bay[0][2],'Bay414D59',box(x,y,77,5,5,5))
        else:
            slots['aluminium']=box(x,y,z-15.5,1.25,1.25,33)
            put(body[5][2],'Bay242932',box(x,y,z+.25,5,5,2.4))
    # Engine bay. Raised central cover, intake rails and two accessory boxes.
    engine=bay[0][2]
    for b in [(163,0,81,69,44,12),(160,-35,77,69,18,16),(160,35,77,69,18,16),
              (200,0,72,16,85,15),(117,0,78,11,91,25)]:
        put(engine,'Bay252D38',box(*b))
    for side in (-1,1):
        for x in range(139,192,7):
            put(engine,'Bay414D59',box(x,side*13,87.6,3,16,1.3))
        put(engine,'Bay9EAAB6',box(164,side*25,86,62,2,2))
        put(engine,'Bay121820',box(161,side*34,86,54,10,3))
        for x in range(140,184,5):
            put(engine,'Bay414D59',box(x,side*34,87.7,1.4,11,.65))
        put(engine,'Bay242932',box(-185,side*49,65,75,5,28))
        put(engine,'Bay414D59',box(-185,side*46,76,71,1.4,2))
        put(engine,'Bay9EAAB6',box(-215,side*38,52,5,4,1.2))
    put(engine,'BayB7252C',box(127,-34,87,5,6,3))
    put(engine,'Bay9EAAB6',box(163,0,87.5,36,2,1.4))
    put(engine,'Bay414D59',box(-224,0,53,4,94,5))
    # Recessed pull and trim on the moving tailgate.
    hatch=body[10][2]
    put(hatch,'Bay242932',box(-234,0,98,4,96,18))
    put(hatch,'Bay414D59',box(-231,0,95,2,24,4))
    put(hatch,'onyx',box(-229.7,0,95,1,18,2))
