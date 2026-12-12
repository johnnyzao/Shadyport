"""Peças da Foz em metros. Cada modelo usa uma malha e uma secção de material."""
from math import sin,cos,pi,radians
from barro import PALETTE


def tinta(nome, intensidade=0):
    # Duas coordenadas constantes por face, exatas em meia precisão.
    # 5 bits sRGB por canal e um índice de luz. Não há atlas nem amostras.
    r,g,b=(round(int(PALETTE[nome][i:i+2],16)*31/255) for i in (0,2,4))
    return r*32+g,b+32*intensidade


class Modelo:
    def __init__(self):
        self.vertices=[]
        self.uv=[]
        self.caixas=[]

    def face(self,cor,*points,luz=0):
        for i in range(1,len(points)-1):
            self.vertices.extend((points[0],points[i],points[i+1]))
            self.uv.extend([tinta(cor,luz)]*3)

    def caixa(self,x,y,z,w,d,h,cor,luz=0,yaw=0,inclinacao=0):
        # Origem do módulo na base. Frente local +Y. Enrolamento do Unreal.
        a,b=cos(radians(yaw)),sin(radians(yaw))
        corners=[]
        for k in (0,h):
            for i,j in ((-1,-1),(-1,1),(1,1),(1,-1)):
                corners.append((x+a*i*w/2-b*j*d/2,y+b*i*w/2+a*j*d/2,z+k+j*inclinacao/2))
        self.caixas.append(corners)
        for side in ((3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)):
            self.face(cor,*(corners[i] for i in side),luz=luz)

    def painel(self,x,y,z,w,d,h,cor,luz=0,yaw=0,inclinacao=0):
        # Só a frente das peças encostadas à parede. A profundidade real
        # fica reservada aos peitoris, portadas abertas e corpos salientes.
        a,b=cos(radians(yaw)),sin(radians(yaw))
        def ponto(u,v):
            return (x+u*a-b*d/2,y+u*b+a*d/2,z+v+inclinacao/2)
        self.face(cor,ponto(-w/2,0),ponto(w/2,0),ponto(w/2,h),ponto(-w/2,h),luz=luz)

    def disco(self,x,y,z,raio,cor):
        self.face(cor,*[(x+raio*cos(i*pi/8),y,z+raio*sin(i*pi/8)) for i in range(16)])


def telha(cor):
    m=Modelo()
    # Duas águas e as respetivas empenas, fechadas no topo.
    for s in (-1,1):
        m.face("pearl",(-.5*s,s*.5,0),(.5*s,s*.5,0),(0,s*.5,1))
        m.face(cor,(0,-s*.52,1.04),(0,s*.52,1.04),(.52*s,s*.52,0),(.52*s,-s*.52,0))
    return m


def janela(tipo):
    m=Modelo()
    c=m.painel
    c(0,.035,0,1.48,.10,1.91,"ivory")
    trim=("petrol","azul","pine","shade","blue")[tipo]
    c(0,.105,.1,1.25,.085,1.69,"ink" if tipo==0 else "oat" if tipo==2 else "pearl" if tipo==4 else "glass",
      (0,0,2,0,1)[tipo])
    c(0,.148,.1,.065,.08,1.69,trim)
    c(0,.15,1.32,1.28,.08,.08,trim)
    m.caixa(0,.135,-.06,1.64,.35,.12,trim)
    if tipo==3:
        # Duas portadas fechadas com travessas.
        for s in (-1,1):
            c(s*.328,.225,.1,.624,.09,1.7,trim)
        for z in (.37,1.43):
            c(0,.28,z,1.29,.07,.092,"tile")
    if tipo in (0,2):
        for s in (-1,1):
            m.caixa(s*.89,.28,.11,.52,.11,1.66,trim,yaw=s*27)
    return m


def entrada(cor):
    m=Modelo()
    c=m.painel
    c(0,.05,0,1.64,.13,2.77,"ivory")
    c(0,.136,0,1.39,.14,2.61,cor)
    c(0,.22,2.03,1.13,.05,.39,"pearl",1)
    c(0,.215,.23,1.09,.04,.65,"petrol" if cor!="petrol" else "ink")
    c(.46,.26,1,.10,.13,.16,"oat")
    m.caixa(0,.18,2.72,1.83,.64,.14,cor)
    return m


def varanda():
    m=Modelo()
    c=m.caixa
    c(0,.43,0,3.8,.93,.14,"biscuit")
    for x in (-1.79,-.61,.61,1.79):
        m.painel(x,.82,.14,.08,.075,.94,"ink")
    for z in (.31,1.02):
        m.painel(0,.82,z,3.72,.09,.085,"petrol")
        for s in (-1,1):
            c(s*1.82,.42,z,.075,.88,.085,"petrol")
    c(-.83,.51,.14,1.2,.41,.31,"tile")
    c(-.83,.51,.45,1.24,.45,.28,"leaf")
    return m


def toldo(cor):
    m=Modelo()
    for i in range(7):
        hue=cor if i%2==0 else "ivory"
        x=(i-3)*.51
        m.face(hue,(x-.255,0,.57),(x-.255,1.52,.09),(x+.255,1.52,.09),(x+.255,0,.57))
        m.face(hue,(x+.255,0,.51),(x+.255,1.52,.03),(x-.255,1.52,.03),(x-.255,0,.51))
        m.painel(x,1.47,-.22,.51,.1,.31,hue)
    return m


def correio():
    m=Modelo()
    m.caixa(0,.1,0,.49,.21,.56,"rose")
    m.caixa(0,.11,.56,.54,.27,.075,"shade")
    m.caixa(0,.215,.396,.36,.04,.056,"ink")
    m.caixa(0,.219,.225,.22,.04,.094,"ivory")
    return m


def chamine():
    m=Modelo()
    m.caixa(0,0,-.7,.74,.72,1.94,"pearl")
    m.caixa(0,0,1.24,.82,.8,.18,"shade")
    m.caixa(0,0,1.42,.61,.6,.32,"ink")
    m.caixa(0,0,1.74,.94,.91,.16,"tile")
    return m


def abrigo():
    m=Modelo()
    c=m.caixa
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
    c(0,0,2.72,5.3,2.56,.19,"petrol",inclinacao=.18)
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


def sinal(tipo):
    m=Modelo()
    m.caixa(0,0,-.08,.105,.105,2.46,"garage")
    if tipo==0:
        m.disco(0,.07,2.54,.59,"rose")
        m.caixa(0,.10,2.44,.88,.055,.20,"ivory")
    elif tipo==1:
        m.face("rose",(-.75,.07,3.03),(0,.07,1.72),(.75,.07,3.03))
        m.face("ivory",(-.545,.092,2.91),(0,.092,1.96),(.545,.092,2.91))
    else:
        m.disco(0,.07,2.55,.60,"azul")
        m.caixa(0,.11,2.48,.77,.07,.14,"ivory")
        for s in (-1,1):
            m.face("ivory",(.43,.149,2.55),(.055,.149,2.55+s*.34),(.055,.149,2.55-s*.34))
    return m


def poste(frio):
    m=Modelo()
    c=m.caixa
    c(0,0,-.23,.39,.39,.95,"petrol")
    c(0,0,.66,.17,.17,5.84,"ink")
    c(0,.86,6.45,.17,1.94,.17,"ink",inclinacao=.44)
    c(0,1.87,6.51,.63,1.36,.22,"petrol")
    c(0,1.87,6.33,.51,1.16,.19,"sky" if frio else "oat",5 if frio else 7)
    return m


def fumo():
    # Nuvens opacas de poucos polígonos. A envolvente cobre todo o ciclo.
    m=Modelo()
    for index in range(4):
        t=index/3
        def ponto(i,j):
            a=2*pi*i/7
            r=(0,.84,1,.76,0)[j]
            x,y,z=r*cos(a),r*sin(a),(j-2)*.5
            return ((1.85*t+x,.55*t+y,.56+5.25*t+z),(4*index+x+1,32*j+12*(y+1)))
        for j in range(4):
            for i in range(7):
                a,b,c,d=ponto(i,j),ponto(i,j+1),ponto(i+1,j+1),ponto(i+1,j)
                for tri in ([(a,b,c)] if j==0 else [(a,c,d)] if j==3 else [(a,b,c),(a,c,d)]):
                    for position,uv in tri:
                        m.vertices.append(position)
                        m.uv.append(uv)
    return m


def catalogo():
    models={"Telha":telha("tile"),"Barro":telha("terracotta"),
            "Varanda":varanda(),"Correio":correio(),"Chamine":chamine(),
            "Fumo":fumo(),"Paragem":abrigo(),"Poste":poste(False),"Led":poste(True)}
    for i in range(5):
        models["Janela"+str(i)]=janela(i)
    for i in range(3):
        models["Sinal"+str(i)]=sinal(i)
    for i,cor in enumerate(("petrol","azul","shade")):
        models["Porta"+str(i)]=entrada(cor)
        models["Toldo"+str(i)]=toldo(("salmon","azul","mint")[i])
    return models

