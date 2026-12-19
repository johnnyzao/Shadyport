"""Duffel · limpa os mapas do Tripo e gera a fita da correia.

python -I Tools/Atelier/DuffelTextures.py   (NumPy, SciPy e Pillow)

- Cor: tira o arroxeado do debrum e metade das manchas largas de luz, mantém a trama, as costuras e os fechos.
- RM: o tecido não é metálico. O ruído metálico do atlas sai; o metal verdadeiro tem material próprio.
- Fita: cor e relevo em mosaico para a correia, que tem geometria nova.
"""
import io, json, struct
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, binary_dilation

HERE = Path(__file__).resolve().parents[2] / 'Assets/Equipamento/Mochilas/Duffel'
raw = (HERE / 'Original.glb').read_bytes()
n = struct.unpack('<I', raw[12:16])[0]
doc, blob = json.loads(raw[20:20 + n]), raw[28 + n:]
maps = {}
for image in doc['images']:
    view = doc['bufferViews'][image['bufferView']]
    start = view.get('byteOffset', 0)
    picture = Image.open(io.BytesIO(blob[start:start + view['byteLength']])).convert('RGB')
    maps[image['name'].split('_')[-1].split('.')[0]] = np.asarray(picture.resize((2048, 2048), Image.LANCZOS), 'f4') / 255

c = maps['basecolor']
lum = c @ np.array([.2126, .7152, .0722], 'f4')
used = lum > .03
# Debrum: azul acima do verde e do vermelho. Passa ao cinzento do tecido à volta.
violet = np.clip((c[..., 2] - np.maximum(c[..., 0], c[..., 1]) - .008) / .03, 0, 1)
violet = np.maximum(violet, gaussian_filter(violet, 1.5))
grey = np.minimum(lum, .18)[..., None] * np.array([.98, 1., .99], 'f4')
out = c * (1 - violet[..., None]) + grey * violet[..., None]
out = .45 * out + .55 * (out @ np.array([.2126, .7152, .0722], 'f4'))[..., None] * np.array([.98, 1., .99], 'f4')
# Manchas largas: aproxima metade do valor médio do atlas sem tocar no detalhe fino.
weight = gaussian_filter(used.astype('f4'), 40) + 1e-4
low = gaussian_filter(np.where(used, lum, 0), 40) / weight
mean = float(lum[used].mean())
out *= np.where(used, np.clip((mean / np.maximum(low, .02)) ** .5, .7, 1.4), 1)[..., None]
# Margem fora das ilhas com a cor do tecido, para os mipmaps não puxarem preto.
pad = ~binary_dilation(used, iterations=3)
out[pad] = np.median(out[used], axis=0)
Image.fromarray((np.clip(out, 0, 1) * 255 + .5).astype('u1')).save(HERE / 'T_Duffel_Color.png')

rm = maps['rm']
clean = np.stack((np.ones_like(lum), np.clip(rm[..., 1], .58, .95), np.zeros_like(lum)), -1)
clean[pad] = (1, .85, 0)
Image.fromarray((clean * 255 + .5).astype('u1')).save(HERE / 'T_Duffel_RM.png')
nor = maps['normal'] * 2 - 1
nor /= np.maximum(np.linalg.norm(nor, axis=-1, keepdims=True), 1e-3)
Image.fromarray(((nor * .5 + .5) * 255 + .5).astype('u1')).save(HERE / 'T_Duffel_Normal.png')

# Fita em espinha, uma largura por mosaico: ourelas lisas e dois pespontos.
S = 512
y, x = np.mgrid[0:S, 0:S] / S
k = 16
arm = np.abs(((x * 4) % 1) * 2 - 1)
rib = .5 + .5 * np.cos(2 * np.pi * (y * k + arm * 1.))
thread = .5 + .5 * np.cos(2 * np.pi * x * 64)
height = .75 * rib + .25 * thread
edge = np.clip((np.minimum(x, 1 - x) - .05) / .015, 0, 1)
height = height * edge + .8 * (1 - edge)
for at in (.11, .89):
    stitch = np.exp(-((x - at) / .006) ** 2) * (np.cos(2 * np.pi * y * 12) > -.5)
    height += .9 * stitch
height = gaussian_filter(height, 1, mode='wrap')
gx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * 1.1
gy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * 1.1
v = np.stack((-gx, gy, np.ones_like(gx)), -1)  # OpenGL, como os mapas do Tripo
v /= np.linalg.norm(v, axis=-1, keepdims=True)
Image.fromarray(((v * .5 + .5) * 255 + .5).astype('u1')).save(HERE / 'T_Duffel_Webbing_Normal.png')
tone = mean * (.72 + .3 * height / height.max())
Image.fromarray((np.clip(tone[..., None] * np.array([.98, 1., .99]), 0, 1) * 255 + .5).astype('u1')).save(HERE / 'T_Duffel_Webbing_Color.png')
print('mean sRGB', round(mean, 3), 'violet', round(float((violet > .5).mean()), 4))
