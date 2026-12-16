# Na raiz do FUGA: python <este ficheiro> <pasta da preview>. Requer fontTools.
import json,math,sys
from fontTools.ttLib import TTFont
from fontTools.pens.recordingPen import DecomposingRecordingPen
F=TTFont('Content/Slate/Fonts/ArchivoBlack.ttf');GS=F.getGlyphSet();CM=F.getBestCmap()
# contorno = [ponto inicial, [('L',p)|('Q',c,p)...]]  eixo y para baixo, topo das maiúsculas = 0
CAP=688
def glyph(ch):
    p=DecomposingRecordingPen(GS);GS[CM[ord(ch)]].draw(p);out=[];cur=None
    fl=lambda q:(q[0],CAP-q[1])
    for op,a in p.value:
        if op=='moveTo':cur=[fl(a[0]),[]];out.append(cur);last=a[0]
        elif op=='lineTo':cur[1].append(('L',fl(a[0])));last=a[0]
        elif op=='qCurveTo':
            pts=list(a)
            for i in range(len(pts)-1):
                c=pts[i];e=pts[-1] if i==len(pts)-2 else ((c[0]+pts[i+1][0])/2,(c[1]+pts[i+1][1])/2)
                cur[1].append(('Q',fl(c),fl(e)))
    return out
def mapc(cs,f):return [[f(s),[(g[0],)+tuple(f(p) for p in g[1:]) for g in segs]] for s,segs in cs]
def closed(c):
    s,segs=c
    return c if segs[-1][-1]==s else [s,segs+[('L',s)]]
def subdiv(cs,n):
    out=[]
    for c in cs:
        s,segs=closed(c);cur=s;new=[]
        for g in segs:
            if g[0]=='L':
                e=g[1]
                for k in range(1,n+1):
                    a,b=(k-.5)/n,k/n;new.append(('Q',(cur[0]+(e[0]-cur[0])*a,cur[1]+(e[1]-cur[1])*a),(cur[0]+(e[0]-cur[0])*b,cur[1]+(e[1]-cur[1])*b)))
                cur=e
            else:
                q,e=g[1],g[2];m=lambda a,b:((a[0]+b[0])/2,(a[1]+b[1])/2);a=m(cur,q);b=m(q,e);mid=m(a,b)
                new+= [('Q',a,mid),('Q',b,e)];cur=e
        out.append([s,new])
    return out
def poly(pts):return [pts[0],[('L',p) for p in pts[1:]]]
def rect(x,y,x2,y2):return poly([(x,y),(x2,y),(x2,y2),(x,y2)])
def pts(c):return [c[0]]+[g[1] for g in c[1]]
def clip(P,n,d): # mantém n.p >= d
    out=[];s=lambda p:p[0]*n[0]+p[1]*n[1]-d
    for i in range(len(P)):
        a,b=P[i-1],P[i];sa,sb=s(a),s(b)
        if (sa>=0)!=(sb>=0):t=sa/(sa-sb);out.append((a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t))
        if sb>=0:out.append(b)
    return out
def ellipse(cx,cy,rx,ry,n=48):return [(cx+rx*math.cos(2*math.pi*i/n),cy+ry*math.sin(2*math.pi*i/n)) for i in range(n)]
def rot(cs,a,cx,cy,dx=0,dy=0):
    a=math.radians(a);c,s=math.cos(a),math.sin(a)
    return mapc(cs,lambda p:(cx+(p[0]-cx)*c-(p[1]-cy)*s+dx,cy+(p[0]-cx)*s+(p[1]-cy)*c+dy))
def move(cs,dx,dy=0,sx=1,sy=None):
    sy=sx if sy is None else sy
    return mapc(cs,lambda p:(p[0]*sx+dx,p[1]*sy+dy))
def d(cs):
    r=lambda v:('%.1f'%v).rstrip('0').rstrip('.') or '0'
    o=''
    for s,segs in cs:
        o+='M%s %s'%(r(s[0]),r(s[1]))
        for g in segs:o+=g[0]+' '.join('%s %s'%(r(p[0]),r(p[1])) for p in g[1:])
        o+='Z'
    return o
def box(cs):
    P=[p for s,segs in cs for p in [s]+[g[-1] for g in segs]]
    return min(p[0] for p in P),min(p[1] for p in P),max(p[0] for p in P),max(p[1] for p in P)
# aproximação ótica entre letras (distância entre caixas)
GAP={'SH':44,'HA':22,'AD':24,'DY':2,'YP':24,'PO':18,'OR':42,'RT':16,'FU':30,'UG':30,'GA':2}
def word(w,custom={},wide=1):
    """devolve lista por letra de [(papel, contornos)]"""
    out=[];x=0
    for i,ch in enumerate(w):
        parts=custom.get(ch) or [('ink',glyph(ch))]
        b=box(glyph(ch))
        if i:x+=GAP[w[i-1]+ch]
        out.append([(r,move(c,x-b[0]*wide,0,wide,1)) for r,c in parts]);x+=(b[2]-b[0])*wide
    return out,x
def tr(parts,**k):return [(r,move(c,k.get('dx',0),k.get('dy',0),k.get('s',1),k.get('sy'))) for r,c in parts]
flat=lambda L:[p for l in L for p in l]
def art(parts):
    b=box([c for r,cs in parts for c in cs]);parts=tr(parts,dx=-b[0],dy=-b[1])
    m={}
    for r,c in parts:m.setdefault(r,[]).extend(c)
    return {'w':round(b[2]-b[0],1),'h':round(b[3]-b[1],1),'p':[[r,d(c)] for r,c in m.items()]}
def family(custom={}):
    L,w=word('SHADYPORT',custom);a,wa=word('SHADY',custom);b,wb=word('PORT',custom);k=wa/wb
    st=flat(a)+tr(flat(b),dy=CAP+62,s=k)
    return dict(h=art(flat(L)),s=art(st),l=art(flat(a)),r=art(flat(b)))
out={}
fu,_=word('FUGA');f1,_=word('FU');g1,_=word('GA')
out['atual']=dict(h=art(flat(fu)),s=art(flat(fu)),l=art(flat(f1)),r=art(flat(g1)))
out['direto']=family()
# 2 · Olhar: o O é a cara, a ranhura mostra os dois olhos de lado
O=glyph('O')[:1];cx,cy=416,300
def slit():
    W,H,R=292,112,104;P=[]
    for qx,qy,a0 in((W-R,-H+R,-90),(W-R,H-R,0),(-W+R,H-R,90),(-W+R,-H+R,180)):
        for k in range(13):
            a=math.radians(a0+k*7.5);P.append((cx+qx+R*math.cos(a),cy+qy+R*math.sin(a)))
    return poly(P)
def eye(x,lid):
    P=ellipse(x,cy-18,112,88);t=math.radians(lid);n=(-math.sin(t),math.cos(t))
    P=clip(P,n,n[0]*x+n[1]*(cy-22))
    q=clip(ellipse(x+50,cy+2,38,42,32),n,n[0]*x+n[1]*(cy-22))
    return [poly(P),poly(q[::-1])]
face=rot([slit()]+eye(cx-132,9)+eye(cx+132,-9),-9,cx,cy)
out['olhar']=family({'O':[('ink',O+face[:1]),('eye',face[1:])]})
def diff(A,B):
    # A menos B, polígonos simples: guarda as arestas de A fora de B e as de B dentro de A, invertidas
    if area(A)<0:A=A[::-1]
    if area(B)<0:B=B[::-1]
    def ins(P,q):
        c=False
        for i in range(len(P)):
            a,b=P[i-1],P[i]
            if (a[1]>q[1])!=(b[1]>q[1]) and q[0]<(b[0]-a[0])*(q[1]-a[1])/(b[1]-a[1])+a[0]:c=not c
        return c
    def cut(P,Q):
        o=[]
        for i in range(len(P)):
            a,b=P[i-1],P[i];ts=[0,1]
            for j in range(len(Q)):
                u,v=Q[j-1],Q[j];D=(b[0]-a[0])*(v[1]-u[1])-(b[1]-a[1])*(v[0]-u[0])
                if abs(D)<1e-9:continue
                s=((u[0]-a[0])*(v[1]-u[1])-(u[1]-a[1])*(v[0]-u[0]))/D;w=((u[0]-a[0])*(b[1]-a[1])-(u[1]-a[1])*(b[0]-a[0]))/D
                if 0<s<1 and 0<=w<1:ts.append(s)
            ts.sort();pt=[(a[0]+(b[0]-a[0])*s,a[1]+(b[1]-a[1])*s) for s in ts];o+=list(zip(pt,pt[1:]))
        return o
    mid=lambda e:((e[0][0]+e[1][0])/2,(e[0][1]+e[1][1])/2)
    E=[e for e in cut(A,B) if not ins(B,mid(e))]+[(e[1],e[0]) for e in cut(B,A) if ins(A,mid(e))]
    out=[]
    while E:
        a,b=E.pop();L=[a,b]
        while math.dist(L[-1],L[0])>1e-4 and E:
            k=min(range(len(E)),key=lambda i:math.dist(E[i][0],L[-1]));L.append(E.pop(k)[1])
        out.append(L[:-1])
    return out
def area(P):return sum(P[i-1][0]*P[i][1]-P[i][0]*P[i-1][1] for i in range(len(P)))
# 3 · Penso: o Y, a quinta de nove letras, está partido e remendado
Y=[pts(c) for c in glyph('Y')][0];yc=(390,CAP-222)
def bar(a,half,w,cut=None):
    r=44;P=[]
    for qx,qy,a0 in((half-r,-w+r,-90),(half-r,w-r,0),(-half+r,w-r,90),(-half+r,-w+r,180)):
        for k in range(9):
            t=math.radians(a0+k*11.25);P.append((qx+r*math.cos(t),qy+r*math.sin(t)))
    parts=[P] if not cut else [clip(P,(1,0),cut),clip(P,(-1,0),cut)]
    cs=[poly(p) for p in parts]
    for sx in(-1,1):
        for u in(96,136):
            for v in(-18,18):cs.append(poly(ellipse(sx*u,v,8.5,8.5,16)[::-1]))
    return move(rot(cs,a,0,0),*yc)
A1,A2,HW,LEN=36,-50,52,196
def capsule(a,half,w):
    P=[]
    for qx,a0 in((half-w,-90),(-half+w,90)):
        for k in range(13):
            q=math.radians(a0+k*15);P.append((qx+w*math.cos(q),w*math.sin(q)))
    return pts(move(rot([poly(P)],a,0,0),*yc)[0])
Yp=[Y]
for a in(A1,A2):Yp=[q for P0 in Yp for q in diff(P0,capsule(a,LEN+20,HW+20))]
Yp=sorted([q for q in Yp if abs(area(q))/2>4000],key=lambda q:min(p[1] for p in q))
topo=Yp[0];pe=rot([poly(q) for q in Yp[1:]],-6,390,CAP,12,0)
out['penso']=family({'Y':[('ink',[poly(topo)]+pe),('tape',bar(A1,LEN,HW)+bar(A2,LEN,HW,HW+9))]})
# 4 · Cais: estêncil próprio, cortado numa chapa de contentor
def sten(ch,W,H=640,s=112,c=64,ci=30,g=26):
    m=W/2;mir=lambda P:[(W-x,y) for x,y in P][::-1];v=lambda P:[(x,H-y) for x,y in P][::-1]
    R=lambda a,b,e,f:[(a,b),(e,b),(e,f),(a,f)];l=m-g/2
    if ch=='S':
        T=(H-s)/2;q=66
        P=[(c,0),(W-c,0),(W,c),(W,s+q),(W-s,s+q),(W-s,s+ci),(W-s-ci,s),(s+ci,s),(s,s+ci),(s,T-ci),(s+ci,T),(W-c,T),(W,T+c),(W,H-c),(W-c,H),(c,H),(0,H-c),(0,H-s-q),(s,H-s-q),(s,H-s-ci),(s+ci,H-s),(W-s-ci,H-s),(W-s,H-s-ci),(W-s,T+s+ci),(W-s-ci,T+s),(c,T+s),(0,T+s-c),(0,c)]
        # corta só o topo e a base, a barra do meio fica inteira
        up=clip(P,(0,-1),-(T-1));lo=clip(P,(0,1),T+s+1);mid=clip(clip(P,(0,1),T-1),(0,-1),-(T+s+1))
        return [clip(up,(-1,0),-l),clip(up,(1,0),m+g/2),mid,clip(lo,(-1,0),-l),clip(lo,(1,0),m+g/2)]
    if ch=='H':return [R(0,0,s,H),R(W-s,0,W,H),R(s+g,H/2-s/2,W-s+1,H/2+s/2)]
    if ch=='A':
        L=[(c,0),(l,0),(l,s),(s+ci,s),(s,s+ci),(s,H),(0,H),(0,c)];b=R(s-1,352,l,352+92)
        return [L,mir(L),b,mir(b)]
    if ch=='O':
        L=[(c,0),(l,0),(l,s),(s+ci,s),(s,s+ci),(s,H-s-ci),(s+ci,H-s),(l,H-s),(l,H),(c,H),(0,H-c),(0,c)];return [L,mir(L)]
    if ch=='D':
        a=s+g;return [R(0,0,s,H),[(a,0),(W-c,0),(W,c),(W,H-c),(W-c,H),(a,H),(a,H-s),(W-s-ci,H-s),(W-s,H-s-ci),(W-s,s+ci),(W-s-ci,s),(a,s)]]
    if ch in'PR':
        a=s+g;B=384 if ch=='P' else 356
        o=[R(0,0,s,H),[(a,0),(W-c,0),(W,c),(W,B-c),(W-c,B),(a,B),(a,B-s),(W-s-ci,B-s),(W-s,B-s-ci),(W-s,s+ci),(W-s-ci,s),(a,s)]]
        if ch=='R':o.append([(a,B+g),(a+122,B+g),(W,H),(W-126,H)])
        return o
    if ch=='T':return [R(0,0,W,s),R(m-s/2,s+g,m+s/2,H)]
    if ch=='Y':
        T=206;L=[(0,0),(s,0),(s,T-ci),(s+ci,T),(l,T),(l,T+s),(c,T+s),(0,T+s-c)];return [L,mir(L),R(m-s/2,T+s+g,m+s/2,H)]
def area(P):return sum(P[i-1][0]*P[i][1]-P[i][0]*P[i-1][1] for i in range(len(P)))
def run(w,W,x=0,y=0,t=42):
    o=[]
    for ch in w:
        for P in sten(ch,W):
            if len(P)<3:continue
            if area(P)<0:P=P[::-1]
            o.append(poly([(px+x,py+y) for px,py in P]))
        x+=W+t
    return o,x-t
def panel(x0,y0,x1,y1,doors=True,left=True,right=True):
    k=26;z=[(x0+k,y0),(x1-k,y0),(x1,y0+k),(x1,y1-k),(x1-k,y1),(x0+k,y1),(x0,y1-k),(x0,y0+k)]
    if not left:z=[(x0,y0)]+z[1:5]+[(x0,y1)]
    if not right:z=[z[0],(x1,y0),(x1,y1)]+z[5:]
    return poly(z)
def ribs(x,y0,y1,n=3):return [rect(x+i*34,y0+64,x+i*34+14,y1-64) for i in range(n)]
P,M,Wc=92,150,322
def plate(rows):
    pass
hL,x1=run('SHADYPORT',Wc);H=640
out['cais']=dict(
 h=art([('plate',[panel(-M,-P,x1+M,H+P)]+ribs(-M+34,-P,H+P,2)+ribs(x1+M-34-48,-P,H+P,2)),('stencil',hL)]))
a,xa=run('SHADY',Wc);W2=(xa-3*42)/4;b,xb=run('PORT',W2,0,H+58)
out['cais']['s']=art([('plate',[panel(-M,-P,xa+M,2*H+58+P)]+ribs(-M+34,-P,2*H+58+P,2)+ribs(xa+M-82,-P,2*H+58+P,2)),('stencil',a+b)])
b1,xb1=run('PORT',W2)
out['cais']['l']=art([('plate',[panel(-M,-P,xa+30,H+P,right=False)]+ribs(-M+34,-P,H+P,2)),('stencil',a)])
out['cais']['r']=art([('plate',[panel(-30,-P,xb1+M,H+P,left=False)]+ribs(xb1+M-82,-P,H+P,2)),('stencil',b1)])
# 5 · Lacre: as letras crescem até à fratura e fecham um hexágono
def warp(w,flip,total,lo=.5):
    L,x=word(w);k=total/x;cs=subdiv([c for r,c0 in flat(L) for c in c0],4)
    def f(p):
        X=p[0]*k;u=X/total;u=1-u if flip else u;s=lo+(1-lo)*u
        return (X,CAP/2*1.5+(p[1]-CAP/2)*1.5*s)
    return mapc(cs,f)
T=3250;l=warp('SHADY',False,T);r=warp('PORT',True,T);Hh=CAP*1.5
def bolt(x,y0,y1,w=46):
    m=(y0+y1)/2;A=[(x+58,y0),(x-40,m+62),(x+40,m-62),(x-58,y1)]
    return poly([(A[0][0]+w/2,y0),(x-40+w*1.15,m-6),(x+40+w*.75,m-62-w*.5),(A[3][0],y1),(x+40-w*1.15,m+6),(x-40-w*.75,m+62+w*.5),(A[0][0]-w/2,y0)][:6])
g=176
out['lacre']=dict(h=art([('ink',l+move(r,T+g))]+[('crack',[bolt(T+g/2,-70,Hh+70)])]),l=art([('ink',l)]),r=art([('ink',r)]))
def chev(w,up,total,lo=.68):
    L,x=word(w);k=total/x;cs=subdiv([c for q,c0 in flat(L) for c in c0],4)
    def f(p):
        X=p[0]*k;u=1-abs(2*X/total-1);s=lo+(1-lo)*u;y=p[1]*1.25;h=CAP*1.25
        return (X,h-(h-y)*s) if up else (X,h+120+y*s)
    return mapc(cs,f)
W=3300;hh=CAP*1.25
crackh=[(-60,hh+92),(W*.53,hh+38),(W*.47,hh+82),(W+60,hh+28)]
out['lacre']['s']=art([('ink',chev('SHADY',True,W)+chev('PORT',False,W)),('crack',[poly([(x,y-18) for x,y in crackh]+[(x,y+18) for x,y in crackh[::-1]])])])
open(sys.argv[1]+'/marcas.js','w',encoding='utf8').write('const MARCAS='+json.dumps(out,separators=(',',':'))+'\n')
COR={'claro':dict(ink='#FFFFFF',eye='#FFC81A',tape='#FFC81A',plate='#FFC81A',stencil='#0C1726',crack='#FF6B3D'),
'escuro':dict(ink='#0C1726',eye='#0C1726',tape='#E8A800',plate='#0C1726',stencil='#FFFFFF',crack='#FF6B3D')}
def svg(a,c,pad=0):
    return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{-pad} {-pad} {a["w"]+2*pad:.1f} {a["h"]+2*pad:.1f}" width="{a["w"]+2*pad:.0f}" height="{a["h"]+2*pad:.0f}">'+''.join(f'<path fill="{c[r]}" fill-rule="{"nonzero" if r=="stencil" else "evenodd"}" d="{q}"/>' for r,q in a['p'])+'</svg>'
import os
os.makedirs(sys.argv[1]+'/svg',exist_ok=True)
for k,v in out.items():
    if k=='atual':continue
    for f,n in(('h','horizontal'),('s','empilhado')):
        for c,co in COR.items():open(f'{sys.argv[1]}/svg/{k}-{n}-{c}.svg','w').write(svg(v[f],co))
for k,v in out.items():
    if k=='atual':continue
    for f,n in(('h','horizontal'),('s','empilhado')):
        a=v[f];q=dict((r,x) for r,x in a['p']);W,H=a['w'],a['h'];hd=f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W:.0f}" height="{H:.0f}" fill="#000">'
        if 'stencil' in q:b=f'<mask id="m" maskUnits="userSpaceOnUse" x="0" y="0" width="{W}" height="{H}"><rect width="{W}" height="{H}" fill="#fff"/><path fill="#000" d="{q["stencil"]}"/></mask><path mask="url(#m)" fill-rule="evenodd" d="{q["plate"]}"/>'
        else:b=''.join(f'<path fill-rule="evenodd" d="{x}"/>' for x in q.values())
        open(f'{sys.argv[1]}/svg/{k}-{n}-uma-cor.svg','w').write(hd+b+'</svg>')
