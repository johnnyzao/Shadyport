from pathlib import Path
import runpy
from PIL import Image
root=Path(__file__).resolve().parents[1]
equipment=root/'Assets/Equipment'
pouch=runpy.run_path(str(root/'Assets/Equipamento/Pouch/Icones2D/gerar_cartoes.py'))
ammo=runpy.run_path(str(equipment/'Ammo/Icons2D/build_cards.py'))
art=pouch['armas']
legendary=next(r for r in art.RARIDADES if r['id']=='lendaria')
shadow=next(v for v in art.VARIANTES if v['id']=='sombra')
medical=equipment/'Medical/Icons2D'
obj=ammo['preparar_objeto'](Image.open(medical/'cutouts/syringe.png'))
card=art.moldura(art.compor(*art.MESTRE_Q,obj,legendary,shadow,True,False),legendary,shadow,False)
bag=equipment/'Cocaine/Icons2D'
icon=ammo['preparar_objeto'](Image.open(bag/'Cocaine.png'))
neutral=ammo['compor_sombra'](icon)
for size in (64,128,256):
 art.reduzir(card,(size,size)).convert('RGB').save(medical/f'cards/shadow/syringe_q{size}.png')
 neutral.resize((size,size),Image.Resampling.LANCZOS).convert('RGB').save(bag/f'Cocaine_Card_{size}.png')
 pouch['quadrado'](icon,size).save(bag/f'Cocaine_{size}.png')
pouch['quadrado'](icon,256).save(root/'Assets/Interface/Inventario/T_Field_18.png')


