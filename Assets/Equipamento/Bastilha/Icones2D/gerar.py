import runpy,sys
from pathlib import Path
from PIL import Image
here=Path(__file__).resolve().parent
s=runpy.run_path(str(Path.cwd()/'Assets/Equipamento/Municoes/Icones2D/gerar_cartoes.py'))
obj=s['preparar_objeto'](Image.open(here/'Bastilha.png').convert('RGBA'))
s['quadrado_transparente'](obj,256).save(sys.argv[1])
s['compor_sombra'](obj).resize((512,512),Image.Resampling.LANCZOS).convert('RGB').save(here/'Sombra512.png')
