"""Peças da Foz em metros. Cada modelo usa uma malha e uma secção de material."""
from math import sin,cos,pi,radians
from clay import PALETTE


def ink(name, intensity=0):
    # Duas coordenadas constantes por face, exatas em meia precisão.
    # 5 bits sRGB por canal e um índice de luz. Não há atlas nem amostras.
    r,g,b=(round(int(PALETTE[name][i:i+2],16)*31/255) for i in (0,2,4))
    return r*32+g,b+32*intensity


class Model:
    def __init__(self):
        self.vertices=[]
        self.uv=[]
        self.boxes=[]

    def face(self,tint,*points,light=0):
        for i in range(1,len(points)-1):
            self.vertices.extend((points[0],points[i],points[i+1]))
            self.uv.extend([ink(tint,light)]*3)

    def box(self,x,y,z,w,d,h,tint,light=0,yaw=0,slope=0):
        # Origem do módulo na base. Frente local +Y. Enrolamento do Unreal.
        a,b=cos(radians(yaw)),sin(radians(yaw))
        corners=[]
        for k in (0,h):
            for i,j in ((-1,-1),(-1,1),(1,1),(1,-1)):
                corners.append((x+a*i*w/2-b*j*d/2,y+b*i*w/2+a*j*d/2,z+k+j*slope/2))
        self.boxes.append(corners)
        for side in ((3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)):
            self.face(tint,*(corners[i] for i in side),light=light)

    def panel(self,x,y,z,w,d,h,tint,light=0,yaw=0,slope=0):
        # Só a frente das peças encostadas à parede. A profundidade real
        # fica reservada aos peitoris, portadas abertas e corpos salientes.
        a,b=cos(radians(yaw)),sin(radians(yaw))
        def point(u,v):
            return (x+u*a-b*d/2,y+u*b+a*d/2,z+v+slope/2)
        self.face(tint,point(-w/2,0),point(w/2,0),point(w/2,h),point(-w/2,h),light=light)

    def disc(self,x,y,z,radius,tint):
        self.face(tint,*[(x+radius*cos(i*pi/8),y,z+radius*sin(i*pi/8)) for i in range(16)])


def rooftile(tint):
    m=Model()
    # Duas águas e as respetivas empenas, fechadas no topo.
    for s in (-1,1):
        m.face("pearl",(-.5*s,s*.5,0),(.5*s,s*.5,0),(0,s*.5,1))
        m.face(tint,(0,-s*.52,1.04),(0,s*.52,1.04),(.52*s,s*.52,0),(.52*s,-s*.52,0))
    return m


def window(variety):
    m=Model()
    c=m.panel
    c(0,.035,0,1.48,.10,1.91,"ivory")
    trim=("petrol","azul","pine","shade","blue")[variety]
    c(0,.105,.1,1.25,.085,1.69,"ink" if variety==0 else "oat" if variety==2 else "pearl" if variety==4 else "glass",
      (0,0,2,0,1)[variety])
    c(0,.148,.1,.065,.08,1.69,trim)
    c(0,.15,1.32,1.28,.08,.08,trim)
    m.box(0,.135,-.06,1.64,.35,.12,trim)
    if variety==3:
        # Duas portadas fechadas com travessas.
        for s in (-1,1):
            c(s*.328,.225,.1,.624,.09,1.7,trim)
        for z in (.37,1.43):
            c(0,.28,z,1.29,.07,.092,"tile")
    if variety in (0,2):
        for s in (-1,1):
            m.box(s*.89,.28,.11,.52,.11,1.66,trim,yaw=s*27)
    return m


def entry(tint):
    m=Model()
    c=m.panel
    c(0,.05,0,1.64,.13,2.77,"ivory")
    c(0,.136,0,1.39,.14,2.61,tint)
    c(0,.22,2.03,1.13,.05,.39,"pearl",1)
    c(0,.215,.23,1.09,.04,.65,"petrol" if tint!="petrol" else "ink")
    c(.46,.26,1,.10,.13,.16,"oat")
    m.box(0,.18,2.72,1.83,.64,.14,tint)
    return m


def balcony():
    m=Model()
    c=m.box
    c(0,.43,0,3.8,.93,.14,"biscuit")
    for x in (-1.79,-.61,.61,1.79):
        m.panel(x,.82,.14,.08,.075,.94,"ink")
    for z in (.31,1.02):
        m.panel(0,.82,z,3.72,.09,.085,"petrol")
        for s in (-1,1):
            c(s*1.82,.42,z,.075,.88,.085,"petrol")
    c(-.83,.51,.14,1.2,.41,.31,"tile")
    c(-.83,.51,.45,1.24,.45,.28,"leaf")
    return m


def awning(tint):
    m=Model()
    for i in range(7):
        hue=tint if i%2==0 else "ivory"
        x=(i-3)*.51
        m.face(hue,(x-.255,0,.57),(x-.255,1.52,.09),(x+.255,1.52,.09),(x+.255,0,.57))
        m.face(hue,(x+.255,0,.51),(x+.255,1.52,.03),(x-.255,1.52,.03),(x-.255,0,.51))
        m.panel(x,1.47,-.22,.51,.1,.31,hue)
    return m


def mailbox():
    m=Model()
    m.box(0,.1,0,.49,.21,.56,"rose")
    m.box(0,.11,.56,.54,.27,.075,"shade")
    m.box(0,.215,.396,.36,.04,.056,"ink")
    m.box(0,.219,.225,.22,.04,.094,"ivory")
    return m


def chimney():
    m=Model()
    m.box(0,0,-.7,.74,.72,1.94,"pearl")
    m.box(0,0,1.24,.82,.8,.18,"shade")
    m.box(0,0,1.42,.61,.6,.32,"ink")
    m.box(0,0,1.74,.94,.91,.16,"tile")
    return m


def shelter():
    m=Model()
    c=m.box
    c(0,0,-.17,5.6,2.34,.24,"biscuit")
    for x in (-2.32,0,2.32):
        c(x,-.86,0,.13,.14,2.73,"ink")
    c(0,-.9,.46,4.62,.075,1.65,"glass")
    c(0,-.83,1.31,4.59,.08,.12,"salmon")
    for x in (-1.8,.62):
        c(x,-.24,.08,.14,.45,.41,"ink")
    c(-.56,-.27,.46,3.37,.61,.14,"tile")
    c(-.56,-.64,.72,3.37,.1,.42,"tile")
    c(1.69,-.8,.87,.94,.09,1.44,"ivory")
    for i in range(5):
        c(1.66,-.74,2.02-i*.198,.7-.06*(i%3),.045,.066,"azul" if i else "salmon")
    c(0,0,2.72,5.3,2.56,.19,"petrol",slope=.18)
    c(0,1.23,2.63,5.33,.16,.28,"salmon")
    c(0,.7,2.65,3.9,.1,.115,"pearl",3)
    # Pictograma de autocarro visível da via.
    c(2.42,.77,0,.10,.10,3.65,"ink")
    c(2.42,.79,2.72,1.08,.15,1.11,"azul")
    c(2.42,.89,2.97,.68,.08,.7,"ivory")
    c(2.42,.95,3.23,.56,.07,.29,"ink")
    for x in (2.19,2.65):
        c(x,.89,2.86,.13,.075,.16,"ivory")
        c(x,.95,3.04,.1,.06,.10,"ink")
    return m


def sign(variety):
    m=Model()
    m.box(0,0,-.08,.105,.105,2.46,"garage")
    if variety==0:
        m.disc(0,.07,2.54,.59,"rose")
        m.box(0,.10,2.44,.88,.055,.20,"ivory")
    elif variety==1:
        m.face("rose",(-.75,.07,3.03),(0,.07,1.72),(.75,.07,3.03))
        m.face("ivory",(-.545,.092,2.91),(0,.092,1.96),(.545,.092,2.91))
    else:
        m.disc(0,.07,2.55,.60,"azul")
        m.box(0,.11,2.48,.77,.07,.14,"ivory")
        for s in (-1,1):
            m.face("ivory",(.43,.149,2.55),(.055,.149,2.55+s*.34),(.055,.149,2.55-s*.34))
    return m


def post(cold):
    m=Model()
    c=m.box
    c(0,0,-.23,.39,.39,.95,"petrol")
    c(0,0,.66,.17,.17,5.84,"ink")
    c(0,.86,6.45,.17,1.94,.17,"ink",slope=.44)
    c(0,1.87,6.51,.63,1.36,.22,"petrol")
    c(0,1.87,6.33,.51,1.16,.19,"sky" if cold else "oat",5 if cold else 7)
    return m


def smoke():
    # Nuvens opacas de poucos polígonos. A envolvente cobre todo o ciclo.
    m=Model()
    for index in range(4):
        t=index/3
        def point(i,j):
            a=2*pi*i/7
            r=(0,.84,1,.76,0)[j]
            x,y,z=r*cos(a),r*sin(a),(j-2)*.5
            return ((1.85*t+x,.55*t+y,.56+5.25*t+z),(4*index+x+1,32*j+12*(y+1)))
        for j in range(4):
            for i in range(7):
                a,b,c,d=point(i,j),point(i,j+1),point(i+1,j+1),point(i+1,j)
                for tri in ([(a,b,c)] if j==0 else [(a,c,d)] if j==3 else [(a,b,c),(a,c,d)]):
                    for position,uv in tri:
                        m.vertices.append(position)
                        m.uv.append(uv)
    return m


def catalog():
    models={"Telha":rooftile("tile"),"Barro":rooftile("terracotta"),
            "Varanda":balcony(),"Correio":mailbox(),"Chamine":chimney(),
            "Fumo":smoke(),"Paragem":shelter(),"Poste":post(False),"Led":post(True)}
    for i in range(5):
        models["Janela"+str(i)]=window(i)
    for i in range(3):
        models["Sinal"+str(i)]=sign(i)
    for i,tint in enumerate(("petrol","azul","shade")):
        models["Porta"+str(i)]=entry(tint)
        models["Toldo"+str(i)]=awning(("salmon","azul","mint")[i])
    return models

