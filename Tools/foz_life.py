"""Implantação da vida de rua. Coordenadas dos próprios volumes do estudo, em metros."""
from collections import defaultdict
from math import atan2, cos, degrees, dist, hypot, radians, sin
from random import Random
from foz_douro import margin
from foz_ring import stretches,axis

LOTS={"Lote","Casa da ilha","Casas da encosta","Fachada da Marina",
       "Apartamentos em semicírculo","Residências do jardim","Quarteirão",
       "Armazéns da península","Armazém","Armazém da Lota"}


def local(x,y,a):
    c,s=cos(radians(a)),sin(radians(a))
    return lambda u,v:(x+u*c-v*s,y+u*s+v*c)


def reach(name):
    if name in ("Telha","Barro"):
        return 0
    if name.startswith("Janela"):
        return 185
    if name in ("Poste","Led","Paragem"):
        return 235
    if name=="Correio":
        return 58
    if name=="Fumo":
        return 155
    return 125 if name.startswith(("Sinal","Porta")) else 195


class Ambience:
    def __init__(self):
        self.lots=[]
        self.models=defaultdict(list)
        self.lamps=[]
        self.rng=Random(19890615)

    def part(self,name,x,y,z,yaw=0,w=1,d=1,h=1):
        assert min(w,d,h)>0
        self.models[name].append((x,y,z,w,d,h,yaw,0,0))

    def fume(self,x,y,z):
        self.part("Fumo",x,y,z)

    def street(self,add,port,bearing):
        self.housing(add)
        self.gear(add,port,bearing)

    def housing(self,add):
        rng=self.rng
        put=self.part
        for n,(label,x,y,z,w,d,h,a) in enumerate(self.lots):
            xy=local(x,y,a)
            island=label=="Casa da ilha"
            douro=label=="Lote"
            bay=label=="Quarteirão"
            front=label=="Fachada da Marina"
            encosta=label=="Casas da encosta"
            warehouse=label.startswith("Armaz")
            large=bay or warehouse or front or label=="Residências do jardim"
            elevation=z+h
            if island:
                # A porta e a cantaria já pertencem à casa. As portadas acompanham o vão.
                face=1 if x<axis((y-554)/168)[0] else -1
                for s in (-1,1):
                    for k in range(round(h/3.35)):
                        for j in (-1,0,1):
                            if s==face and k==0 and j==0:
                                continue
                            v=d*j*.30
                            variety=(n+j+2*k+(s+1))%5
                            put("Janela"+str(variety),*xy(s*(w/2+.18),v),z+.93+3.35*k,a-s*90,.93,1,.84)
                put("Correio",*xy(face*(w/2+.1),1.29),z+1.15,a-face*90)
                if n%3==0:
                    self.fume(*xy(-1.3,2.4),elevation+w*.19+1.61)
                continue
            if douro:
                # Os dois planos de telha existentes passam a ter as empenas fechadas.
                put("Barro" if n%3 else "Telha",x,y,elevation-.14,a,w,d*.982,(w+.16)*.177)
                ridge=elevation+w*.18
                if n%3==1:
                    cx,cy=xy(-.08*w,d*.24)
                    put("Chamine",cx,cy,ridge-.22,a)
                    if n%15==1:
                        self.fume(cx,cy,ridge+1.68)
            elif encosta or label=="Apartamentos em semicírculo":
                ridge=rng.uniform(1.46,2.62)
                put("Telha" if n%3 else "Barro",x,y,elevation+(.52 if encosta else -.02),a,w+.26,d+.3,ridge)
                if n%2==0:
                    cx,cy=xy(-w*.1,.25*d)
                    put("Chamine",cx,cy,elevation+ridge*(.79 if encosta else .62)+.34,a)
                    if n%12==0:
                        self.fume(cx,cy,elevation+ridge*(.79 if encosta else .62)+2.24)
            elif large:
                # Subdivisão visual da cobertura. As ruas e os volumes da Baía mantêm-se.
                count=max(2,round(w/(13 if warehouse else 10)))
                rows=max(1,round(d/19))
                width=w/count
                bottom=elevation+(1.39 if bay else 1.28 if label=="Armazém" else 0 if label=="Armazém da Lota" else .53)
                for i in range(count):
                    for j in range(rows):
                        u=(i+.5)*width-w/2
                        v=(j+.5)*d/rows-d/2
                        cx,cy=xy(u,v)
                        step=rng.choice((.2,.36,.95,1.56,2.08))
                        add("Remate de casa",cx,cy,bottom-.15,width-.08,d/rows-.16,step+.16,
                            rng.choice(("pearl","ivory","sky","pink")),a)
                        ridge=min(2.85,width*rng.uniform(.15,.23))
                        put("Telha" if (n+i+j)%3 else "Barro",cx,cy,bottom+step,a,width*.974,d/rows*.988,ridge)
                        if (n+i+2*j)%3==0:
                            sx,sy=xy(u+.1*width,v-.17*d/rows)
                            put("Chamine",sx,sy,bottom+step+ridge*.73,a)
                            if (n+i+2*j)%12==0:
                                self.fume(sx,sy,bottom+step+ridge*.73+1.9)
            # Frente principal do casario. As casas isoladas e os grandes lotes
            # recebem fachadas nas quatro orientações, com portas viradas à rua.
            faces=[(0,d/2,a,w)]
            if douro:
                s=1 if y<495 else -1
                faces=[(0,s*d/2,a+(180 if s<0 else 0),w)]
                # Só os topos expostos dão para as escadas laterais e para o rio.
                for side in (-1,1):
                    tx,ty=xy(side*(w/2+1.4),0)
                    if not any(other=="Lote" and abs(ox-tx)<ow*.56 and
                               abs(oy-ty)<od*.46 and oz+oh>z+h*.58
                               for other,ox,oy,oz,ow,od,oh,_ in self.lots):
                        faces.append((side*w/2,0,a-side*90,d))
            else:
                faces+=[(0,-d/2,a+180,w),(w/2,0,a-90,d),(-w/2,0,a+90,d)]
            for f,(u,v,rot,span) in enumerate(faces):
                pos=local(*xy(u,v),rot)
                sections=max(1,round(span/(13 if warehouse else 10))) if large or span>17 else 1
                stride=span/sections
                floors=max(1,round(h/(5.2 if warehouse else 4.12 if bay else 3.48)))
                level=h/floors
                for j in range(sections):
                    middle=(j+.5)*stride-span/2
                    depth=.0
                    if bay or warehouse:
                        depth=rng.choice((.15,.28,.37))
                        add("Fachada",*pos(middle,depth/2),z+.04,stride-.16,depth,h-.05,
                            rng.choice(("ivory","pearl","mint","sky","oat","pink","salmon")),rot)
                    if large:
                        add("Rodapé",*pos(middle,depth+.045),z+.10,stride-.12,.14,.53,
                            ("petrol","azul","biscuit","shade")[(n+f+j)%4],rot)
                    columns=max(2,min(4,round(stride/(4.75 if bay or warehouse else 3.65))))
                    delta=stride/columns
                    entry=rng.randrange(columns)
                    door=(f<2 or bay) and (not douro or f==0)
                    for k in range(floors):
                        for i in range(columns):
                            mid=middle+(i+.5)*delta-stride/2
                            if not k and i==entry and door:
                                put("Porta"+str((n+f+j)%3),*pos(mid,depth+.02),z+.08,rot,1.26 if warehouse else 1)
                                if not warehouse and not f:
                                    put("Correio",*pos(mid+(-1.17 if i else 1.17),depth+.01),z+1.17,rot)
                                continue
                            variety=rng.choices(range(5),(17,39,12,17,15))[0]
                            if warehouse and k>0:
                                variety=1
                            put("Janela"+str(variety),*pos(mid,depth),z+k*level+level*.24,
                                rot,min(1.16,delta*.38),1,min(1.12,level*.29))
                        if k>0 and (front or (n+j+f+k)%5==0) and not warehouse and (not douro or f==0):
                            put("Varanda",*pos(middle,depth),z+k*level+.21,rot,min(1.7,stride*.20))
                    if (douro and z<5 and not f or front or bay) and f<2 and (j+n+f)%3!=0:
                        put("Toldo"+str((j+n)%3),*pos(middle,depth),z+2.86,rot,min(1.82,stride*.234))

    def gear(self,add,port,bearing):
        put=self.part
        def post(x,y,z,angle,cold=False,lit=True):
            put("Led" if cold else "Poste",x,y,z,angle)
            if lit:
                self.lamps.append((*local(x,y,angle)(0,1.87),z+6.05,cold))
        def via(point,angle,base,side,kind):
            # A frente +Y olha para a faixa de rodagem.
            rot=angle if side<0 else angle+180
            if kind=="poste":
                post(*point,base,rot)
            elif kind=="paragem":
                put("Paragem",*point,base,rot)
            else:
                put("Sinal"+str(kind),*point,base,angle+side*90)
        for flank in (1,2):
            s=1 if flank==1 else -1
            def coast(x,off,kind):
                a=degrees(atan2(margin(x+2,flank)-margin(x-2,flank),4))
                p=local(x,margin(x,flank)-s*14,a)(0,s*off)
                via(p,a,3.83,s,kind)
            for x in range(-331,276,36):
                if abs(x-80)>17 and x not in (-295,-187,-151,-79,29):
                    coast(x,7.85,"poste")
            for x in ((-278,-60,128) if flank==1 else (-280,-115,18)):
                coast(x,8.35,"paragem")
            for x,k in ((-328,2),(-219,1),(-113,1),(67,1),(152,2)):
                coast(x,7.13,k)
        put("Sinal0",146,23,0,90)
        put("Sinal0",146,-23,0,90)
        put("Sinal0",*port(177,195),4.01,bearing-90)
        for x,y,z in [(-101,246,3.83),(-101,311,3.83),(-101,348,3.83),
                      (-101,668,3.83),(-101,708,3.83),(-101,774,3.83)]:
            post(x+7.61,y,z,90)
        for x,y in [(-109,356),(-109,694),(-109,784)]:
            put("Sinal1",x,y,3.83,180)
        for z,lo,hi in ((4,415,578),(48,300,704)):
            for j,y in enumerate(range(lo,hi,40)):
                s=(-1)**j
                post(80+s*6.8,y,z,90*s,True)
        for span in (stretches(port)[0],stretches(port)[2]):
            for i in range(1,len(span)-1,4):
                p,q=span[i],span[i+1]
                a=degrees(atan2(q[1]-p[1],q[0]-p[0]))
                s=1 if i%8==1 else -1
                post(*local(*p[:2],a)(0,s*7.4),p[2],a+(180 if s>0 else 0),True)
        for j,t in enumerate((.05,.24,.391,.625,.78,.92)):
            x,y,_=axis(t)
            a=degrees(atan2(168,-78+120*t))
            s=1 if j%2==0 else -1
            via(local(x,y,a)(0,s*7.82),a,5.94,s,"poste")
        for t,s,kind in ((.17,-1,2),(.495,-1,"paragem"),(.865,1,1)):
            x,y,_=axis(t)
            a=degrees(atan2(168,-78+120*t))
            via(local(x,y,a)(0,s*(8.44 if kind=="paragem" else 7.83)),a,5.94,s,kind)
        for x in (-108,43,118):
            for y in (-186,-138,-66,57,126,180):
                post(x,y,0,-90 if x!=43 else 90,True)
        for x,y,s in ((-109,-77,1),(44,84,-1),(119,-84,1)):
            put("Paragem",x,y,.02,-90*s)
        for x,y,a in ((-94,26,180),(29,-26,0),(118,28,180),(-108,-24,0)):
            put("Sinal1",x,y,0,a)
        for j,x in enumerate((-205,-173,-132,-98,-64,-34,29,59,93,136)):
            y=87+max(0,2-abs(x+78)*.034)
            post(*port(x,y-6.64),4,bearing,True)
        for x in (-178,-49,100):
            put("Paragem",*port(x,79.8),3.99,bearing)
        for x,y,s in ((-24,94,0),(23,80,180),(-239,114,-90),(-8,66,90)):
            put("Sinal1",*port(x,y),4,bearing+s+90)
        for x,y in ((0,82),(-4.3,89.5),(4.3,89.5)):
            put("Sinal2",*port(x,y),4.47,bearing+degrees(atan2(y-87,x))-90)
        for x in range(-201,203,42):
            post(*port(x,295.8),3.97,bearing,True)
        for x in (-172,-131,-92,-49,-10,38,77):
            post(*port(x,121.6),4.01,bearing+180,False)
        for y in (111,149,191,233,271):
            post(*port(-230-(y-86)*.054+6.85,y),3.94,bearing+90,True)
        for j in (1,4,6,9):
            y=(j+.5)/11
            x0,y0=port(0,0)
            x=-115+(x0+115)*y
            v=830+(y0-830)*y
            s=(-1)**j
            post(*local(x,v,bearing)(7*s,0),4+6*sin(3.14159265*y),bearing+s*90,True)

