"""Equipamento de convés e de amarração sobre as implantações do Foz."""

from dataclasses import dataclass
from math import atan2, cos, degrees, radians, sin, sqrt

from foz_aldeia import aldeia
from foz_anel import eixo, ilha
from foz_douro import douro
from foz_marina import marina


@dataclass(frozen=True)
class Casco:
    x: float
    y: float
    conves: float
    comprimento: float
    boca: float
    rumo: float
    cor: str

    def ponto(self, frente, bordo):
        a = radians(self.rumo)
        return (self.x + frente*cos(a) - bordo*sin(a),
                self.y + frente*sin(a) + bordo*cos(a))


def observar(nome, lista):
    """Recolher as dimensões que o mesmo gerador vai desenhar no mapa."""
    def receber(label, x, y, z, w, d, h, color, yaw=0, pitch=0, roll=0, shape="Box"):
        if label == nome:
            length, beam, heading = (w, d, yaw) if w >= d else (d, w, yaw + 90)
            lista.append(Casco(x, y, z + h, length, beam, heading, color))
    return receber


def omitir(*args, **kwargs):
    pass


def equipar(add, bar, port):
    """Acrescentar pequenos volumes sem deslocar barcos, cais ou margens."""
    origem = port(0, 0)
    oriente = port(1, 0)
    rumo_marina = degrees(atan2(oriente[1]-origem[1], oriente[0]-origem[0]))

    def local(label, x, y, z, w, d, h, color, yaw=0, shape="Box"):
        add(label, *port(x, y), z, w, d, h, color,
            yaw=yaw+rumo_marina, shape=shape)

    def defensas(emit, barco, bordo, cor):
        for fracao in (-.22, .21):
            u = fracao*barco.comprimento
            lateral = .5*barco.boca*sqrt(1-(2*fracao)**2)
            emit("Defensa", *barco.ponto(u, bordo*(lateral+.06)),
                 barco.conves-.54, .24, .24, .65, cor, shape="Cylinder")

    def cunho(emit, x, y, z, yaw=0):
        emit("Pé do cunho", x, y, z, .24, .24, .20, "garage", shape="Cylinder")
        emit("Cunho", x, y, z+.17, .50, .18, .16, "ink", yaw=yaw)

    cascos = []
    marina(observar("Casco", cascos))
    for i, barco in enumerate(cascos):
        # A borda do casco mantém a linha de água. A alternância evita
        # que as duas filas de barcos leiam como uma grelha de blocos brancos.
        tinta=("azul","salmon","petrol","mint","shade","blue")[(i+i//7)%6]
        if i%7!=4:
            local("Cinta de cor",barco.x,barco.y,barco.conves-.46,
                  barco.comprimento+.07,barco.boca+.10,.32,tinta,barco.rumo,"Cylinder")
        if barco.cor=="cloud":
            # Alinha a cabine da lota, virada a norte, e as das seis fiadas.
            lota=barco.rumo==90
            x,y=barco.ponto(1 if lota else -1,0)
            altura=.95 if lota else .85
            local("Para-brisas",x,y,barco.conves+altura*.36,3.15 if lota else 3.58,
                  1.77 if lota else 1.82,altura*.41,"ink",barco.rumo)
            local("Capota",x,y,barco.conves+altura-.02,3.55 if lota else 3.87,
                  1.96,.14,tinta,barco.rumo)
        elif i%3==0:
            for bordo in (-1,1):
                local("Apoio da capota",*barco.ponto(1.25,bordo*.85),barco.conves,
                      .105,.105,1.56,"petrol",barco.rumo)
            local("Toldo de popa",*barco.ponto(1.25,0),barco.conves+1.53,
                  2.92,2.14,.16,tinta,barco.rumo)
        elif i%3==1:
            local("Banco de popa",*barco.ponto(1.6,0),barco.conves-.01,
                  .65,1.97,.39,tinta,barco.rumo)
        if i % 2 == 0:
            if barco.rumo == 90:
                bordo = 1
            else:
                bordo = -1 if barco.cor == "cloud" else 1
            defensas(local, barco, bordo, ("petrol", "sky", "salmon")[i % 3])
        if i % 5 == 0:
            local("Escotilha", *barco.ponto(.35*barco.comprimento, 0),
                  barco.conves-.02, .78, .65, .18, "garage", yaw=barco.rumo)

    for x in (-179, -143, -99, -11, 34, 78):
        cunho(local, x, 123.5, 4.01)
    for x in (-149, -19, 53, 186):
        cunho(local, x, 286.1, 4.02)
    for x in (179, 222):
        cunho(local, x, 220.9, -.45)
    for x, y, z, yaw, cor in (
        (153, 212, 4.01, -8, "sand"), (154, 213.2, 4.01, 7, "blue"),
        (152, 213.5, 4.01, 3, "sand"), (151.4, 213.5, 4.01, -2, "petrol"),
        (-169, 122.8, 4.01, -3, "salmon"), (43, 122.8, 4.01, 7, "mint"),
    ):
        local("Arca de serviço", x, y, z, .83, .67, .56, cor, yaw=yaw)

    rabelos = []
    douro(observar("Rabelo", rabelos), omitir, omitir, omitir)
    for i, barco in enumerate(rabelos):
        bordo = -1 if barco.y < 495 else 1
        add("Cobertura do rabelo",barco.x+4,barco.y+4*sin(radians(barco.rumo)),1.62,
            5.51,3.42,.22,("salmon","petrol","oat")[i%3],yaw=barco.rumo)
        defensas(add, barco, bordo, "bark")
        for recuo, lado in ((.32, -.46), (.26, .21)):
            add("Barril do rabelo", *barco.ponto(-recuo*barco.comprimento, lado),
                barco.conves-.075, .69, .69, .88, "bark", shape="Cylinder")
        u = -.32*barco.comprimento
        x, y = barco.ponto(u, bordo*.87)
        add("Pino do rabelo", x, y, barco.conves-.06, .20, .20, .28,
            "garage", shape="Cylinder")
        destino = barco.ponto(u+.95, bordo*4.25)
        bar("Amarra do rabelo", (x,y,barco.conves+.15), (*destino,-.12),
            .058, .058, "pearl" if i % 3 == 0 else "sand")

    barcas = []
    aldeia(observar("Barca", barcas), omitir, eixo, ilha())
    for i,barco in enumerate(barcas):
        bordo = 1
        add("Vigias da cabina",barco.x,barco.y-.5,.03,2.46,3.68,.46,"ink")
        add("Teto da cabina",barco.x,barco.y-.5,.76,2.78,4,.17,
            "azul" if i==0 else "shade")
        add("Galhardete",barco.x,barco.y+2.68,5.08,.09,1.32,.68,
            "salmon" if i==0 else "mint")
        defensas(add, barco, bordo, "pearl")
        add("Escotilha da barca", *barco.ponto(-3.12, 0), barco.conves-.02,
            .67, .72, .21, "petrol", yaw=barco.rumo)
        for frente in (-3.05, 2.92):
            x, y = barco.ponto(frente, 1.06)
            cunho(add, x, y, barco.conves, yaw=barco.rumo)
            bar("Amarra da barca", (x,y,barco.conves+.20),
                (-458.65,y+.48,-.02), .061, .061, "sand")
    for y in (628, 639):
        cunho(add, -458.65, y, -.22, yaw=90)
        add("Defensa da cabeça do cais", -458.23, y, -1.02, .31, .31, 1.04,
            "ink", shape="Cylinder")
    for x, y, yaw, cor in ((-466, 632.8, 7, "salmon"), (-467.12, 632.7, -4, "sand"),
                           (-468.18, 632.86, 2, "bark")):
        add("Arca do cais da ilha", x, y, -.22, .79, .69, .59, cor, yaw=yaw)
