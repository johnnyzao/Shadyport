"""KA47 PBR textures from the Tripo ones (low poly). Runs before the finish in Blender.

python textures_KA47.py <Tripo textures folder> <output Textures folder>
Wood (brown in the base colour): metallic 0 and roughness 0.48-0.70, with the Tripo grain preserved.
Steel: roughness limited to 0.30-0.58 and minimum metallic 0.85 where it was already metal.
"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image

src, dst = Path(sys.argv[1]), Path(sys.argv[2])
dst.mkdir(parents=True, exist_ok=True)
read = lambda n: np.asarray(Image.open(src / f'KA47_Tripo_LowPoly_{n}.jpg').convert('RGB')).astype(np.float32) / 255
base, rough, metal, normal = read('basecolor'), read('roughness')[..., 0], read('metallic')[..., 0], read('normal')
r, g, b = base[..., 0], base[..., 1], base[..., 2]
wood = (((r - b) > 0.05) & (r > g) & (r > 0.06)).astype(np.float32)
# Smooths the mask so as not to leave hard edges between wood and steel.
wood = np.asarray(Image.fromarray((wood * 255).astype(np.uint8)).resize((512, 512), Image.BILINEAR)
                  .resize(wood.shape[::-1], Image.BILINEAR)).astype(np.float32) / 255
lum = (r + g + b) / 3
wood_r = np.clip(0.48 + rough * 0.22 + (1 - lum / max(lum.max(), 1e-3)) * 0.05, 0.48, 0.70)
steel_r = np.clip(rough, 0.30, 0.58)
steel_m = np.where(metal > 0.35, np.maximum(metal, 0.85), metal)
new_r = wood * wood_r + (1 - wood) * steel_r
new_m = (1 - wood) * steel_m
save = lambda a, n: Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)).save(dst / f'{n}.png', optimize=True)
save(base, 'T_KA47_BaseColor'); save(normal, 'T_KA47_Normal')
save(new_r, 'T_KA47_Roughness'); save(new_m, 'T_KA47_Metallic')
w = wood > 0.5
print(f'wood {w.mean()*100:.1f}% of the texture · wood roughness {new_r[w].mean():.2f} steel {new_r[~w].mean():.2f}'
      f' · steel metallic {new_m[~w].mean():.2f}')
