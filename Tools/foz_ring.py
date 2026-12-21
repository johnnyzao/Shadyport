"""Anel da Foz. Duas pontes curtas e uma estrada sobre a Ilha do Meio."""
from collections import defaultdict
from math import atan2, cos, degrees, dist, hypot, pi, sin
from foz_douro import margin
from foz_village import village
from foz_plates import plates


def axis(t):
    return -501-78*t+60*t*t,554+168*t,6


def curve(a, b, c, d, n, climb=0):
    """Eixo em planta e concordâncias sem degrau nos encontros."""
    result = []
    for i in range(n+1):
        t=i/n
        u=1-t
        x,y=(u**3*p+3*t*u*u*q+3*t*t*u*r+t**3*s
             for p,q,r,s in zip(a,b,c,d))
        z=a[2]+(d[2]-a[2])*t*t*(3-2*t)+climb*sin(pi*t)**2
        result.append((x,y,z))
    return result


def stretches(port):
    """Ponte do Porto, caminho em terra, ponte da Marina e alameda."""
    a=(-345,margin(-345,1)-14,4)
    d=(*port(-280,0),4)
    e=(*port(-225,85),4)
    north_bridge=curve(a,(-427,a[1]-82*12/69),(-462,470),axis(0),25,6.4)
    roadway=[axis(i/16) for i in range(17)]
    south_bridge=curve(axis(1),(-500,798),port(-287,-53),d,21,4.65)
    access=curve(d,port(-273,53),port(-270,84),e,15)
    return north_bridge,roadway,south_bridge,access


def return_road(port):
    parts=stretches(port)
    return parts[0]+[v for section in parts[1:] for v in section[1:]]


# Largura da vertente do mar, largura do lado da enseada e cota da crista.
# A estrada tem uma plataforma horizontal contínua entre as duas margens.
PROFILES=[
    (19,17,6),(44,30,8),(60,44,12),(69,49,15),(87,58,18),
    (102,54,23),(113,51,24),(96,43,22),(93,39,20),
    (75,43,16),(69,52,13),(83,58,14),(87,54,18),
    (71,47,16),(64,40,12),(43,28,8),(21,17,6)]


def island():
    """Triângulos em coordenadas globais. As duas faces internas são o leito da via."""
    faces=defaultdict(list)
    def band(a,b,c,d,color):
        faces[color].extend(((a,b,c),(a,c,d)))
    rows=[]
    for i,(west,east,h) in enumerate(PROFILES):
        x,y,_=axis(i/16)
        rows.append([(x-west-6,y,-5),(x-west,y,h*.49-2),(x-west+2,y,h*.49),
                     (x-west*.68,y,h),(x-12,y,5.94),(x+12,y,5.94),
                     (x+east*.81,y,4.4),(x+east,y,1.3),(x+east+5,y,-5)])
    # A costa envolve as cabeceiras e a largura total da estrada na curva.
    rows.insert(0,[(x,y-4,z) for x,y,z in rows[0]])
    rows.append([(x,y+4,z) for x,y,z in rows[-1]])
    for a,b in zip(rows,rows[1:]):
        for j,color in enumerate(("terracotta","sand","leaf","leaf","leaf",
                                  "leaf","sand","sand")):
            band(a[j],b[j],b[j+1],a[j+1],color)
    for row in (rows[0],list(reversed(rows[-1]))):
        for a,b in zip(row,row[1:]):
            if a[2]>-5:
                faces["sand"].append((a,b,(*a[:2],-5)))
            if b[2]>-5:
                faces["sand"].append(((*a[:2],-5),b,(*b[:2],-5)))
    return faces


def crossing(add,bar,port):
    def asphalt(a,b,width,depth,bridge):
        dx,dy,dz=(v-u for u,v in zip(a,b))
        run=hypot(dx,dy)
        yaw=degrees(atan2(dy,dx))
        slope=atan2(dz,run)
        x,y,z=((u+v)/2 for u,v in zip(a,b))
        # As peças sobrepõem-se nas curvas. Na ilha só existe o pavimento.
        add("Via da Foz",x,y,z-depth*(1+cos(slope))/2,dist(a,b)+1.55,
            width,depth,"shale",yaw,degrees(slope))
        if run>8:
            add("Eixo",x,y,z+.01,4.1,.33,.045,"ivory",yaw,degrees(slope))
        if not bridge:
            return
        def at(t,side,height):
            return a[0]+dx*t-dy/run*side,a[1]+dy*t+dx/run*side,a[2]+dz*t+height
        bar("Caixão",at(-.04,0,-1.85),at(1.04,0,-1.85),10,1.3,"sand")
        for v in (-7.4,7.4):
            bar("Cornija",at(-.085,v,-.71),at(1.085,v,-.71),1.2,1.62,"pearl")
            bar("Parapeito",at(-.085,v,.48),at(1.085,v,.48),.45,.95,"ivory")

    north,road,south,arrival=stretches(port)
    for span in (north,south):
        for a,b in zip(span,span[1:]):
            asphalt(a,b,15.6,1.45,True)
        # O vão central fica livre sobre o canal. Os pilares terminam em terra.
        last=len(span)-1
        for i in (0,4,8,last-8,last-4,last):
            x,y,z=span[i]
            p,q=span[max(i-1,0)],span[min(i+1,last)]
            yaw=degrees(atan2(q[1]-p[1],q[0]-p[0]))
            end=i==0 or i==last
            add("Sapata",x,y,-5,7,12,5.1,"biscuit",yaw)
            add("Encontro" if end else "Pilar",x,y,0,4,14 if end else 7,z-2.2,"sand",yaw)
            add("Apoio",x,y,z-3.1,6,13,1.55,"biscuit",yaw)
    for span in (road,arrival):
        for a,b in zip(span,span[1:]):
            asphalt(a,b,13,.30,False)
    add("Cruzamento do cais",*port(-230,85),3.84,16,15,.18,"shale",
        degrees(atan2(100,280)))
    village(add,bar,axis,island())
    plates(add,axis)
    for i in (2,3,4,8,9,11,12,13,14):
        x,y,_=axis(i/16)
        west,_,h=PROFILES[i]
        for j in range(1+i%3):
            size=5+(i+3*j)%5
            add("Copa",x-west*.68+j*5,y+j*2,h-2-j*1.6,size,size,1.3*size,
                ("leaf","pine","lime")[(i+j)%3],shape="Sphere")

