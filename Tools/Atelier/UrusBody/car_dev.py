"""Distance from the modelled shell to the scan, worst spots by material."""
import numpy as np; from scipy.spatial import cKDTree
q=np.load("dense.npz")["p"]; t=cKDTree(q[::2]); s=np.load("car/shell0.npz"); P,f,l=s["p"],s["f"],s["lab"]; d,_=t.query(P); v=np.zeros(len(P),int)+9; v[f.ravel()]=np.repeat(l,3)
print("p50 %.2f p90 %.2f p99 %.2f max %.1f"%(*np.quantile(d,[.5,.9,.99]),d.max()))
o=np.argsort(-d); seen=[]
for i in o:
    if d[i]<1.6 or len(seen)>34: break
    if all(np.linalg.norm(P[i]-P[j])>5 for j in seen): seen.append(i); print(P[i].round(0).tolist(),"slot",v[i],"%.1f"%d[i],end=" | ")
print()
