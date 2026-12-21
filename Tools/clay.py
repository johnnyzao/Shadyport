"""Barro mate. Cosmetic instances in metres, independent of collision and spawn logic."""
from collections import defaultdict
from math import sin, cos, radians, pi
from random import Random

PALETTE = {
    "ivory":"FFF1DC", "pearl":"FFE4BC", "pink":"FFD2BC", "sky":"BCDDEE",
    "sand":"E6B58B", "biscuit":"E3CAA9", "shale":"77788B", "wave":"36ACBE",
    "ink":"243D59", "glass":"3B668A", "azul":"386FAE", "blue":"5A91CC",
    "mint":"60C4AC", "petrol":"236471", "salmon":"F47C61", "tile":"D36549",
    "shade":"A04A3D", "rose":"EA484C", "terracotta":"CB704C", "leaf":"548659",
    "lime":"93B456", "pine":"326764", "cloud":"FFF9F2", "hill":"9286AC",
    "far":"A5AED0", "bark":"805449", "oat":"EDCE92", "garage":"58738A",
}
# Only display surfaces change. All solid boxes retain the original UE collision.
REPLACE={"Baía":"wave","Baixa":"shale","Cais":"biscuit","Passeio":"biscuit",
    "Câmbio":"ivory","Parede lateral":"azul","Pilar":"pearl","Patamar":"biscuit",
    "Escada":"biscuit","Largo":"biscuit","Quarteirão":"ivory","Cornija":"pearl",
    "Telhado":"tile","Telheiro":"tile","Relógio":"ivory","Coroamento":"azul",
    "Mercado do peixe":"ivory","Alpendre do mercado":"tile","Porta do mercado":"petrol",
    "Mercado / painel":"azul","Balcão":"petrol","Torre do porto":"ivory",
    "Ferry":"petrol","Convés":"biscuit","Cabine":"ivory","Ponte de comando":"glass",
    "Chaminé":"salmon","Oficina":"ivory","Cobertura":"garage","Pavimento":"garage",
    "Garagem":"garage","Pista":"ink","Pórtico":"petrol","Rodapé":"azul",
    "Coluna":"ink","Viga":"petrol","Teto nervurado":"petrol",
    "Armário":"petrol","Base da placa":"petrol","Suporte":"biscuit","Friso":"pearl",
    "Linha da avenida":"ivory","Indicação da marginal":"azul","Indicação da garagem":"azul",
    "Letreiro do câmbio":"azul","Moldura da caixa":"mint","Caixilho":"ink",
    "Toldo":"salmon","Toldo do mercado":"salmon","Candeeiro":"petrol"}
SKIP={"Vãos","Varandas","Ombreira","Pilastra"}
def batches(parts):
    groups=defaultdict(list)
    rng=Random(1706)
    def put(shape,c,x,y,z,w,d,h,yaw=0,pitch=0,roll=0,limit=110):
        groups[shape,c,limit].append((x,y,z,w,d,h,yaw,pitch,roll))
    def ball(c,*args,**kwargs): put("Pebble",c,*args,**kwargs)
    def soft(c,*args,**kwargs): put("Bevel",c,*args,**kwargs)
    def lip(c,*args,**kwargs): put("Lip",c,*args,**kwargs)
    def rod(c,*args,**kwargs): put("Reed",c,*args,**kwargs)
    def cube(c,*args,**kwargs): put("Box",c,*args,**kwargs)

    # A local facade frame keeps trim, balconies and awnings aligned on all four sides.
    def facade(x,y,angle,length,height,seed):
        a,b=round(cos(radians(angle))),round(sin(radians(angle)))
        def panel(c,u,v,z,w,d,h,kind="Lip",roll=0,pitch=0,limit=110):
            put(kind,c,x+a*v-b*u,y+b*v+a*u,z,d,w,h,angle,pitch,roll,limit)
        count=max(3,round(length/3.75))
        step=length/count
        levels=max(2,round((height-3.7)/3.2))
        storey=(height-3.65)/levels
        for k in range(0,count,3):
            n=min(3,count-k)
            middle=(k+n/2)*step-length/2
            wall=("ivory","pearl","ivory","pink","sky","ivory","ivory","oat")[(seed+k//3)%8]
            trim=("azul","petrol","azul","salmon")[(seed+k//3)%4]
            width=n*step
            panel(wall,middle,.026,height/2,width,.074,height,"Box",limit=230)
            panel(trim,middle,.092,.52,width-.03,.115,.9,limit=180)
            panel("ivory",middle,.13,3.54,width,.25,.19,limit=180)
            panel("sand",middle-width/2+.1,.12,height/2,.22,.21,height)
            top=.36+(seed+k//3)%3*.61
            panel(wall,middle,-.14,height+.36+top/2,width,.5,top,limit=230)
            panel("tile",middle,.04,height+.44+top,width+.07,.99,.34,limit=230)
            for i in range(0,n*5):
                panel("tile",middle-width/2+(i+.5)*width/(n*5),.44,height+.51+top,.58,.55,.31,"Pebble",limit=70)
            for i in range(n):
                u=middle+(i+.5-n/2)*step
                if i==0:
                    panel("biscuit",u,.147,1.59,1.93,.18,2.93)
                    panel(trim,u,.26,1.48,1.57,.14,2.74)
                    panel("glass",u,.34,2.18,1.21,.09,.8)
                    panel("pearl",u-.46,.36,1.2,.135,.1,.135,"Pebble",limit=40)
                    panel("ivory",u,.33,.2,1.88,.53,.17)
                else:
                    panel("petrol",u,.155,1.74,2.53,.22,2.23)
                    panel("glass",u,.274,1.77,2.23,.035,1.93,"Box")
                    panel("ivory",u,.31,1.7,.1,.06,2.16,"Box",limit=65)
                    panel("ivory",u,.335,.65,2.82,.5,.18)
                    if (seed+k)%3:
                        for stripe in range(5):
                            c="ivory" if stripe%2 else ("salmon" if seed%2 else trim)
                            t=u+(stripe-2)*.596
                            panel(c,t,.67,2.99,.61,1.27,.14,pitch=-18,limit=90)
                            panel(c,t,1.24,2.71,.61,.16,.32,"Soap",limit=70)
                for j in range(levels):
                    z=3.65+(j+.48)*storey
                    panel("biscuit",u,.116,z,1.93,.15,2.12)
                    panel("glass",u,.21,z,1.54,.088,1.8,"Box")
                    panel("ivory",u,.273,z,.092,.045,1.85,"Box",limit=85)
                    panel("ivory",u,.274,z+.26,1.62,.052,.095,"Box",limit=85)
                    panel("ivory",u,.26,z-1.045,2.06,.43,.18)
                    if i==1 and j==0:
                        panel("ivory",u,.51,z-1.05,2.75,1.18,.25)
                        panel("ink",u,1.05,z-.17,2.61,.095,.105,limit=90)
                        for m in range(-4,5):
                            panel("petrol",u+.306*m,1.05,z-.59,.061,.061,.9,"Box",limit=55)
                        for side in (-1,1):
                            panel("petrol",u+side*1.24,.64,z-.17,.079,.88,.094,limit=75)
                        panel("terracotta",u+.56,1.11,z-.42,.68,.44,.49,"Soap",limit=70)
                        for m in (-1,0,1):
                            panel("leaf",u+.56+.22*m,1.12,z-.16,.44,.49,.42,"Pebble",limit=62)
                            panel("rose",u+.56+.21*m,1.21,z+.035+.095*(m==0),.24,.22,.25,"Pebble",limit=55)
                    elif j==0 or (i+j+seed)%3==0:
                        for side in (-1,1):
                            panel(trim,u+side*1.135,.19,z,.51,.17,1.91,limit=90)
            if n>1 and seed%2==0:
                u=middle-width/2+step
                panel("ivory",u,.15,1.89,1.31,.11,1.31,limit=65)
                for m in range(8):
                    ang=m*pi/4
                    panel("azul",u+.296*sin(ang),.233,1.89+.296*cos(ang),.156,.042,.37,"Pebble",roll=m*45,limit=47)
                panel("blue",u,.238,1.89,.23,.055,.23,"Pebble",limit=47)

    for index,t in enumerate(i for i in parts if i.label=="Quarteirão"):
        for side in (1,-1):
            facade(t.x+side*t.dx/2,t.y,0 if side>0 else 180,t.dy,t.dz,index*3+side)
            facade(t.x,t.y+side*t.dy/2,90*side,t.dx,t.dz,index+side*2)
        for k in range(5):
            x=t.x+(k-2)*t.dx/5
            z=t.dz+1.6
            soft("tile",x,t.y,z,t.dx/5+.4,t.dy-.3,1.55,limit=260)
            soft("ivory",x+1,t.y+2,z+1,1.17,1.3,2.63,limit=230)
            soft("shade",x+1,t.y+2,z+2.35,1.53,1.7,.35,limit=230)
    # Low, rounded kerbs and warm stone paving along the driving line.
    for t in (b for b in parts if b.label=="Passeio"):
        for side in (-1,1):
            for i in range(round(t.dx/1.5)):
                lip("pearl",t.x-t.dx/2+.76+i*1.5,t.y+side*(t.dy/2-.14),.116,1.48,.3,.1,limit=47)
            for i in range(round(t.dy/1.5)):
                lip("pearl",t.x+side*(t.dx/2-.14),t.y-t.dy/2+.76+i*1.5,.116,.3,1.48,.1,limit=47)

    # Scalloped canopy and terracotta gable. The fish motif reads from the exchange.
    for s in (-1,1):
        for j in range(5):
            y=s*(.84+j*1.72)
            put("Soap","salmon" if j%2 else "ivory",52.45,y,2.77,.25,1.77,.55)
            lip("pearl",53.64,s*(j+1)*1.71,1.53,.37,.22,3.04)
        for j in range(9):
            x=57+j*6
            for dx in (-2,-1,0,1,2):
                put("Soap","salmon" if dx%2 else "ivory",x+dx,s*10.4,2.86,1.015,.24,.47)
            soft("pearl",x-2.85,s*9.68,1.52,.38,.38,3)
            for dx in (-1.78,0,1.78):
                lip("sand",x+dx,s*9.41,1.17,1.6,.6,.18,limit=55)
                for k in range(-2,3):
                    ball(("salmon","sky","mint")[(j+int(dx))%3],x+dx+k*.27,s*9.48,1.31,.24,.47,.21,limit=39)
            lip("azul",x,s*9.04,4.41,5.61,.14,1.59)
            for dx in range(-2,3):
                lip("sky",x+dx,s*9.14,4.44,.78,.08,1.26)
        soft("tile",80,s*5.48,7.77,55,11.79,.43,roll=s*14,limit=230)
        for k in range(16):
            lip("ivory",53.57,s*(k+.5)*.62,6.48+(4.82-.292*k)*.25,.49,.65,(4.82-.292*k)*.5,limit=230)
        soft("shade",53.22,s*5.39,7.91,.54,11.64,.35,roll=s*14,limit=230)
        for j in range(20):
            ball("tile",53.11,s*(j+.5)*.54,9.33-(j+.5)*.135,.66,.58,.41,limit=140)
    ball("azul",53.185,-.47,7.14,.28,3.6,1.74,limit=200)
    for s in (-1,1):
        ball("azul",53.17,1.52,7.13+s*.35,.27,1.47,.65,roll=-s*38,limit=200)
    ball("ivory",53.02,-1.47,7.33,.12,.33,.41)
    ball("ink",52.96,-1.51,7.35,.098,.2,.26)
    for y in (-7.52,7.52):
        soft("pearl",53.58,y,4.67,.43,1.28,1.21)
        lip("glass",53.31,y,4.68,.17,1.02,.92)
        lip("ivory",53.21,y,4.67,.096,.065,.91)
    # The clock tower and canopied exchange.
    for i in range(4):
        yaw=90*i
        nx,ny=cos(radians(yaw)),sin(radians(yaw))
        def front(c,u,v,z,w,h,kind="Lip",roll=0):
            put(kind,c,-10+nx*v-ny*u,9+ny*v+nx*u,z,.17,w,h,yaw,0,roll,210)
        front("azul",0,2.63,18.42,4.5,4.5,"Pebble")
        front("ivory",0,2.72,18.42,3.96,3.96,"Pebble")
        for j in range(12):
            q=pi*j/6
            front("tile",1.68*sin(q),2.83,18.42+1.68*cos(q),.13,.29,"Lip",30*j)
        front("ink",-.51,2.89,18.76,.18,1.45,"Lip",-55)
        front("ink",.4,2.92,18.94,.18,1.51,"Lip",37)
        front("tile",0,3.03,18.42,.37,.37,"Pebble")
        for u in (-1.4,0,1.4):
            front("azul",u,2.52,12.6,1.12,3.11,"Soap")
            front("glass",u,2.64,12.52,.82,2.6,"Soap")
    for z in (8,15.4,21.33,23.5):
        soft("pearl",-10,9,z,5.9,5.9,.37,limit=245)
    ball("tile",-10,9,23.63,5.36,5.36,5.87,limit=280)
    rod("petrol",-10,9,26.8,.18,.18,2.86,limit=305)
    soft("salmon",-10,10.43,27.56,.18,2.9,1.23,limit=285)
    for j in range(50):
        ball("tile",-17.08,-12.25+j*.5,7.37,.78,.54,.43,limit=165)
    for s in (-1,1):
        for x in (-15,7):
            soft("ivory",x,s*6,6.64,1.34,1.34,.66)
            soft("azul",x,s*6,2.52,1,1,1)
        for i in range(6):
            x=-13+i*3.65
            lip("pearl",x,s*11.18,5.58,3.53,.44,.28)
            for u in (-.87,.87):
                lip("ivory",x+u,s*11.41,4.16,.104,.12,2.4)

    # A distant coast rather than a flat horizon. Never placed on the playable land.
    for i in range(24):
        a=2*pi*i/24
        x,y=422*cos(a),422*sin(a)
        ball("far",x,y,-20,rng.uniform(193,307),rng.uniform(193,301),rng.uniform(120,186),limit=0)
        ball("hill",x*.84,y*.84,-24,160,169,rng.uniform(97,156),limit=0)
        for j in range(12):
            dx,dy=rng.uniform(-50,50),rng.uniform(-48,48)
            height=max(1,21-(dx*dx+dy*dy)/200)+rng.uniform(-3,6)
            px,py=x*.74+dx,y*.74+dy
            ball("pine" if j%2 else "leaf",px,py,height-23,42,39,45,limit=0)
            if j%3:
                lip("ivory",px,py,height-3.5,9,10,10,limit=0)
                for slot in (-2.2,0,2.2):
                    cube("azul",px-4.51,py+slot,height-.31,.23,1.16,1.74,limit=0)
                soft("tile",px,py,height+1.5,10,11,2.4,limit=0)
        if i%2==0:
            z=rng.uniform(37,76)
            for t,h in ((-21,15),(-8,24),(5,32),(20,18)):
                ball("cloud",x*.69-sin(a)*t,y*.69+cos(a)*t,z+h*.38,28,30,h,limit=0)
    # Shoreline, white cabin, funnel bands, lifebelts and railings.
    for s in (-1,1):
        for j in range(20):
            y=(j+1)*s*2.85
            if abs(y)<16:
                rod("pearl",163.24,y,.63,.17,.17,1.08)
                soft("ivory",163.24,y,1.16,.22,2.94,.18)
            rod("ivory",158.82,y,1.04,.47,.47,1.43)
            rod("petrol",158.82,y,1.63,.52,.52,.19)
            for i in range(4):
                ball("sky",rng.uniform(164,255),y*1.6,-1.7,rng.uniform(.36,1.1),rng.uniform(2,7),.12,limit=185)
        soft("ivory",172,s*10.25,1.32,4.95,5.08,2.61,limit=200)
        for j in range(3):
            put("Soap","ink",169.48,s*(8.56+j*1.67),1.69,.13,1.12,1.02,limit=160)
        for j in range(5):
            y=s*(.72+j*1.65)
            put("Soap","glass",170.4,y,5.4,.15,1.18,.98,limit=200)
        soft("salmon",173,s*5,6.42,2.38,2.38,3.8,limit=230)
        soft("ink",173,s*5,8.35,2.54,2.54,.46,limit=230)
        for j in range(3):
            soft("tile",153,s*48,4.6+j*5.15,4.18,4.18,2.3,limit=280)
        soft("petrol",153,s*48,16.81,5.7,5.7,.67,limit=290)
        ball("tile",153,s*48,19.1,5.77,5.77,4.4,limit=300)
    soft("ivory",171.93,0,4.06,5.57,22,.58,limit=240)
    soft("ivory",172.17,0,5.34,3.43,17.92,2.19,limit=240)
    soft("petrol",172,0,6.48,4.4,18.75,.31,limit=240)
    rod("ivory",171.34,0,8.55,.23,.23,5.5,limit=240)
    soft("ivory",171.34,0,9.35,.24,4.07,.23,limit=240)
    soft("salmon",171.34,1.32,10.56,.19,2.63,1.16,limit=240)
    # Lollipop-shaped umbrella pines and street lanterns on existing pavements.
    for t in (b for b in parts if b.label=="Candeeiro"):
        rod("petrol",t.x,t.y,3,.32,.32,6)
        rod("petrol",t.x,t.y,.48,.56,.56,.96)
        soft("petrol",t.x,t.y,6.67,1.24,.85,.27)
        ball("pearl",t.x,t.y,6.04,1.04,.76,.83)
    for s in (-1,1):
        for x,y in ((48,20.78),(67,20.78),(94,20.78),(101.24,36),(25.93,29.83),(-15,29.83),
                    (-36.6,28),(-83.48,44),(-83.48,65),(-88,130),(43,60),(115,56),(150,35),(150,53)):
            y*=s
            rod("terracotta",x,y,.58,1.28,1.28,.96)
            rod("tile",x,y,1.07,1.46,1.46,.24)
            rod("bark",x,y,2.38,.35,.35,3.51)
            for ox,oy,z,r,c in ((0,0,4.08,3.47,"pine"),(1,.17,4.49,2.74,"leaf"),
                                (-.81,-.32,4.52,2.86,"leaf"),(-.32,.2,5.41,2.43,"lime")):
                ball(c,x+ox,y+oy,z,r,r*.91,r*.81,limit=175)
        # Workshop portals, tool lockers, team stripe and hanging lights.
        color="salmon" if s>0 else "mint"
        for j in range(-4,5):
            lip("pearl",-114.44,s*115+j*2.69,5.96,.97,2.66,.61)
            soft(color,-114.42,s*115+j*2.69,5.56,1,2.58,.33)
        for t in (-1,1):
            for x in (-142,-136,-130,-124,-118):
                soft("pearl",x,115*s+11.64*t,3.88,4.99,.27,3.37)
                soft("glass",x,115*s+11.45*t,3.87,4.42,.18,2.86)
                for i in range(-1,2):
                    lip("ivory",x+i*1.18,115*s+11.32*t,3.88,.085,.12,2.91)
                lip("ivory",x,115*s+11.29*t,4.11,4.55,.11,.11)
            for x in (-136,-126,-117):
                rod("ink",x,s*115+t*4.8,5.47,.065,.065,1.14)
                ball(color,x,s*115+t*4.8,4.94,1.18,1.18,.62)
                ball("cloud",x,s*115+t*4.8,4.75,.83,.83,.39)
    return groups
