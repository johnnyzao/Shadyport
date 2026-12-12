"""GT studies. Append model-specific details to the original glTF mesh, preserving materials."""
from math import sin,cos,pi
import struct
# length, width, body height, sill, rear and front axle, tyre radius (cm)
fleet_spec={
    'Faisca':(461,197,116,16,-.325,.309,33),'Vertice':(472,202,119,14,-.307,.306,34),
    'Cabra-Montez':(442,192,191,34,-.303,.304,43),'Estiva':(555,207,184,29,-.320,.320,40),
    'Linha-de-Agua':(487,188,144,19,-.303,.318,34),'Alisio':(499,201,170,25,-.303,.315,37),
    'Quebra-Mar':(522,202,183,26,-.308,.327,39)
}
def add_gt(name,doc,chunk):
    length,width,height,sill,rear,front,r=fleet_spec[name]
    parts={}
    paint=doc['materials'][0]['name']
    def block(mat,x,y,z,l,h,w,theta=0):
        pos,nor=parts.setdefault(mat,([],[]))
        a,b=cos(theta),sin(theta)
        for k in range(3):
            for side in (-1,1):
                for i,j in [(-1,-1),(1,-1),(1,1),(-1,-1),(1,1),(-1,1)]:
                    p=[0,0,0]
                    p[k]=side
                    p[(k+1)%3]=i*side
                    p[(k+2)%3]=j
                    u,v,t=[m*n*.5 for m,n in zip(p,(l,h,w))]
                    pos.append(((x+u*a-v*b)*.01,(y+u*b+v*a)*.01,(z+t)*.01))
                    nor.append([(side*a,side*b,0),(-side*b,side*a,0),(0,0,side)][k])
    L=length/2
    utility=name in ['Cabra-Montez','Estiva','Quebra-Mar']
    # Satin splitter, body-colour tips and central baffle.
    block('rubber',L-2,sill,0,12,3,width*(.71 if utility else .77))
    block('steel',L+3,sill+1,0,2,1.3,width*.31)
    for sign in (-1,1):
        block(paint,L-2,sill+2,sign*width*.33,13,2.4,width*.094)
        block('slate',-L+1,sill+1,sign*width*.26,9,3.8,width*.21)
        for i in range(3):
            block('rubber',-L+3,sill-1,sign*(6+i*7),14,6,1.5,.15)
        # Recessed centre hubs with a bright five spoke star.
        for axle in (rear,front):
            z=sign*(width/2+.24)
            for i in range(5):
                rad=2*pi*i/5+.28
                d=r*.32
                block('steel',length*axle+d*cos(rad),r+d*sin(rad),z,r*.52,1.55,1.32,rad+.085)
            block('rubber',length*axle,r,z,6,6,1.8,pi/4)
            block(paint,length*axle,r,z+sign*1.1,3.9,3.9,1,pi/4)
        start=length*rear+r+9
        end=length*front-r-9
        mid=(start+end)/2
        if utility:
            block('slate',mid,sill,sign*(width*.465),end-start,6,12)
            block('steel',mid,sill+2,sign*(width*.49),end-start-4,2,4)
        else:
            block('rubber',mid,sill+1,sign*width*.447,end-start,5,11)
            block(paint,mid,sill+3,sign*width*.472,end-start-3,2,2)
    if name in ['Faisca','Linha-de-Agua','Alisio']:
        tail={'Faisca':.695,'Linha-de-Agua':.655,'Alisio':.67}[name]*height
        for sign in (-1,1):
            block('slate',-L+27,tail+3,sign*width*.268,9,19,3,.18)
        block(paint,-L+25,tail+12,0,17,3,width*.782,-.105)
        block('slate',-L+17,tail+13,0,2,3,width*.782)
    if name=='Estiva':
        for s in (-1,1):
            block('slate',-length*.18,height*.718,s*width*.354,9,height*.38,7,-.14)
        block('slate',-length*.17,height*.905,0,9,7,width*.738)
    data=bytearray(chunk[8:])
    def acc(values):
        doc['bufferViews'].append(dict(buffer=0,byteOffset=len(data),byteLength=12*len(values),target=34962))
        for pt in values:data.extend(struct.pack('<fff',*pt))
        doc['accessors'].append(dict(bufferView=len(doc['bufferViews'])-1,componentType=5126,count=len(values),type='VEC3',
              min=list(map(min,zip(*values))),max=list(map(max,zip(*values)))))
        return len(doc['accessors'])-1
    for m,(pos,nor) in parts.items():
        doc['meshes'][0]['primitives'].append(dict(attributes=dict(POSITION=acc(pos),NORMAL=acc(nor)),material=next(i for i,v in enumerate(doc['materials']) if v['name']==m)))
    doc['buffers'][0]['byteLength']=len(data)
    return struct.pack('<I',len(data))+b'BIN\0'+data
