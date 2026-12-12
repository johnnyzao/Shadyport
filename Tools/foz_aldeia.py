"""Ilha do Meio. Edifícios, largo do cais e água, em metros do nível Foz."""
from math import atan2, cos, degrees, dist, hypot, radians, sin
from random import Random


# Travessia em duas quedas. O canal abre progressivamente ao chegar ao mar.
# x, y, cota do plano de água, largura da lâmina.
RIBEIRO = [
    (-596,616,24.60,6), (-601,616,24.42,10), (-608,616,23.98,9),
    (-611,616,23.65,8.5), (-613.5,616,22.94,8), (-615,616,20.80,8.2),
    (-616,616,18.75,8.6), (-617,616,17.92,10.6), (-620,616.5,17.20,11),
    (-625,617,16.05,10), (-632,617,14.85,10.3), (-637,617,13.85,11),
    (-640,617,13.53,11.2), (-642,617,12.58,11.1), (-643.3,617,10.28,11.5),
    (-644.2,617,6.45,12), (-645,617,1,13.1), (-645.6,617,-1.62,14.5),
]


def leito():
    """Esporão de rocha por baixo do ribeiro até à boca da queda."""
    rows=[]
    for x,y,z,w in RIBEIRO[:13]:
        r=w*.5
        rows.append([(x,y-r-3,-4),(x,y-r-1,z-.85),(x,y-r,z-.30),
                     (x,y+r,z-.30),(x,y+r+1,z-.85),(x,y+r+3,-4)])
    for a,b in zip(rows,rows[1:]):
        for j in range(len(a)-1):
            yield a[j],b[j],b[j+1]
            yield a[j],b[j+1],a[j+1]
    row=rows[-1]
    for a,b in zip(row,row[1:]):
        if a[2]>-4:
            yield a,(*a[:2],-4),b
        if b[2]>-4:
            yield (*a[:2],-4),(*b[:2],-4),b


def agua():
    """Faixas longitudinais com UVs em metros para o movimento sem texturas."""
    rows=[]
    u=0
    for i,(x,y,z,w) in enumerate(RIBEIRO):
        if i:
            u+=dist(RIBEIRO[i-1][:3],(x,y,z))
        row=[]
        for j in range(13):
            v=(j-6)/12
            ripple=.12*sin(2.4*j+.13*u)+.07*cos(j*4.77)
            row.append(((x+ripple,y+w*v,z+ripple),(v*14,u)))
        rows.append(row)
    for a,b in zip(rows,rows[1:]):
        for j in range(12):
            yield a[j],b[j],b[j+1]
            yield a[j],b[j+1],a[j+1]


def aldeia(add,bar,eixo,terrain):
    rng=Random(1701)

    def altura(x,y):
        for faces in terrain.values():
            for a,b,c in faces:
                if not min(a[1],b[1],c[1])<=y<=max(a[1],b[1],c[1]):
                    continue
                dx,dy=x-a[0],y-a[1]
                ax,ay=b[0]-a[0],b[1]-a[1]
                bx,by=c[0]-a[0],c[1]-a[1]
                det=ax*by-bx*ay
                if abs(det)<.001:
                    continue
                u,v=(dx*by-dy*bx)/det,(dy*ax-dx*ay)/det
                if min(u,v,1-u-v)>-.00001:
                    return a[2]+(b[2]-a[2])*u+(c[2]-a[2])*v
        return -1.7

    def arredondar(label,x,y,z,w,d,h,cor):
        add(label,x,y,z-h/2,w,d,h,cor,shape="Sphere")

    def disco(label,x,y,z,w,d,h,cor):
        add(label,x,y,z,w,d,h,cor,shape="Cylinder")

    def casa(y,offset,d,w,floors,wall,trim,delta):
        t=(y-554)/168
        x=eixo(t)[0]+offset
        angle=degrees(atan2(78-120*t,168))+delta
        a,b=cos(radians(angle)),sin(radians(angle))
        front=1 if offset<0 else -1
        def xy(u,v):
            return x+a*u-b*v,y+b*u+a*v
        def piece(label,u,v,z,dx,dy,h,color,pitch=0):
            add(label,*xy(u,v),z,dx,dy,h,color,yaw=angle,pitch=pitch)
        samples=[altura(*xy(u*d/2,v*w/2)) for u in (-1,0,1) for v in (-1,0,1)]
        assert min(samples)>0,(x,y,samples)
        z=max(6.10,max(samples)+.12)
        top=z+floors*3.35
        piece("Soco",0,0,min(samples)-.55,d+1.6,w+1.1,z-min(samples)+.55,"biscuit")
        piece("Casa da ilha",0,0,z,d,w,top-z,wall)
        piece("Friso",0,0,z+.02,d+.10,w+.10,.35,trim)
        # Beiral duplo, cumeeira e chaminé baixa. O corpo sobe sob a cobertura.
        for j in range(5):
            piece("Empena",0,0,top-.10+j*d*.037,d*(1-j*.19),w,d*.038+.1,wall)
        for side in (-1,1):
            piece("Telha",side*d*.25,0,top+d*.092-.12,d*.55+.46,w+.78,.34,
                  "tile" if floors==2 else "terracotta",-side*21)
        piece("Cumeeira",0,0,top+d*.19-.08,.49,w+.75,.32,"tile")
        piece("Chaminé",-1.3,2.4,top+.16,.85,.85,d*.19+1.22,"ivory")
        piece("Chapéu", -1.3,2.4,top+d*.19+1.38,1.08,1.08,.23,"tile")
        for side in (1,-1):
            for level in range(floors):
                for v in (-w*.30,0,w*.30):
                    if v==0 and not level and side==front:
                        piece("Porta",side*(d/2+.065),0,z+.04,.18,1.65,2.46,trim)
                        piece("Pala",side*(d/2+.63),0,z+2.55,1.5,2.9,.19,trim,-side*10)
                    else:
                        h=z+1.04+level*3.35
                        piece("Moldura",side*(d/2+.03),v,h-.12,.15,1.58,1.70,"ivory")
                        piece("Vão",side*(d/2+.13),v,h,.11,1.19,1.36,"glass")
                        piece("Peitoril",side*(d/2+.27),v,h-.16,.48,1.84,.17,trim)
        for side in (-1,1):
            for level in range(floors):
                for u in (-1.9,1.9):
                    piece("Vão lateral",u,side*(w/2+.045),z+1+level*3.35,1.14,.14,1.47,"glass")
        if abs(offset)<32:
            run=abs(offset)-d/2-7.35
            steps=max(1,round((z-5.95)/.24))
            for i in range(steps):
                u=front*(d/2+(i+.5)*run/steps)
                piece("Acesso",u,0,5.73,run/steps+.05,2.45,
                      .26+(z-6.02)*(1-i/steps),"pearl")
        return x,y,z

    # Aberturas entre os grupos mantêm vistas sobre a enseada e a escarpa.
    for lot in [
        (580,19,8,9,1,"pearl","azul",-5),(594,23,9,11,2,"sky","petrol",1),
        (609,21,8,10,2,"oat","azul",-3),(657,23,9,11,1,"salmon","petrol",5),
        (674,22,10,12,2,"ivory","azul",-3),(691,19,8,10,1,"mint","petrol",-7),
        (588,-24,9,12,2,"ivory","petrol",-2),(605,-22,9,10,1,"pink","azul",4),
        (622,-24,10,11,2,"oat","petrol",0),(651,-24,9,12,2,"sky","azul",5),
        (685,-23,10,12,1,"pearl","petrol",-4),
        (590,-43,9,11,1,"salmon","petrol",-5),(675,-43,10,12,2,"ivory","azul",7),
    ]:
        casa(*lot)

    # Largo, esplanada e o pequeno embarcadouro da encosta abrigada.
    add("Largo da Fonte",-504,633,4.2,25,29,1.8,"biscuit",yaw=6)
    add("Passeio do largo",-514,634,5.63,9,26,.42,"pearl",yaw=6)
    for x,y,cor in [(-506,623,"salmon"),(-498,625,"oat"),(-501,642,"azul")]:
        disco("Chapéu de sol",x,y,8.63,4.5,4.5,.32,cor)
        disco("Haste",x,y,6,.16,.16,2.65,"bark")
        disco("Mesa",x,y,6.8,1.9,1.9,.20,"pearl")
        for j in (-1,1):
            add("Banco",x+.2,y+1.45*j,6,1.6,.6,.51,"bark")
    for x,y in [(-510,646),(-504,616),(-497,647),(-516,666),(-510,683),(-528,578),
                (-542,573),(-571,656),(-576,643),(-563,698),(-570,601),(-553,634)]:
        z=altura(x,y)
        if z>0:
            disco("Tronco",x,y,z-.5,.54,.54,3.8,"bark")
            arredondar("Copa da aldeia",x,y,z+4.8,4.5,4.8,5.6,rng.choice(("pine","leaf","lime")))
    bar("Rampa do cais",(-493,634,5.75),(-473,634,-.6),4,.56,"sand")
    add("Cais da ilha",-467,634,-.87,14.5,4,.65,"bark")
    add("Cabeça do cais",-460,634,-.87,3.5,22,.65,"bark")
    for y in (625,643):
        disco("Estaca",-461,y,-3,.58,.58,4.1,"sand")
    for y,c in ((628,"sky"),(639,"salmon")):
        disco("Barca",-455,y,-1.97,3.5,8.8,1.32,c)
        add("Cabina",-455,y-.5,-.65,2.4,3.6,1.44,"ivory")
        disco("Mastro",-455,y+2,-.68,.14,.14,6.5,"bark")

    # A nascente fica no ponto mais alto. Dois patamares rochosos sustentam
    # a água até à arriba, com margem suficiente para a queda ficar visível.
    for x,y,z,w,d,h in [(-597,616,21.5,15,17,5),(-604,616,18.3,16,16,8),
                         (-620,616,11.2,16,16,8),(-630,617,9.3,19,15,8),
                         (-634,617,4.2,13,16,16)]:
        arredondar("Leito de rocha",x,y,z,w,d,h,"sand")
    disco("Nascente",-598,616,23.7,12.8,12,.8,"wave")
    for x,y,z,w in ((-606,616,23.2,7.4),(-615,616,17,7.8),(-623,616,14.5,8.1),
                    (-631,617,12.4,8.9),(-638,617,10.8,9.2)):
        for side in (-1,1):
            arredondar("Rochedo",x+rng.uniform(-2,2),y+side*w,z-2.7,
                       9,8,9.7,rng.choice(("sand","biscuit","terracotta")))
    for x,y,z,n in ((-618.2,616,17.70,10),(-646.6,617,-1.35,24)):
        for j in range(n):
            radius=rng.uniform(.8,2.2)
            arredondar("Espuma",x+rng.uniform(-1.3,1),y+(j/n-.5)*(12 if n==10 else 18),
                       z+rng.uniform(-.17,.30),radius*1.7,radius*1.4,radius*.72,"cloud")
    for x,y,w in [(-647,602,8),(-652,609,4),(-650,626,5),(-640,632,8)]:
        arredondar("Leixão",x,y,-1.15,w,w*1.1,w*.9,"terracotta")

