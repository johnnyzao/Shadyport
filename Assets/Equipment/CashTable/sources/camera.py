# Resolves the concept camera. Output: camera.json
import numpy as np, json
P=np.array([[319,270],[1218,118],[1008,57],[193,172],[388,733],[1122,521],[295,618],[984,445]],float)
W=154;H=78;cx,cy=688,384
def R(a,e):
 f=np.array([np.cos(e)*np.cos(a),np.cos(e)*np.sin(a),np.sin(e)]);r=np.array([-np.sin(a),np.cos(a),0]);return r,np.cross(f,r),f
def proj(q):
 a,e,d,F,ox,oy,D,i,j=q
 X=np.array([[0,0,H],[W,0,H],[W,D,H],[0,D,H],[i,j,0],[W-i,j,0],[i,D-j,0],[W-i,D-j,0]])-[W/2,D/2,H/2]
 r,u,f=R(a,e);z=d-X@f
 return np.c_[cx+ox+F*(X@r)/z,cy+oy-F*(X@u)/z]
res=lambda q:np.r_[(proj(q)-P).ravel(),(q[4]/40),(q[5]/40)]
def lm(q):
 l=1.;v=res(q)
 for _ in range(400):
  J=np.array([(res(q+np.eye(9)[k]*1e-4*max(1,abs(q[k])))-v)/(1e-4*max(1,abs(q[k]))) for k in range(9)]).T
  A=J.T@J;s=np.linalg.solve(A+l*np.diag(np.diag(A)+1e-9),-J.T@v);w=res(q+s)
  if w@w<v@v:q=q+s;v=w;l*=.4
  else:l*=3
  if l>1e14:break
 return v@v,q
b=min((lm(np.array([a,.4,d,1600,0,0,55,7,6.])) for a in (-1.2,-2,-1.6) for d in (300,420)),key=lambda t:t[0])
k='a e d F ox oy D i j'.split();out=dict(zip(k,map(float,b[1])));print({x:round(y,3) for x,y in out.items()});print((proj(b[1])-P).round(1).tolist())
json.dump(out,open('camera.json','w'))
