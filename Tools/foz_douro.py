"""Foz · frente ribeirinha. Estudo de proporções observado no Google Maps em 3D.
Coordenadas próprias do jogo em metros. O eixo da ponte serve de referência.
"""
from math import atan2, cos, degrees, hypot, radians, sin
from random import Random

# (X, cais da cidade, cais das caves). O estreitamento está junto ao arco.
MARGENS = [(-356,379,663),(-287,391,666),(-214,413,659),(-163,419,647),
           (-112,418,633),(-69,416,620),(-15,410,605),(42,402,596),
           (67,405,586),(93,405,584),(137,390,578),(191,374,559),
           (253,358,546),(320,344,528)]


def margem(x, lado):
    for p,q in zip(MARGENS,MARGENS[1:]):
        if x <= q[0]:
            return p[lado]+(x-p[0])*(q[lado]-p[lado])/(q[0]-p[0])
    return MARGENS[-1][lado]


def douro(add, bar, crown, rock):
    rng = Random(1877)

    def linha(nome,a,b,largura,base,altura,cor,extra=0):
        dx,dy=b[0]-a[0],b[1]-a[1]
        add(nome,(a[0]+b[0])/2,(a[1]+b[1])/2,base,
            hypot(dx,dy)+extra,largura,altura,cor,degrees(atan2(dy,dx)))

    def casa(x,y,z,w,d,h,angle,wall,roof=None):
        add("Lote",x,y,z-.18,w-.16,d,h+.18,wall,angle)
        a,b = cos(radians(angle)),sin(radians(angle))
        roof=roof or rng.choice(("tile","terracotta","terracotta","shade"))
        for side in (-1,1):
            t=side*w/4
            add("Água",x+a*t,y+b*t,z+h+w*.092-.22,w*.539,d+.36,.48,
                roof,yaw=angle,pitch=-side*20)

    for lado in (1,2):
        cidade = lado==1
        s = -1 if cidade else 1
        fundo = 225 if cidade else 830

        def y(x,offset=0):
            return margem(x,lado)+s*offset

        def direcao(x):
            return degrees(atan2(y(x+3)-y(x-3),6))

        # Faixa contínua com bordo poligonal. O muro e a rua seguem a mesma
        # diretriz, mas os edifícios recuam nas praças e nas entradas da ponte.
        for x in range(-352,320,8):
            shore = y(x,5)
            add("Margem",x,(fundo+shore)/2,-5,8,abs(fundo-shore),8.83,"biscuit")
        for a,b in zip(MARGENS,MARGENS[1:]):
            x1,x2 = a[0],b[0]
            for label,off,w,base,hue,col,overlap in (
                ("Paredão",5.2,11,-5,8.86,"biscuit",3),
                ("Bordo",.5,1.3,3.85,.22,"pearl",.45),
                ("Marginal",14,11.5,3.83,.17,"shale",3)):
                linha(label,(x1,y(x1,off)),(x2,y(x2,off)),w,base,hue,col,overlap)
        for x in range(-343,318,12):
            if abs(x-80)>10 and abs(x+101)>12:
                add("Traço",x,y(x,14),4,.33,4,.03,"pearl",direcao(x)+90)
        for x in (-101,-210):
            target = fundo if x==-101 else (272 if cidade else 720)
            linha("Eixo de ligação",(x,y(x,14)),(x,target),13,3.83,.17,"shale")
        linha("Tabuleiro baixo",(80,y(80,0)),(80,y(80,14)),14,3.86,.14,"shale",1)

        # Altura progressiva, em caminhos desalinhados. Quarteirões estreitos a
        # norte e armazéns com cumeeiras longas, perpendiculares ao cais, a sul.
        blocks = ([(-341,-300),(-291,-221),(-200,-148),(-141,-116),(-84,-44),
                   (-37,14),(20,57),(114,157),(164,214),(223,297)]
                  if cidade else
                  [(-339,-303),(-299,-224),(-196,-116),(-86,-35),(-29,13),(19,46)])
        for j,(lo,hi) in enumerate(blocks):
            rows = [(24,42),(48,66),(74,94),(102,120)] if cidade else [(30,73),(80,109)]
            for k,(near,far) in enumerate(rows):
                if not cidade:
                    limit=740 if hi<-210 else 709
                    far=min(far,limit-max(y(hi),y(lo))-2)
                if not cidade and (far-near<14 or lo>=-29 and k>0):
                    continue
                if cidade and ((lo>100 and k>=2) or (lo>14 and k>=2)):
                    continue
                if cidade and lo>100 and k==1:
                    near+=3
                if cidade and k==0 and j==4:
                    near,far=33,46
                if cidade and lo>100 and k==0:
                    near,far=23,40
                if cidade and lo>100 and k==1:
                    far=62
                if cidade and k==3 and lo< -210:
                    continue
                step=(hi-lo)/round((hi-lo)/(rng.uniform(5.5,7.8) if cidade else 11))
                for n in range(round((hi-lo)/step)):
                    x=lo+(n+.5)*step
                    if k>0 and n==2 and j%2==0:
                        continue
                    offset = (near+far)/2 + rng.uniform(-1,1)
                    if cidade and k:
                        offset += 2.5*sin(x*.075+k)
                    angle=direcao(x)+rng.uniform(-1,1)
                    if cidade and k:
                        angle+=12*cos(x*.045+2*k)
                    pos=y(x,offset)
                    if (cidade and pos-(far-near)/2<296) or (not cidade and pos+(far-near)/2>limit):
                        continue
                    z=4
                    if k:
                        z+=((0,8,19,32)[k] + 2.8*sin(x*.033+k)) if cidade else 9
                        if x<-205:
                            z=4+.48*(z-4)
                        add("Socalco",x,pos,3.83,step+1.9,far-near+4,z-3.83,"sand",angle)
                    wall=rng.choice(("sky","pearl","pink","ivory","salmon","oat","mint","sand")
                                    if cidade else ("pearl","ivory","sand","biscuit"))
                    d=far-near-rng.uniform(.4,2.4)
                    casa(x,pos,z,step,d,rng.choice((11,13,16,19,21)) if cidade else rng.uniform(6,10),angle,wall)
        if cidade:
            # Quebra no casario da praça e plataforma dos antigos pilares.
            for x,w,depth in [(-104,35,16),(-244,53,13),(48,39,12)]:
                add("Largo",x,y(x,2),-4,w,depth,7.9,"pearl",direcao(x))
            for x in (47,59):
                add("Pilar antigo",x,y(x,5),3.9,2.8,2.8,11,"biscuit")
            for x in (-294,-144,-40,17,159):
                for i in range(47):
                    add("Escadaria",x,y(x,40+i*1.25),3.83,3.2,1.27,.17+i*.53,"pearl")
        else:
            for x in range(-330,40,9):
                if abs(x+101)>14 and abs(x+210)>10:
                    crown(x,y(x,24),3.82,rng.uniform(3.5,5))
            for x in (-260,-156,-60):
                add("Terreiro",x,y(x,2),-4,38,12,7.92,"pearl",direcao(x))
        # Pontões baixos desiguais, com embarcações paralelas à margem.
        for x in ((-311,-254,-183,-142,-89,-14) if cidade else (-325,-235,-174,-62,-5)):
            a=direcao(x)
            length=rng.choice((17,21,28))
            bar("Passadiço",(x,y(x,4),3.79),(x,y(x,-12),-.48),2.6,.47,"sand")
            add("Pontão",x,y(x,-13),-1.6,length,3.5,1.43,"bark",a)
            add("Rabelo",x,y(x,-18),-2.1,length*.88,4.2,2.2,"ink",a,shape="Cylinder")
            add("Cabina",x+4,y(x+4,-18),.05,5,3,1.6,"pearl",a)

        # A subida junta-se à rua alta no fim do tabuleiro. Sobre o vale a
        # estrada continua em viaduto para a rua da Baía passar por baixo.
        stop = 285 if cidade else 705
        start = 272 if cidade else 720
        route = [(-210,start,4),(-161,start,10),(-117,start+s*9,17),
                 (-83,start+s*9,23),(-28,start,32),(13,stop,39),(73,stop,48)]
        for a,b in zip(route,route[1:]):
            bar("Subida",(a[0],a[1],a[2]-.7),(b[0],b[1],b[2]-.7),14,1.4,"shale")
            for t in (0,.25,.5,.75):
                x,u,h=[v+t*(w-v) for v,w in zip(a,b)]
                if abs(x+101)>14 and h>6:
                    add("Talude",x,u,3.83,(b[0]-a[0])/4+1,19,h-5.7,"sand")
        for x in (-116,-86):
            add("Pilar",x,start+s*9,3.83,2,11,11 if x<-100 else 16,"garage")
        for x in (-164,-139,-67,-41,-13,15,44):
            h=max(5,(x+190)*.17)
            pos=start+s*26
            add("Socalco alto",x,pos,3.83,25,24,h-3.83,"biscuit")
            for k in (-1,0,1):
                casa(x+k*7.7,pos,h,7.6,17,rng.uniform(10,16),0,"pearl")
        # A zona alta nasce na escarpa, em vez de assentar numa placa isolada.
        add("Encontro",130,stop+s*14,3.83,114,42,43.89,"sand")
        add("Mirante",130,stop+s*14,47.72,114,42,.16,"biscuit")
        if cidade:
            for x,u,w,d,h in [(135,268,36,23,17),(114,275,9,10,26),(156,275,9,10,26)]:
                add("Sé",x,u,47.88,w,d,h,"pearl")
                add("Coroamento",x,u,47.88+h,w+.6,d+.6,2,"tile")
            for k in range(12):
                x,u=104+5*k,379-7.7*k
                h=7+k*3.4
                add("Escarpa",x,u,3.83,20,20,h-3.83,"leaf",30)
                add("Muralha",x-3,u,3.83,3,11,h+2,"biscuit",30)
                if k%3==0:
                    add("Torre",x-3,u,h+2,6,6,7,"biscuit",30)
            bar("Funicular",(98,382,5),(100,288,48),4,1,"ink")
            bar("Acesso à Ribeira Negra",(45,389,3.8),(36,380,3.8),8,.4,"shale")
            bar("Ribeira Negra",(36,380,3.3),(1,343,15),8,1.4,"shale")
            bar("Ribeira Negra",(1,343,15),(-35,309,27),8,1.4,"shale")
        else:
            # Serra do Pilar, corpo longitudinal com rotunda, e Jardim do Morro.
            for x,u,w,d,h in [(139,631,95,95,32),(153,666,117,129,47),(206,631,110,147,29),
                              (242,598,116,94,22),(277,598,114,127,13)]:
                rock(x,u,w,d,h,"sand",-24)
                rock(x,u,w-5,d-4,h+.65,"leaf",-24)
            add("Terreiro da Serra",158,658,46,101,64,2,"biscuit",-12)
            add("Mosteiro",162,657,48,75,25,12,"ivory",-12)
            add("Telhado",162,657,60,76,26,2,"tile",-12)
            add("Rotunda",122,665,48,30,30,19,"pearl",shape="Cylinder")
            add("Cúpula",122,665,60,31,31,15,"tile",shape="Sphere")
            for x,u in ((132,607),(141,605),(150,604)):
                casa(x,u,4,8.9,35,8,74,"ivory")
            rock(35,671,64,71,35,"sand")
            rock(35,671,61,68,36,"leaf")
            for i in range(20):
                crown(rng.uniform(17,52),rng.uniform(651,690),35,rng.uniform(4.5,8))
            bar("Acesso ao Morro",(23,612,3.8),(28,622,3.8),8,.4,"shale")
            bar("Rua do Morro",(28,622,3.4),(62,694,43),8,1.2,"shale")
            for k in range(1,8):
                x,u=26+4.6*k,621+9.4*k
                add("Apoio",x,u,3.83,7,10,k*4.5-2,"sand",-24)

