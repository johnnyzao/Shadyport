"""How the Auroch shell becomes the game car: parts, linings, cabin, wells and wheels."""
import sys; sys.path.insert(0,"../../Tools/Atelier")
import numpy as np; from fvc import read; from AurochConfig import PIVOTS,BAY; import Auroch as U; from AurochCabin import cabin; from extras import extras
NAMES=["Body","Front","Rear","Hood","Boot"]; PAIRED=("Front","Rear"); LINING="Bay242932"
SLOT=["paint","Bay121820","Bay27384C","Bay131920","BayECF6FF","ruby","window"]
def split(key,x):
    if key!="Bay27384C": return [(key,x)]
    rear=x[:,:,0].mean(1)<0; return [("Bay151A22",x[rear]),(key,x[~rear])]
def backed(centre): return centre[:,0]<200
def mapped(part,slot): return False
def inset(label,p):
    q=p.copy()
    if label=="Hood": q[:,2]-=2.4
    elif label=="Boot": q[:,0]+=3.8+3*np.clip((124-p[:,2])/6,0,1); q[:,2]-=1.6*np.clip((p[:,2]-114)/10,0,1)
    else: q[:,1]+=np.clip((118-p[:,2])*.27,1.8,9.)
    return q
def collar(fixed,shell):
    """Close the ring between the arch lip and the wheel well, so no daylight shows above the tyre."""
    rim=U.edges(shell)
    for h in U.AXLES:
        a,b=rim.transpose(1,0,2); m=(abs(a[:,0]-h)<56)&(abs(b[:,0]-h)<56)&(abs(a[:,1])>86)&(abs(b[:,1])>86)&(np.maximum(a[:,2],b[:,2])<90)&(np.minimum(a[:,2],b[:,2])>24)&(np.hypot(a[:,0]-h,a[:,2]-40)<56)&(np.hypot(b[:,0]-h,b[:,2]-40)<56)&((abs(a[:,0]-h)<52)|(a[:,2]<60)); a,b=a[m],b[m]
        def well(p): # nearest point of the well outline, at its outer edge
            q=p.copy(); d=p[:,[0,2]]-[h,40.]; r=np.linalg.norm(d,axis=1); up=p[:,2]>40
            q[:,0]=np.where(up,h+d[:,0]/r*44,h+np.sign(d[:,0])*44); q[:,2]=np.where(up,40+d[:,1]/r*44,np.maximum(p[:,2],28)); q[:,1]=np.sign(p[:,1])*92; return q
        w=U.strip(a,b,well(b),well(a)); r=w[:,::-1].copy(); r[:,:,3:6]*=-1; U.add(fixed,"Bay15181C",np.vstack([w,r]))
def finish(body,groups,shell,lod):
    old=read(f"../../Assets/Vehicles/Auroch/Plain/auroch{'LOD%d'%lod if lod else ''}.fvc"); items=[]
    for k,pv in PIVOTS.items():
        if k.startswith("Roda_"): body[k]={a:v.reshape(-1,3,8).astype(float)+np.r_[old[k][0],np.zeros(5)] for a,v in old[k][1]}
        items.append((k,pv,body[k]))
    bay=[(k,v,{}) for k,v in BAY.items()]; U.wells(items[0][2],lod,shell); collar(items[0][2],shell); U.compartments(bay[0][2],groups); cabin(items,bay,lod)
    return (("auroch",items),("aurochBay",bay))
