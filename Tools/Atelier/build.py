"""Build the portable review page with local Three.js and esbuild from a scratch npm prefix."""
import gzip,sys,shutil,base64,json,struct,subprocess
from pathlib import Path
from fleet import add_gt
src=Path(__file__).resolve().parent
game=src.parents[1]
npm=Path(sys.argv[1]).resolve()
previews=game.parent/'.runtime/previews'
out=previews/'fuga-atelier'
# The old characters left the project. Restore this folder from commit 0195b1e to rebuild the study.
characters=game/'Assets/Personagens/Estudos/Barro/Web'
assert characters.is_dir(),f'Missing {characters}: see Docs/Identidade/Atelier.md'
out.mkdir(parents=True,exist_ok=True)
for path in (src/'index.html',src/'style.css',*list((previews/'fuga-identidade-02').glob('*.woff2')),*list((previews/'fuga-identidade-02').glob('*LICENSE.txt'))):
    shutil.copy(path,out)
for name in ['Cais','Rua','Mercado']:
    shutil.copy(previews/'fuga-barro-mate'/(name+'.png'),out)
for path in (game/'Docs/Identidade/Ensaio').glob('*.png'):
    shutil.copy(path,out)
shutil.copy(npm/'node_modules/three/LICENSE',out/'three-LICENSE.txt')
def encode(f):return base64.b64encode(f.read_bytes()).decode()
audio={f.stem:encode(f) for f in (game/'Assets/Partilhados/Audio/Estudos').glob('*.wav')}
for key in list(audio):
    family = 'Interface' if key.startswith('Menu') else 'Partilhados'
    old = game / 'Assets' / family / 'Audio' / ('SFX_'+key+'.wav')
    if old.exists():audio['old'+key]=encode(old)
(out/'audio.js').write_text('window.audioFiles='+json.dumps(audio),encoding='utf-8')
# Keep the original fleet exports intact. Give the studies a clear coat and
# dark glass, preserving UVs, hard edges, dimensions and wheel alignment.
fleet=game/'Assets/Veiculos/Estudos/Frota'
fleet.mkdir(exist_ok=True)
for path in (game/'Assets/Veiculos/Modelos/Garagem').glob('*.glb'):
    data=path.read_bytes()
    end=20+struct.unpack_from('<I',data,12)[0]
    doc=json.loads(data[20:end])
    doc['extensionsUsed']=['KHR_materials_clearcoat']
    for i,m in enumerate(doc['materials']):
        p=m['pbrMetallicRoughness']
        if not i or m['name']=='pane':
            m['extensions']={'KHR_materials_clearcoat':{'clearcoatFactor':1,'clearcoatRoughnessFactor':.1}}
            p.update(roughnessFactor=.19,metallicFactor=.46)
            if i:p['baseColorFactor']=[.019,.05,.075,1]
            else:p['baseColorFactor']=[v**1.65 for v in p['baseColorFactor']]
        if m['name']=='steel':p.update(roughnessFactor=.23,metallicFactor=.85)
        if m['name']=='rubber':p.update(baseColorFactor=[.012,.015,.021,1])
    chunk=add_gt(path.stem,doc,data[end:])
    head=json.dumps(doc,separators=(',',':')).encode()
    head+=b' '*(-len(head)%4)
    (fleet/path.name).write_bytes(data[:8]+struct.pack('<II',len(head)+20+len(chunk),len(head))+data[16:20]+head+chunk)
for folder in [fleet,game/'Assets/Armas/Estudos/Modelos',characters]:
    for path in folder.glob('*.glb'):
        (out/(path.stem+'.js')).write_text('window.shapes["'+path.stem+'"]="'+base64.b64encode(gzip.compress(path.read_bytes(),compresslevel=5,mtime=0)).decode()+'"',encoding='utf-8')
shutil.copy(src/'main.js',npm/'main.js')
subprocess.run([str(npm/'node_modules/@esbuild/win32-x64/esbuild.exe'),str(npm/'main.js'),'--bundle','--minify','--outfile='+str(out/'app.js')],check=True)
