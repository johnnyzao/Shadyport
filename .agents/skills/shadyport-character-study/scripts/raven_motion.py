"""Read the two archived Fit12 tests. Report surface area ratios without modifying assets."""
from pathlib import Path
import struct
import numpy as np


def read(folder):
    with (folder / "skin_topology.txt").open() as stream:
        count = int(next(stream).split()[1])
        names = [next(stream).split()[0] for _ in range(count)]
    matrices = []
    with (folder / "skin.bin").open("rb") as stream:
        while header := stream.read(32):
            records = int(struct.unpack_from("<f", header, 28)[0])
            stream.seek(72 * records, 1)
            points = int(struct.unpack("<f", stream.read(4))[0])
            stream.seek(12 * points, 1)
            bones = int(struct.unpack("<f", stream.read(4))[0])
            if bones != count or bones != 89:
                raise ValueError("Expected the archived Fit12 skeleton")
            matrices.append(np.frombuffer(stream.read(48 * bones), "<f4").reshape(bones, 4, 3))
    if len(matrices) != 284:
        raise ValueError("Expected 284 frames including pre-roll and stop")
    return np.array(matrices, dtype=float), names


def report(label):
    print(label)
    poses, names = read(Path("output/raven-fit12-shoulders") / label)
    a=np.load('output/raven-garments/Raven.npz')
    v=a['p'][:56742];f=a['f'][a['mats']==0];w=a['w'][:len(v)];j=np.array([names.index(n) for n in a['n']])[a['j'][:len(v)]]
    x,y,z=v[f].mean(1).T;H=132.04
    for zone,sel in [('ax',(abs(abs(x)-.12144133483225845*H)<.02*H)&(abs(z-H)<.03*H)),('cap',(abs(x)>.14144133483225845*H)&(abs(x)<.20144133483225845*H)&(z>.97*H)&(z<1.06*H))]:
     idx,g=np.unique(f[sel],return_inverse=True);g=g.reshape(-1,3)
     def areas(t):
      aa,bb,cc=t[g].transpose(1,0,2);return np.linalg.norm(np.cross(bb-aa,cc-aa),axis=1)*.5
     orig=areas(v[idx]);p=np.c_[v[idx],np.ones(len(idx))]
     print(zone,len(orig))
     for action,start,end in [('walk',34,144),('run',161,264)]:
      ratios=[]
      for m in poses[start:end]:
       target=np.einsum('ni,nkij,nk->nj',p,m[j[idx]],w[idx])
       ratios.append(areas(target)/np.maximum(orig,1e-10))
      r=np.array(ratios);print(action,'p05,median,p95',np.percentile(r,[5,50,95]).round(3),'area<50%',round(100*(r<.5).mean(),2),'worst frame%',round(100*(r<.5).mean(1).max(),2),'peak frame',int(np.argmax((r<.5).mean(1))+start-24),'compressed on >50%',sum((r<.5).mean(0)>.5))


if __name__ == "__main__":
    for capture in ("base1", "front2"):
        report(capture)

