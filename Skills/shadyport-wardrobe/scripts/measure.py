"""Measure the local reference caches in centimetres. No geometry is exported."""
from pathlib import Path
import numpy as np

def measure(path):
    with np.load(path,allow_pickle=False) as data:
        p,tri,j,w,n=(data[k] for k in ("p","f","j","w","n"))
        if p.ndim!=2 or p.shape[1]!=3 or not np.isfinite(p).all() or tri.min()<0 or tri.max()>=len(p):
            raise ValueError(f"{path}: geometria invÃ¡lida")
        if w.shape!=j.shape or len(j)!=len(p) or not np.allclose(w.sum(1),1,atol=.01):
            raise ValueError(f"{path}: pesos invÃ¡lidos")
        head=p[(w*(j==list(n).index("head"))).sum(1)>.75]
        if len(head)==0: raise ValueError(f"{path}: sem cabeÃ§a")
        print(path.stem, "triÃ¢ngulos",len(tri),"altura cm",round(float(np.ptp(p[:,1])),2),
              "cabeÃ§a (largura, altura, profundidade) cm",np.ptp(head,axis=0).round(2).tolist())

if __name__=="__main__":
    root = next((base for base in (*Path(__file__).resolve().parents, Path.cwd())
                 if (base / "Shadyport.uproject").is_file()), None)
    if root is None:
        raise SystemExit("Executa a partir da raiz do Shadyport.")
    for sex in "FM":
        measure(root/"Assets/Characters/Models/Street/fbx/Clothing"/f"{sex}Rua.npz")
