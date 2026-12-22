"""Fetches handcraft (MIT, github.com/kevintngo/handcraft) at a pinned commit and reads its hand motions as joint angles.

python -B .agents/skills/shadyport-animation/scripts/handcraft.py              list the motions
python -B .agents/skills/shadyport-animation/scripts/handcraft.py Toss Catch   events, contacts and finger curves

The files stay in .runtime/handcraft, outside the repository. Flexion is towards the palm, spread towards the thumb, 60 fps.
"""
import json, struct, sys, urllib.request
from pathlib import Path
import numpy as np
COMMIT = 'af2c578e6489afe88bf5dcc092a5da5cac11be68'
ROOT = Path(__file__).resolve().parents[4]
STORE = ROOT / '.runtime/handcraft' / COMMIT[:12]
NAMES = ('LICENSE', 'NOTICE', 'catalog.json', 'bindings.json', 'objects.json', 'seat.json', 'pressure.json', 'hands.glb')
DIGITS = ('index', 'middle', 'ring', 'pinky', 'thumb')


def load(folder):
    raw = (Path(folder) / 'hands.glb').read_bytes()
    n = struct.unpack_from('<I', raw, 12)[0]
    doc, blob = json.loads(raw[20:20 + n]), raw[20 + n + 8:]
    kinds = {5126: '<f4', 5123: '<u2', 5122: '<i2', 5121: 'u1', 5120: 'i1', 5125: '<u4'}
    size = dict(SCALAR=1, VEC2=2, VEC3=3, VEC4=4, MAT4=16)

    def read(i):
        a = doc['accessors'][i]; v = doc['bufferViews'][a['bufferView']]; k = size[a['type']]
        out = np.frombuffer(blob, kinds[a['componentType']], a['count'] * k, v.get('byteOffset', 0) + a.get('byteOffset', 0)).reshape(-1, k).astype(float)
        if a.get('normalized'):
            out = out / {5122: 32767, 5120: 127, 5123: 65535, 5121: 255}[a['componentType']]
        return out
    names = [x.get('name') for x in doc['nodes']]
    clips = {}
    for c in doc['animations']:
        clips[c['name']] = {(names[h['target']['node']], h['target']['path']): (read(c['samplers'][h['sampler']]['input'])[:, 0], read(c['samplers'][h['sampler']]['output'])) for h in c['channels']}
    return doc, names, clips


def angles(clip, bind, side='l'):
    """{joint: array (frames, 3)} in degrees: flexion towards the palm, spread towards the thumb, twist. Measured from the flat bind hand."""
    out = {}
    s = 1 if side == 'l' else -1
    for (node, path), (t, q) in clip.items():
        if path != 'rotation':
            continue
        b = np.array(bind.get(node, [0, 0, 0, 1]), float)
        bi = b * [-1, -1, -1, 1]
        x1, y1, z1, w1 = bi; x2, y2, z2, w2 = q.T
        r = np.stack([w1*x2+x1*w2+y1*z2-z1*y2, w1*y2-x1*z2+y1*w2+z1*x2, w1*z2+x1*y2-y1*x2+z1*w2, w1*w2-x1*x2-y1*y2-z1*z2], 1)
        r *= np.where(r[:, 3:] < 0, -1, 1)
        v = 2 * np.degrees(np.arctan2(np.linalg.norm(r[:, :3], axis=1), r[:, 3]))[:, None] * r[:, :3] / np.maximum(1e-9, np.linalg.norm(r[:, :3], axis=1))[:, None]
        out[node] = np.stack([-s * v[:, 1], v[:, 2], v[:, 0]], 1)
    return out


def fetch():
    """Folder with the pinned files, downloaded once."""
    STORE.mkdir(parents=True, exist_ok=True); (STORE / '.gitignore').write_text('*\n')
    if all((STORE / n).exists() for n in NAMES): return STORE
    base = f'https://api.github.com/repos/kevintngo/handcraft/git/trees/{COMMIT}?recursive=1'
    paths = [e['path'] for e in json.loads(urllib.request.urlopen(base, timeout=60).read())['tree']]
    for n in NAMES:
        if not (STORE / n).exists():
            path = min((p for p in paths if p.split('/')[-1] == n), key=len)
            (STORE / n).write_bytes(urllib.request.urlopen(f'https://raw.githubusercontent.com/kevintngo/handcraft/{COMMIT}/{path}', timeout=120).read())
    return STORE


def main():
    folder = fetch(); takes = {t['id']: t for t in json.loads((folder / 'catalog.json').read_text(encoding='utf-8'))['takes']}
    if len(sys.argv) < 2:
        groups = {}
        for t in takes.values(): groups.setdefault(t['group'], []).append(t['id'])
        for g, ids in groups.items(): print(f'{g}: {", ".join(ids)}')
        return
    _, _, clips = load(folder); bind = {j['joint']: j['bindRotation'] for j in json.loads((folder / 'bindings.json').read_text())['bones']['r']}
    for name in sys.argv[1:]:
        t = takes[name]; a = angles(clips[t['handClips']['r']], bind, 'r'); print(f"\n{name}: {t['description']}\n  contacts", [(c['digit'], c['first'], c['last']) for c in t['contacts']])
        marks = [e['frame'] for e in t['events']]; shown = sorted({0, *marks, *(m + d for m in marks for d in (-10, 10) if 0 <= m + d < t['frames'])})
        for f in shown:
            curl = '  '.join(d + ' ' + '/'.join(f"{a[f'{d}_0{i}_r'][min(f, len(a[f'{d}_0{i}_r']) - 1), 0]:.0f}" for i in (1, 2, 3)) for d in DIGITS)
            print(f'  {f:4} {next((e["label"] for e in t["events"] if e["frame"] == f), ""):15}{curl}')


if __name__ == '__main__': main()
