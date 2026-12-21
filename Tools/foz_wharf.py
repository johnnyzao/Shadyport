"""Equipamento de convés e de amarração sobre as implantações do Foz."""

from dataclasses import dataclass
from math import atan2, cos, degrees, radians, sin, sqrt

from foz_village import village
from foz_ring import axis, island
from foz_douro import douro
from foz_marina import marina


@dataclass(frozen=True)
class Hull:
    x: float
    y: float
    deck: float
    span_length: float
    mouth: float
    bearing: float
    tint: str

    def point(self, front, rim):
        a = radians(self.bearing)
        return (self.x + front*cos(a) - rim*sin(a),
                self.y + front*sin(a) + rim*cos(a))


def observe(name, listing):
    """Recolher as dimensões que o mesmo gerador vai desenhar no mapa."""
    def receive(label, x, y, z, w, d, h, color, yaw=0, pitch=0, roll=0, shape="Box"):
        if label == name:
            length, beam, heading = (w, d, yaw) if w >= d else (d, w, yaw + 90)
            listing.append(Hull(x, y, z + h, length, beam, heading, color))
    return receive


def omit(*args, **kwargs):
    pass


def equip(add, bar, port):
    """Acrescentar pequenos volumes sem deslocar barcos, cais ou margens."""
    origin = port(0, 0)
    east = port(1, 0)
    marina_heading = degrees(atan2(east[1]-origin[1], east[0]-origin[0]))

    def local(label, x, y, z, w, d, h, color, yaw=0, shape="Box"):
        add(label, *port(x, y), z, w, d, h, color,
            yaw=yaw+marina_heading, shape=shape)

    def fenders(emit, boat, rim, tint):
        for fraction in (-.22, .21):
            u = fraction*boat.span_length
            lateral = .5*boat.mouth*sqrt(1-(2*fraction)**2)
            emit("Defensa", *boat.point(u, rim*(lateral+.06)),
                 boat.deck-.54, .24, .24, .65, tint, shape="Cylinder")

    def cleat(emit, x, y, z, yaw=0):
        emit("Pé do cunho", x, y, z, .24, .24, .20, "garage", shape="Cylinder")
        emit("Cunho", x, y, z+.17, .50, .18, .16, "ink", yaw=yaw)

    hulls = []
    marina(observe("Casco", hulls))
    for i, boat in enumerate(hulls):
        # A borda do casco mantém a linha de água. A alternância evita
        # que as duas filas de barcos leiam como uma grelha de blocos brancos.
        ink=("azul","salmon","petrol","mint","shade","blue")[(i+i//7)%6]
        if i%7!=4:
            local("Cinta de cor",boat.x,boat.y,boat.deck-.46,
                  boat.span_length+.07,boat.mouth+.10,.32,ink,boat.bearing,"Cylinder")
        if boat.tint=="cloud":
            # Alinha a cabine da lota, virada a norte, e as das seis fiadas.
            fishmarket=boat.bearing==90
            x,y=boat.point(1 if fishmarket else -1,0)
            height=.95 if fishmarket else .85
            local("Para-brisas",x,y,boat.deck+height*.36,3.15 if fishmarket else 3.58,
                  1.77 if fishmarket else 1.82,height*.41,"ink",boat.bearing)
            local("Capota",x,y,boat.deck+height-.02,3.55 if fishmarket else 3.87,
                  1.96,.14,ink,boat.bearing)
        elif i%3==0:
            for rim in (-1,1):
                local("Apoio da capota",*boat.point(1.25,rim*.85),boat.deck,
                      .105,.105,1.56,"petrol",boat.bearing)
            local("Toldo de popa",*boat.point(1.25,0),boat.deck+1.53,
                  2.92,2.14,.16,ink,boat.bearing)
        elif i%3==1:
            local("Banco de popa",*boat.point(1.6,0),boat.deck-.01,
                  .65,1.97,.39,ink,boat.bearing)
        if i % 2 == 0:
            if boat.bearing == 90:
                rim = 1
            else:
                rim = -1 if boat.tint == "cloud" else 1
            fenders(local, boat, rim, ("petrol", "sky", "salmon")[i % 3])
        if i % 5 == 0:
            local("Escotilha", *boat.point(.35*boat.span_length, 0),
                  boat.deck-.02, .78, .65, .18, "garage", yaw=boat.bearing)

    for x in (-179, -143, -99, -11, 34, 78):
        cleat(local, x, 123.5, 4.01)
    for x in (-149, -19, 53, 186):
        cleat(local, x, 286.1, 4.02)
    for x in (179, 222):
        cleat(local, x, 220.9, -.45)
    for x, y, z, yaw, tint in (
        (153, 212, 4.01, -8, "sand"), (154, 213.2, 4.01, 7, "blue"),
        (152, 213.5, 4.01, 3, "sand"), (151.4, 213.5, 4.01, -2, "petrol"),
        (-169, 122.8, 4.01, -3, "salmon"), (43, 122.8, 4.01, 7, "mint"),
    ):
        local("Arca de serviço", x, y, z, .83, .67, .56, tint, yaw=yaw)

    rabelos = []
    douro(observe("Rabelo", rabelos), omit, omit, omit)
    for i, boat in enumerate(rabelos):
        rim = -1 if boat.y < 495 else 1
        add("Cobertura do rabelo",boat.x+4,boat.y+4*sin(radians(boat.bearing)),1.62,
            5.51,3.42,.22,("salmon","petrol","oat")[i%3],yaw=boat.bearing)
        fenders(add, boat, rim, "bark")
        for setback, flank in ((.32, -.46), (.26, .21)):
            add("Barril do rabelo", *boat.point(-setback*boat.span_length, flank),
                boat.deck-.075, .69, .69, .88, "bark", shape="Cylinder")
        u = -.32*boat.span_length
        x, y = boat.point(u, rim*.87)
        add("Pino do rabelo", x, y, boat.deck-.06, .20, .20, .28,
            "garage", shape="Cylinder")
        target = boat.point(u+.95, rim*4.25)
        bar("Amarra do rabelo", (x,y,boat.deck+.15), (*target,-.12),
            .058, .058, "pearl" if i % 3 == 0 else "sand")

    barges = []
    village(observe("Barca", barges), omit, axis, island())
    for i,boat in enumerate(barges):
        rim = 1
        add("Vigias da cabina",boat.x,boat.y-.5,.03,2.46,3.68,.46,"ink")
        add("Teto da cabina",boat.x,boat.y-.5,.76,2.78,4,.17,
            "azul" if i==0 else "shade")
        add("Galhardete",boat.x,boat.y+2.68,5.08,.09,1.32,.68,
            "salmon" if i==0 else "mint")
        fenders(add, boat, rim, "pearl")
        add("Escotilha da barca", *boat.point(-3.12, 0), boat.deck-.02,
            .67, .72, .21, "petrol", yaw=boat.bearing)
        for front in (-3.05, 2.92):
            x, y = boat.point(front, 1.06)
            cleat(add, x, y, boat.deck, yaw=boat.bearing)
            bar("Amarra da barca", (x,y,boat.deck+.20),
                (-458.65,y+.48,-.02), .061, .061, "sand")
    for y in (628, 639):
        cleat(add, -458.65, y, -.22, yaw=90)
        add("Defensa da cabeça do cais", -458.23, y, -1.02, .31, .31, 1.04,
            "ink", shape="Cylinder")
    for x, y, yaw, tint in ((-466, 632.8, 7, "salmon"), (-467.12, 632.7, -4, "sand"),
                           (-468.18, 632.86, 2, "bark")):
        add("Arca do cais da ilha", x, y, -.22, .79, .69, .59, tint, yaw=yaw)
