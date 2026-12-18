"""Empacota a preview para abrir com duplo clique (file://), sem servidor.

python empacotar_preview.py
O Chrome bloqueia módulos ES e fetch em file://. Este script junta o three.js, o GLTFLoader e o dune.js num
script clássico (app.js) e embute os GLB e os WAV em base64 (dados.js). Volta a corrê-lo depois de mexer
em dune.js, nos modelos ou no áudio.
"""
import base64, json, re
from pathlib import Path

HERE = Path(__file__).resolve().parent
NAME = r'[\w$]+'

def convert(src, key, resolve):
    """Converte um módulo ES (só import/export com chavetas ou *) numa função que regista as exportações."""
    tail = []
    def imp(m):
        lead, what, spec = m.group(1), m.group(2), resolve(m.group(4))
        if what.startswith('*'):
            return lead + 'const %s=__M[%s];' % (what.split()[-1], json.dumps(spec))
        pairs = [p.strip() for p in what.strip('{} \n\t').split(',') if p.strip()]
        return lead + 'const {%s}=__M[%s];' % (','.join(p.replace(' as ', ':') for p in pairs), json.dumps(spec))
    def exp(m):
        lead, pairs = m.group(1), [p.strip() for p in m.group(2).split(',') if p.strip()]
        if m.group(3):  # export {...} from "..."
            spec = json.dumps(resolve(m.group(3)))
            return lead + ''.join('__E.%s=__M[%s].%s;' % ((p.split(' as ')[-1], spec, p.split(' as ')[0])) for p in pairs)
        tail.extend('__E.%s=%s;' % (p.split(' as ')[-1], p.split(' as ')[0]) for p in pairs)
        return lead
    src = re.sub(r'(?m)(^\s*|[;}]|\*/)import\s*(\{[^}]*\}|\*\s*as\s+%s)\s*(from)\s*["\']([^"\']+)["\'];?' % NAME, imp, src)
    src = re.sub(r'(?m)(^\s*|[;}]|\*/)export\s*\{([^}]*)\}\s*(?:from\s*["\']([^"\']+)["\'])?;?', exp, src)
    assert not re.search(r'(^|[;}\n])\s*(import|export)\b[\s{*]', src), key + ': ficou um import/export por converter'
    return '__M[%s]=(function(){"use strict";const __E={};\n%s\n;%s\nreturn __E})();\n' % (json.dumps(key), src, ''.join(tail))

vendor = HERE / 'vendor'
names = {'./three.core.min.js': 'core', 'three': 'three', './BufferGeometryUtils.js': 'bgu', './vendor/GLTFLoader.js': 'gltf'}
res = lambda s: names[s]
parts = ['/* gerado por empacotar_preview.py: não editar à mão; o código-fonte é dune.js */\nconst __M={};\n']
for f, key in [('three.core.min.js', 'core'), ('three.module.min.js', 'three'), ('BufferGeometryUtils.js', 'bgu'), ('GLTFLoader.js', 'gltf'), ('../dune.js', 'dune')]:
    parts.append(convert((vendor / f).read_text(encoding='utf8'), key, res))
(HERE / 'app.js').write_text(''.join(parts), encoding='utf8')

files = sorted(p for p in list((HERE / 'audio').rglob('*.wav')) + list((HERE / 'modelos').glob('*.glb')))
data = {p.relative_to(HERE).as_posix(): base64.b64encode(p.read_bytes()).decode() for p in files}
(HERE / 'dados.js').write_text('window.DUNE_FILES=' + json.dumps(data, separators=(',', ':')) + ';\n', encoding='utf8')
print('app.js', (HERE / 'app.js').stat().st_size, 'bytes · dados.js', (HERE / 'dados.js').stat().st_size, 'bytes ·', len(files), 'ficheiros')
