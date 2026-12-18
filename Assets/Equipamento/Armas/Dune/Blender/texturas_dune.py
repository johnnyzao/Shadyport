"""Texturas PBR da Dune a partir das do Tripo (low poly). Corre antes do acabamento no Blender.

python texturas_dune.py <pasta de texturas Tripo> <pasta Textures de saída>
Madeira (castanho na cor de base): metálico 0 e roughness 0,48-0,70, com o veio do Tripo preservado.
Aço: roughness limitado a 0,30-0,58 e metálico mínimo 0,85 onde já era metal.
"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image

src, dst = Path(sys.argv[1]), Path(sys.argv[2])
dst.mkdir(parents=True, exist_ok=True)
read = lambda n: np.asarray(Image.open(src / f'Dune_Tripo_LowPoly_{n}.jpg').convert('RGB')).astype(np.float32) / 255
base, rough, metal, normal = read('basecolor'), read('roughness')[..., 0], read('metallic')[..., 0], read('normal')
r, g, b = base[..., 0], base[..., 1], base[..., 2]
wood = (((r - b) > 0.05) & (r > g) & (r > 0.06)).astype(np.float32)
# Suaviza a máscara para não deixar arestas duras entre madeira e aço.
wood = np.asarray(Image.fromarray((wood * 255).astype(np.uint8)).resize((512, 512), Image.BILINEAR)
                  .resize(wood.shape[::-1], Image.BILINEAR)).astype(np.float32) / 255
lum = (r + g + b) / 3
wood_r = np.clip(0.48 + rough * 0.22 + (1 - lum / max(lum.max(), 1e-3)) * 0.05, 0.48, 0.70)
steel_r = np.clip(rough, 0.30, 0.58)
steel_m = np.where(metal > 0.35, np.maximum(metal, 0.85), metal)
new_r = wood * wood_r + (1 - wood) * steel_r
new_m = (1 - wood) * steel_m
save = lambda a, n: Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)).save(dst / f'{n}.png', optimize=True)
save(base, 'T_Dune_BaseColor'); save(normal, 'T_Dune_Normal')
save(new_r, 'T_Dune_Roughness'); save(new_m, 'T_Dune_Metallic')
w = wood > 0.5
print(f'madeira {w.mean()*100:.1f}% da textura · roughness madeira {new_r[w].mean():.2f} aço {new_r[~w].mean():.2f}'
      f' · metálico aço {new_m[~w].mean():.2f}')
