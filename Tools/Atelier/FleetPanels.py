"""Reusable panel clipping, shading and FVC2 writer. Vehicle coordinates live in each recipe."""
import numpy as np, struct, json
def split(mesh,regions,default=None):
    """Clip against ordered intersections of half spaces, retaining interpolated corner attributes."""
    width=mesh.shape[2]
    work=mesh.copy()
    result={}
    def area(t):
        return np.linalg.norm(np.cross(t[:,1,:3]-t[:,0,:3],t[:,2,:3]-t[:,0,:3]),axis=1)
    initial=area(work).sum()
    for index in range(len(regions(mesh))):
        if not len(work):break
        key,planes=regions(work)[index]
        d=np.stack(planes,axis=2)
        full=d.min(axis=(1,2))>=0
        empty=(d.max(1).min(1)<=0)&~full
        children=[[],[]]
        def fan(poly,group):
            for i in range(2,len(poly)):group.append([poly[0][:width],poly[i-1][:width],poly[i][:width]])
        for face,dist in zip(work[~(full|empty)],d[~(full|empty)]):
            poly=list(np.column_stack([face,dist]))
            outside=[]
            for col in range(width,width+len(planes)):
                keep=[];reject=[]
                for j,end in enumerate(poly):
                    start=poly[j-1]
                    a,b=start[col],end[col]
                    if a*b<0:
                        split=start+(end-start)*(a/(a-b))
                        keep.append(split);reject.append(split)
                    if b>=0:keep.append(end)
                    if b<=0:reject.append(end)
                if len(keep)<3:
                    poly=[]
                    break
                fan(reject,outside)
                poly=keep
            if len(poly)>=3:
                fan(poly,children[1])
                children[0].extend(outside)
            else:children[0].append(face)
        def join(mask,fragments):
            return np.concatenate([work[mask],np.asarray(fragments).reshape(-1,3,width)])
        if full.any() or children[1]:
            piece=join(full,children[1])
            result[key]=np.vstack([result[key],piece]) if key in result else piece
        work=join(empty,children[0])
    result[default]=np.vstack([result[default],work]) if default in result else work
    assert abs(sum(area(t).sum() for t in result.values())-initial)<1.e-3
    for key,t in result.items():
        t=t.copy()
        t[:,:,3:6]/=np.maximum(1.e-9,np.linalg.norm(t[:,:,3:6],axis=2,keepdims=True))
        t[:,:,6:8]=-1
        # A plane through a vertex can leave a zero-area fan triangle
        # after FVC float32 conversion. Remove these before welding.
        result[key]=t[area(t.astype('<f4'))>1.e-7]
    return result

def transfer_normals(points,faces,guide,original,length):
 """Recover smooth panel shading from the dense source, respecting creases."""
 from scipy.spatial import cKDTree
 with original.open('rb') as source:
  source.seek(12)
  doc=json.loads(source.read(struct.unpack('<II',source.read(8))[0]))
  source.read(8)
  start=source.tell()
  def attribute(name):
   index=doc['meshes'][0]['primitives'][0]['attributes'][name]
   acc=doc['accessors'][index]
   view=doc['bufferViews'][acc['bufferView']]
   source.seek(start+view.get('byteOffset',0))
   return np.frombuffer(source.read(view['byteLength']),'<f4').reshape(-1,3)[:,[2,0,1]]*[1,-1,1]
  pos=attribute('POSITION')*length
  fine=attribute('NORMAL')
 tree=cKDTree(pos)
 def unit(v):
  return v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1.e-10)
 # Mirroring glTF into Unreal changes the winding.
 a,b,c=points[faces].transpose(1,0,2)
 face=unit(np.cross(c-a,b-a))
 avg=guide[faces].sum(axis=1)
 face[(face*avg).sum(1)<0]*=-1
 corners=np.zeros((len(faces),3,3))
 # Only use samples facing this triangle. Near a crease the inward
 # probe chooses the correct side, without moving the seam itself.
 for start in range(0,len(faces),2048):
  sl=slice(start,start+2048)
  v=points[faces[sl]]
  inward=v.mean(1,keepdims=True)-v
  probe=v+unit(inward)*np.minimum(.6,np.linalg.norm(inward,axis=2,keepdims=True)*.16)
  dist,ids=tree.query(probe,k=48,workers=3)
  ns=fine[ids]
  align=(ns*face[sl,None,None,:]).sum(3)
  # Average the dominant normal cluster, not both sides of a pressed edge.
  w=np.maximum(0,(align-.45)/.55)**2*np.exp(-dist**2/2.)
  center=unit((ns*w[:,:,:,None]).sum(2))
  similarity=(ns*center[:,:,None]).sum(3)
  w*=np.clip((similarity-.82)/.16,.01,1.)**2
  result=unit((ns*w[:,:,:,None]).sum(2))
  fallback=w.sum(2)<.01
  result[fallback]=guide[faces[sl]][fallback]
  corners[sl]=result
 return corners
def quad(a,b,c,d):
 t=np.array([[a,b,c],[a,c,d],[c,b,a],[d,c,a]],float)
 v=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0])
 return np.concatenate([t,np.repeat((v/np.linalg.norm(v,axis=1)[:,None])[:,None,:],3,1),np.full((4,3,2),-1.)],2)
def skin(a,b,c,d,inside):
 """Unreal front faces wind clockwise. A closed volume needs no backfaces."""
 faces=quad(a,b,c,d)[:2].copy()
 inward=inside-faces[:,:,:3].mean(1)
 flip=(faces[:,0,3:6]*inward).sum(1)<0
 faces[flip]=faces[flip,::-1]
 faces[~flip,:,3:6]*=-1
 return faces
def box(x,y,z,l,b,h):
 corners=np.array([[x+i*l/2,y+k*b/2,z+j*h/2] for i in [-1,1] for k in [-1,1] for j in [-1,1]])
 return np.vstack([skin(*corners[q],np.array([x,y,z])) for q in [[0,1,3,2],[4,5,7,6],[0,2,6,4],[1,3,7,5],[0,1,5,4],[2,3,7,6]]])
def write(name,items):
 with open('Content/Shadyport/Fleet/'+name+'.fvc','wb') as out:
  def num(n):out.write(struct.pack('<I',n))
  def string(s):num(len(s));out.write(s.encode())
  out.write(b'FVC2');num(len(items))
  for label,origin,sections in items:
   print(label,sum(map(len,sections.values())))
   assert sections and len(sections)<=40
   string(label);out.write(struct.pack('<3f',*origin));num(len(sections))
   for key,t in sections.items():
    t=t.copy();t[:,:,:3]-=origin
    assert np.isfinite(t).all()
    string(key);num(len(t)*3);out.write(t.astype('<f4').tobytes())
