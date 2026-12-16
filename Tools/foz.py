"""Foz · geometria comum da cidade e do voo livre. Coordenadas em metros."""
from collections import defaultdict
from math import atan2, cos, degrees, dist, hypot, pi, radians, sin
from random import Random

from baia import district
from barro import PALETTE, REPLACE
from foz_marina import marina
from foz_douro import douro
from foz_anel import travessia
from foz_cais import equipar
from foz_vida import Ambiente, LOTES

MAP = "/Game/Shadyport/Maps/Foz"
BRIDGE = 80
RIVER = 495
HEADING = degrees(atan2(100, 280))


def frame(x, y, angle):
    a, b = cos(radians(angle)), sin(radians(angle))
    return lambda u, v: (x + a*u - b*v, y + b*u + a*v)


LUZ = .65*hypot(100,280)
port = frame(*frame(-115,830,HEADING)(0,LUZ),HEADING)


def nucleo():
    # A marginal de saída substitui o limite sul e o oceano cobre todo o nível.
    return [p for p in district() if p.label != "Baía" and
            not (p.label == "Muralha" and p.y > 0)]


# Apenas a estrutura recebe colisão. Marcas, janelas, cabos, copas e água
# ficam fora da física, mesmo que partilhem material com uma superfície sólida.
ESTRUTURA = LOTES | {
    "Porta da Baía", "Guarda", "Transversal", "Largo de saída", "Saída",
    "Tabuleiro", "Longarina", "Pé", "Plinto", "Ponte da Luz", "Viga", "Torre",
    "Margem", "Paredão", "Bordo", "Marginal", "Eixo de ligação", "Tabuleiro baixo",
    "Largo", "Pilar antigo", "Escadaria", "Terreiro", "Passadiço", "Pontão",
    "Rabelo", "Cabina", "Subida", "Talude", "Pilar", "Socalco", "Socalco alto",
    "Encontro", "Mirante", "Sé", "Muralha", "Escarpa", "Funicular",
    "Acesso à Ribeira Negra", "Ribeira Negra", "Terreiro da Serra", "Mosteiro",
    "Rotunda", "Acesso ao Morro", "Rua do Morro", "Apoio", "Relevo", "Encosta",
    "Via da Foz", "Caixão", "Cornija", "Parapeito", "Sapata", "Cruzamento do cais",
    "Soco", "Acesso", "Largo da Fonte", "Passeio do largo", "Rampa do cais",
    "Cais da ilha", "Cabeça do cais", "Barca", "Terreno norte", "Margem poente",
    "Plataforma em degrau", "Terreno do porto nascente", "Marginal da bacia",
    "Cais poente", "Cais em degrau", "Cais nascente", "Rampa de serviço", "Lota",
    "Chegada da ponte", "Rua da rotunda", "Rotunda norte", "Ilhéu central",
    "Alameda", "Rua poente", "Jardins", "Dedo do pontão", "Casco", "Pontão da Lota",
    "Passadiço da Lota", "Fundação da península", "Cais sul", "Muralha sul do canal",
    "Rua do cais", "Praia da Baía", "Praia das Arribas", "Embasamento",
    "Caminho da península", "Via da encosta", "Rua curva da colina", "Rua alta",
    "Talude da via", "Muralha norte do canal", "Molhe do Gancho", "Molhe do Farol",
    "Passeio do molhe", "Curva do molhe", "Curva do passeio", "Farol sul",
    "Farolim do gancho", "Leixão", "Telha", "Telhado", "Cobertura", "Arco",
}


def build(ambiente=None, *, jogavel=False):
    if ambiente is None:
        ambiente=Ambiente()
    groups = defaultdict(list)
    rng = Random(1886)

    def add(label, x, y, z, dx, dy, dz, color, yaw=0, pitch=0, roll=0, shape="Box"):
        assert color in PALETTE and min(dx, dy, dz) > 0, (label, color, dx, dy, dz)
        if label in LOTES:
            ambiente.lotes.append((label,x,y,z,dx,dy,dz,yaw))
        batch=(shape,color,label in ESTRUTURA) if jogavel else (shape,color)
        groups[batch].append((x, y, z + dz/2, dx, dy, dz, yaw, pitch, roll))

    def bar(label, start, end, width, depth, color):
        x, y, z = (b-a for a, b in zip(start, end))
        middle = [(a+b)/2 for a, b in zip(start, end)]
        add(label, middle[0], middle[1], middle[2]-depth/2, dist(start, end)+.05,
            width, depth, color, degrees(atan2(y, x)), degrees(atan2(z, hypot(x, y))))

    def rock(x, y, w, d, h, color="biscuit", yaw=0):
        add("Relevo", x, y, -6, w, d, h+6, color, yaw, shape="Cylinder")

    def crown(x, y, z, size):
        add("Copa", x, y, z, size, size, size*1.35,
            rng.choice(("pine", "leaf", "leaf", "lime")), shape="Sphere")

    # The Baía retains the precise footprints, streets, garages, exchange and ferry.
    # Open only the southern wall and replace the old, finite water plane.
    add("Atlântico", 0, 500, -3.7, 25000, 25000, 2, "wave")
    for p in nucleo():
        if not p.solid:
            continue
        if jogavel:
            # O núcleo mantém atores individuais com os identificadores originais.
            if p.label in LOTES:
                ambiente.lotes.append((p.label,p.x,p.y,p.z,p.dx,p.dy,p.dz,0))
            continue
        key = REPLACE.get(p.label, {"blue": "azul", "brick": "tile", "slate": "ink",
                     "paving": "biscuit", "steel": "garage", "coral": "salmon",
                     "mint": "mint", "roof": "tile", "glass": "glass"}.get(p.color, "ivory"))
        add(p.label, p.x, p.y, p.z, p.dx, p.dy, p.dz, key, pitch=p.pitch)
    for x in (-101, 36, 125):
        for y in range(-211, 221, 12):
            if x == 36 or abs(y) > 16:
                add("Eixo", x, y, .01, .38, 5, .04, "biscuit")
    for y in (-211, -15, 15, 211):
        for x in range(-152, 136, 12):
            add("Eixo", x, y, .01, 5, .38, .04, "biscuit")
    # Break the rear edge of the old plate into a headland with inlets.
    for i, (x, y, w, d, h) in enumerate([
        (-217,-148,80,177,7), (-239,-96,110,156,15), (-213,21,78,233,6),
        (-250,68,124,206,23), (-222,169,97,191,11), (-166,-252,138,72,4),
        (-99,-249,94,58,3), (87,-248,142,58,4), (13,-230,111,41,1),
        (128,244,153,37,0), (-248,198,96,98,9)]):
        rock(x, y, w, d, h, "leaf" if i % 2 else "biscuit", i*13%25)
        for _ in range(5):
            crown(x+rng.uniform(-w*.26,w*.26),y+rng.uniform(-d*.26,d*.26),h-.6,rng.uniform(4,9))

    douro(add, bar, crown, rock)
    # Open the low route from the Baía without a cliff across the lane.
    bar("Porta da Baía", (-101,185,-.54),(-101,225,3.46),14,1.08,"shale")
    for x in (-108,-94):
        bar("Guarda",(x,185,.45),(x,225,4.45),.5,1,"biscuit")
    # A peninsula and an inland saddle lead to the Algarve crossing.
    for x in (-266,-180,-42,33,119,189,264):
        for y in (777,808):
            h = rng.uniform(8,17)
            add("Armazém", x,y,3.86,43,24,h,"ivory")
            add("Telhado", x,y,3.86+h,44,25,1.3,"tile")
    add("Transversal",-3,754,3.87,428,14,.14,"shale")
    add("Largo de saída",-108,825,-5,50,36,8.98,"biscuit")
    bar("Saída",(-101,797,3.85),(-115,830,3.85),14,.34,"shale")
    for x,y,w,d,h in [(-317,814,73,109,9),(-10,852,126,56,4),(81,864,138,99,10),
                        (309,800,64,178,18),(174,880,142,108,12),(213,919,60,78,6)]:
        rock(x,y,w,d,h,"sand",27)
        rock(x,y,w*.91,d*.94,h+.7,"leaf",27)
        for i in range(7):
            crown(x+rng.uniform(-w*.26,w*.26),y+rng.uniform(-d*.26,d*.26),h,rng.uniform(5,11))

    # Twin iron arch spanning 180 m. Tall hangers support the low deck.
    def arch(v):
        return 45-41*(v/90)**2

    for level, half, width in [(4,90,14),(48,217,14)]:
        add("Tabuleiro",BRIDGE,RIVER,level-1.65,width,half*2,1.65,"shale")
        for side in (-1,1):
            x = BRIDGE+side*(width/2-.2)
            add("Longarina",x,RIVER,level-1.95,.72,half*2,1.92,"ink")
            add("Guarda",x,RIVER,level,.35,half*2-(28 if level==48 else 0),1.1,"petrol")
        for v in range(-half+7,half-3,11):
            add("Eixo",BRIDGE,RIVER+v,level,.34,4,.04,"ivory")
    for side in (-1,1):
        x = BRIDGE+side*7.7
        for v in range(-90,90,5):
            for offset in (0,-3.3):
                bar("Arco",(x,RIVER+v,arch(v)+offset),
                    (x,RIVER+v+5,arch(v+5)+offset),1.25,1.08,"ink")
            bar("Treliça",(x,RIVER+v,arch(v)-(3.3 if v%10 else 0)),
                (x,RIVER+v+5,arch(v+5)-(0 if v%10 else 3.3)),.63,.65,"petrol")
        for v in range(-80,81,10):
            add("Pendural",x,RIVER+v,2.3,.74,.74,arch(v)-2.3,"ink")
            if abs(v)%20 == 0:
                add("Prumo",x,RIVER+v,arch(v),1.35,1.35,47-arch(v),"ink")
                add("Travessa",BRIDGE,RIVER+v,arch(v)-.6,16,1.1,1.1,"ink")
        for s in (-1,1):
            for v in (90,124,157,191):
                y = RIVER+s*v
                add("Pé",x,y,3.86,3.8,5.4,42.6,"garage")
                add("Plinto",x,y,-4,5.5,7.2,10,"biscuit")
                for i in range(4):
                    bar("Cruz",(x,y,7+9*i),(x,RIVER+s*(v+8),16+9*i),.8,.85,"ink")
                    bar("Cruz",(x,y,16+9*i),(x,RIVER+s*(v+8),7+9*i),.8,.85,"ink")
                add("Prumo",x,RIVER+s*(v+8),3.86,1.68,1.68,42.6,"ink")
    # Second silhouette: a white cable-stayed bridge, slightly rotated in plan.
    point = frame(-115,830,HEADING)
    length = LUZ
    def at(u,v,z):
        return (*point(u,v), z)
    for i in range(10):
        a,b = length*i/10, length*(i+1)/10
        za,zb = (4+6*sin(v/length*pi) for v in (a,b))
        bar("Ponte da Luz",at(0,a,za-1),at(0,b,zb-1),14,2,"shale")
        for s in (-1,1):
            bar("Viga",at(s*7,a,za-.44),at(s*7,b,zb-.44),1.1,2.8,"ivory")
        bar("Eixo",at(0,a,za+.02),at(0,(a+b)/2,(za+zb)/2+.02),.38,.05,"pearl")
    for c in (.3*length,.7*length):
        for side in (-1,1):
            bar("Torre",at(side*11,c,-5),at(side*8,c,48),3.2,4.1,"ivory")
            for direction in (-1,1):
                for i in range(1,6):
                    v = c+direction*i*7
                    bar("Tirante",at(side*8,c,24+4*i),
                        at(side*7,v,4+6*sin(v/length*pi)),.49,.49,"pearl")
        bar("Travessa",at(-9,c,37),at(9,c,37),3.1,2.4,"ivory")
        bar("Sapata",at(-13,c,0),at(13,c,0),9,5.1,"biscuit")

    def local(label,x,y,z,dx,dy,dz,color,yaw=0,pitch=0,roll=0,shape="Box"):
        add(label,*port(x,y),z,dx,dy,dz,color,yaw+HEADING,pitch,roll,shape)
    marina(local)
    # The river bends behind the upper town. Round masses bound the playable
    # footprint without extending the street grid into the distant hills.
    def hill(x,y,w,d,h,yaw,colour):
        add("Encosta",x,y,-h-9,w,d,2*h+9,colour,yaw,shape="Sphere")
        for _ in range(round(w/11)):
            a,b = rng.uniform(-.35,.35),rng.uniform(-.35,.35)
            xx, yy = frame(x,y,yaw)(w*a, d*b)
            top = (h+4.5)*(1-4*(a*a+b*b))**.5-4.5
            crown(xx,yy,top-2,rng.uniform(6,14))
    for x,y,w,d,h,a in [
        (293,243,156,147,32,13),(353,253,169,215,47,-3),
        (440,218,180,260,55,-16),(524,158,218,246,61,-22),
        (345,644,140,246,40,36),(420,603,245,273,56,31),
        (505,540,222,247,62,24),(523,690,181,225,47,-37),
        (374,773,240,190,43,31),(624,484,205,256,61,24),
        (689,370,167,245,42,39),(317,842,175,148,34,13),
        (-274,124,135,222,36,25),(-270,-91,108,176,29,25),
        (-342,228,173,136,28,-33),(-376,290,117,127,23,-8),
        (-382,729,120,141,25,7),(-367,810,139,145,27,6)
    ]:
        hill(x,y,w,d,h,a,rng.choice(("leaf","leaf","pine")))
    travessia(add, bar, port)
    equipar(add,bar,port)
    ambiente.rua(add,port,HEADING)
    return groups
