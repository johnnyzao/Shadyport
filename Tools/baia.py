"""Geometry in metres, X towards the ferry, Y towards the east. No editor dependencies."""
from dataclasses import dataclass

MAP = "/Game/Shadyport/Maps/Baia"
COLORS = {
    "slate":"202C41", "road":"344359", "paving":"9CA8AF", "foam":"F7EAD4",
    "blue":"247997", "brick":"C26954", "lime":"ECDBB7", "ochre":"D99767",
    "sea":"126689", "glass":"1B4258", "light":"FFD8A2", "mint":"53DCCB",
    "coral":"FC735D", "red":"AD3E42", "roof":"784844", "bag":"FFCA1C",
    "rubber":"101A25", "steel":"536470", "cyan":"8EF8F3", "amber":"FF892A",
    "floor":"65737C", "timber":"BC7949", "pane":"34718C",
}
STARTS = [(-137, side * 115 + lane, 1.05, side) for lane in (0,-3,3) for side in (-1,1)]
TARGETS = [(-121, side * 115 + lane, 1.45) for side in (-1,1) for lane in (-4,0,4)]

@dataclass(frozen=True)
class Box:
    label: str
    x: float
    y: float
    z: float  # base
    dx: float
    dy: float
    dz: float
    color: str
    pitch: float = 0
    solid: bool = True

def district():
    boxes = []
    def add(*args, **kwargs):
        boxes.append(Box(*args, **kwargs))

    add("Baía", 0,0,-2, 1600,1600,.3,"sea",solid=False)
    add("Baixa", -14,0,-2,322,450,2,"road")
    add("Cais", 153,0,-2,12,120,2,"paving")
    add("Passadeira", 161,0,-.3,4,4,.3,"foam")
    add("Ferry", 169,0,-1.7,12,34,1.7,"blue")
    add("Convés", 169,0,0,12,34,.08,"mint")
    add("Cabine", 173,0,.08,3,18,4,"foam")
    add("Ponte de comando",171.4,0,1.4,.15,16,1.4,"glass")
    add("Chaminé",173,5,4,2,2,3,"coral")
    add("Limite do convés",174.8,0,0,.4,34,1.2,"blue")
    for s in (-1,1):
        add("Amurada",169,s*16.8,0,12,.3,1.1,"foam")
        add("Limite do cais",158.8,s*31,0,.4,58,1.1,"foam")
        add("Molhe",146.8,s*142.5,0,.4,165,1.1,"paving")
        add("Muralha", -14,s*224.6,0,322,.8,2,"paving")
        add("Torre do porto",153,s*48,0,4,4,17,"brick")
        add("Farol",153,s*48,17,5,5,2,"light")
        # Six unobstructed spawns. The nearest targets are inside the garages.
        y=s*115
        add("Garagem", -151,y,0,1,25,6,"slate")
        add("Cobertura", -133,y,6,37,25,.5,"slate")
        accent="mint" if s<0 else "coral"
        # A continuous centre aisle keeps every round start and the ferry route open.
        for n in range(9):
            for col in range(-3,4):
                add("Pavimento",-148.5+4*n,y+col*3.3,.001,3.98,3.275,.006,"floor",solid=False)
        for lane in (-4,0,4):
            add("Pista",-129,y+lane,.008,15,2.4,.004,"rubber",solid=False)
            add("Pórtico",-121,y+lane,3.25,.42,3.65,1.08,"rubber",solid=False)
            add("Sinal",-121.23,y+lane,3.26,.05,3.64,.055,accent,solid=False)
            for t in (-1,1):
                add("Cabo",-121,y+lane+t*1.52,4.32,.055,.055,1.6,"steel",solid=False)
                add("Calha",-129,y+lane+t*1.2,.009,15,.07,.009,accent,solid=False)
                add("Baliza",-121,y+lane+t*.88,0,.15,.15,2.4,"steel",solid=False)
                add("LED",-121.08,y+lane+t*.88,.23,.04,.055,2.12,"cyan",solid=False)
        for t in (-1,1):
            for k,colour in enumerate(("pane","timber","steel","paving")):
                # Samples seen at a shallow angle from the starting line.
                x=-124-2.7*k
                add("Painel",x,y+t*8.55,.18,2.55,.24,2.85,colour)
                add("Caixilho",x,y+t*8.55,3.03,2.67,.36,.19,"rubber")
                add("Faixa técnica",x,y+t*8.55,.08,2.67,.38,.16,"amber",solid=False)
                add("Divisória",x+1.29,y+t*8.55,0,.13,.34,3.1,"rubber")
            for n in range(3):
                add("Conduta",-132,y+t*(3.25+n*.3),5.18,34,.21,.23,("amber","steel","rubber")[n],solid=False)
            for n in range(7):
                add("Trave",-134+n*3,y+t*7.75,0,.13,.19,4.5,"steel",solid=False)
                add("Luz lateral",-134.08+n*3,y+t*7.75,.65,.045,.13,3.2,"cyan",solid=False)
            for n in range(2):
                add("Armário",-119,y+t*(7.1+n*1.74),0,1.45,1.66,2.5,"rubber")
                for j in range(7):
                    add("Gaveta",-119.74,y+t*(7.1+n*1.74),.14+j*.32,.05,1.54,.29,accent,solid=False)
                    add("Pega",-119.79,y+t*(7.1+n*1.74),.33+j*.32,.05,.79,.05,"steel",solid=False)
        add("Friso", -114.4,y,5.25,.25,25,.8,accent)
        add("Plinto", -115,y,0,.32,23,.02,accent,solid=False)
        for lane in (-4,0,4):
            add("Base da placa",-121,y+lane,0,.82,1.3,.16,"slate",solid=False)
            add("Suporte",-121,y+lane,.16,.18,.18,.65,"paving",solid=False)
            for n in range(6):
                add("Guia",-134+2.25*n,y+lane,0,1.2,.08,.015,accent,solid=False)
        for x in (-130,-123,-116):
            add("Viga",x,y,5.5,.4,24,.5,"slate")
            add("Linha de luz",x-.22,y,5.55,.05,12,.055,"light",solid=False)
        for t in (-1,1):
            add("Oficina", -133,y+t*12,0,36,.5,6,"blue" if s<0 else "brick")
            add("Rodapé",-133,y+t*11.7,0,36,.15,1.25,"slate")
            add("Banda",-133,y+t*11.7,1.25,36,.16,.2,accent,solid=False)
            add("Limite da pista",-127,y+t*7,0,21,.14,.02,"foam",solid=False)
            for x in (-130,-123,-116):
                add("Coluna",x,y+t*10.4,0,.7,.7,5.6,"slate")
                add("Proteção",x,y+t*10.4,0,.77,.77,1.4,accent)
                add("Faixa da coluna",x,y+t*10.4,1.05,.8,.8,.13,"foam",solid=False)
            for x in (-144,-134,-124):
                add("Luz da garagem", x,y+t*6,5.85,.35,8,.12,"light",solid=False)
            add("Faixa", -101,y+t*6,0,25,.14,.015,"foam",solid=False)
        # Approaches meet at the square with an open route behind the exchange.
        for x,cy,w,d in [(-141,52,55,67),(-140,177,49,66),(-63,150,48,100),
                          (-60,53,45,54),(1,151,46,99),(0,56,52,50),
                          (74,43,52,42),(79,131,62,92),(76,190,49,12)]:
            h=10+(int(cy)+s)%6*2
            color=("brick","blue","lime","ochre")[(int(cy)+s)%4]
            cy*=s
            add("Passeio",x,cy,0,w+3,d+3,.14,"paving")
            add("Quarteirão",x,cy,0,w,d,h,color)
            add("Cornija",x,cy,h,w+.7,d+.7,.4,"foam")
            add("Telhado",x,cy,h+.4,w-1,d-1,1,"roof")
            for j in range(1,int(d//5)+1):
                add("Ombreira",x-w/2-.16,cy-d/2+j*5,0,.35,.55,h,color,solid=False)
            for j in range(1,int(w//5)+1):
                add("Pilastra",x-w/2+j*5,cy-s*(d/2+.18),0,.55,.42,h,color,solid=False)
            for i in range(1,int(h/3)):
                for side in (-1,1):
                    add("Vãos",x+side*(w/2+.03),cy,3*i,.1,d-3,1.25,
                        "light" if i%3==0 else "glass",solid=False)
                    add("Varandas",x,cy+side*(d/2+.05),3*i,w-3,.12,1.4,"glass",solid=False)
        for x in range(-95,135,10):
            add("Marcação marginal",x,211*s,0,4,.2,.01,"foam",solid=False)
        for x in (-101,36,125):
            for cy in (21,85,173):
                add("Candeeiro",x,s*cy,0,.22,.22,6,"slate")
                add("Lanterna",x,s*cy,6,1,.6,.5,"light")
        # Two ramp approaches lead to the raised pedestrian square.
        add("Rampa", -40,s*8, .9-.1,16.13,5,.2,"paving",pitch=7.125)
        add("Patamar", -29,s*8,0,6,5,2,"paving")
    add("Limite norte",-174.5,0,0,1,450,2,"paving")
    add("Largo", -21,0,0,10,26,2,"paving")
    add("Câmbio", -4,0,0,24,24,2,"lime")
    add("Varanda",11,0,0,6,24,2,"blue")
    for s in (-1,1):
        add("Parede lateral",-4,11.8*s,2,24,.4,5,"blue")
        for x in (-15,7):
            add("Pilar", x,s*6,2,.75,.75,5,"lime")
        # Street stairs lead back up to the drop point from either side.
        for i in range(10):
            add("Escada",11,s*(16.75-i*.5),0,5,.5,(i+1)*.2,"paving")
    add("Telheiro", -4,0,7,26,25,.5,"brick")
    add("Relógio", -10,9,7.5,5,5,14,"lime")
    add("Coroamento", -10,9,21.5,6,6,2,"blue")
    add("Relógio luminoso", -12.55,9,17, .15,3,3,"light")
    add("Mercado do peixe",81,0,0,54,18,6,"foam")
    add("Alpendre do mercado",81,0,6,56,22,.55,"roof")
    # The exchange, dock and fish market each have a recognisable silhouette.
    add("Letreiro do câmbio",-17.12,0,5.25,.25,15,1.67,"rubber",solid=False)
    add("Néon do câmbio",-17.28,0,5.28,.04,15,.07,"cyan",solid=False)
    add("Pala da varanda",8.6,0,6.45,.42,16,.52,"rubber",solid=False)
    add("Luz do cofre",8.36,0,6.46,.06,15,.08,"light",solid=False)
    add("Marcação do cofre",10,0,2.01,2.8,3.8,.02,"rubber",solid=False)
    for x in (-13,-8,-3,2,7):
        add("Teto nervurado",x,0,6.8,.24,23,.19,"steel",solid=False)
        add("Iluminação interior",x,0,6.75,.16,9,.05,"light",solid=False)
    for x in (-9,-2,5):
        add("Junta de pavimento",x,0,2.01,.04,22,.01,"ochre",solid=False)
    add("Mercado / painel",53.83,0,3.5,.3,17,2.35,"blue",solid=False)
    add("Mercado / néon",53.66,0,3.53,.08,17,.06,"light",solid=False)
    for s in (-1,1):
        add("Indicação da marginal",-82,s*98.49,3.35,24,.23,2.7,"rubber",solid=False)
        add("Fita da marginal",-82,s*98.34,3.43,24,.06,.1,"cyan",solid=False)
        add("Indicação da garagem",-88.53,s*115,3.55,.24,16,2.1,"rubber",solid=False)
        add("Friso à saída",-88.67,s*115,3.56,.06,16,.09,"cyan",solid=False)
        add("Linha de berma",-111,s*65,0,.13,90,.024,"foam",solid=False)
        for j in range(13):
            add("Linha da avenida",-102,s*(18+7*j),0,.15,3,.023,"bag",solid=False)
        for j in range(26):
            add("Rota do ferry",-90+j*9,s*15.3,0,4,.13,.022,"foam",solid=False)
        for j in range(5):
            add("Porta do mercado",53.9,s*(.84+j*1.72),.04,.17,1.56,2.97,"pane",solid=False)
            add("Toldo do mercado",53.27,s*(.84+j*1.72),3.05,1.74,1.72,.23,"coral" if j%2 else "foam",pitch=12,solid=False)
        for j in range(9):
            x=57+j*6
            add("Banca",x,s*9.09,.26,5.32,.19,2.65,"glass",solid=False)
            add("Balcão",x,s*9.35,.04,5.54,.7,.95,"blue",solid=False)
            add("Bordo",x,s*9.36,.99,5.61,.78,.12,"foam",solid=False)
            for dx in (-2,-1,0,1,2):
                add("Toldo",x+dx,s*9.66,3,1,1.55,.18,"red" if dx%2 else "foam",solid=False)
        for x in (-15,7):
            add("Rodapé do pilar",x,s*6,2.02,.82,.82,1.06,"slate",solid=False)
            add("Luz do pilar",x-.4,s*6,3.3,.085,.12,2.85,"cyan",solid=False)
        add("Moldura da caixa",10,s*1.88,2.04,2.8,.065,.025,"bag",solid=False)
        for j in range(6):
            x=-13+j*3.65
            add("Vidro do balcão",x,s*11.54,2.87,3.24,.15,2.76,"pane",solid=False)
            add("Cofre lateral",x,s*11.32,2.02,3.4,.56,.96,"steel",solid=False)
            add("Remate do balcão",x,s*11.29,2.98,3.55,.76,.14,"foam",solid=False)
        for j in range(4):
            add("Vigia",171.32,s*(2.5+j*3.3),1.4,.11,.14,1.45,"foam",solid=False)
        add("Baliza do convés",163.6,s*2.35,.09,.26,.26,3.15,"slate",solid=False)
        add("Foco de chegada",163.6,s*2.35,3.24,.36,.36,.4,"light",solid=False)
    add("Destino",163.6,0,3.68,.37,7.3,1.23,"blue",solid=False)
    for i in range(9):
        add("Passadeira do cais",144+i*1.42,0,.012,.6,3.2,.02,"foam",solid=False)
    for i in range(10):
        add("Escadaria do largo", -30.75+i*.5,0,0,.5,8,(i+1)*.2,"paving")
    for y in range(-12,13,3):
        add("Travessia",35,y,0,7,1.5,.025,"foam",solid=False)
    return boxes
