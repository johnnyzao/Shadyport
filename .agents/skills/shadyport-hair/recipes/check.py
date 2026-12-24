"""Rebuild every approved cut from its recipe and compare it with a folder of earlier results.
python check.py <new folder> [folder of earlier levels, <Name><level>.npz]. Without the second folder it only counts triangles.
All cuts run at the same time, four by four."""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np

HERE = Path(__file__).resolve().parent
OUT = Path(sys.argv[1])
OLD = Path(sys.argv[2]) if len(sys.argv) > 2 else None
OUT.mkdir(parents=True, exist_ok=True)
HUSH = HERE / 'hush_head.npz'
jobs = {'Wolf': ['raven_wolf.py', OUT / 'Wolf'], 'Mullet': ['raven_mullet.py', OUT / 'Mullet'], 'Boxer': ['raven_boxer.py', OUT / 'Boxer'],
        'HushSwept': ['hush_swept.py', HUSH, OUT / 'HushSwept']}
jobs |= {n: ['raven_cuts.py', n, OUT / n] for n in ('Sweep', 'Knot')}
jobs |= {'Hush' + n: ['hush_cuts.py', n, HUSH, OUT / ('Hush' + n)] for n in ('Crop', 'Mop', 'Buzz', 'Classic', 'Middle', 'Undercut', 'Knot', 'Mohawk', 'Parted')}


def run(item):
    name, (script, *args) = item
    env = dict(os.environ, OPENBLAS_NUM_THREADS='1', PYTHONDONTWRITEBYTECODE='1')
    r = subprocess.run([sys.executable, str(HERE / script), *map(str, args)], capture_output=True, text=True, env=env)
    if r.returncode:
        return name, r.stderr.strip().splitlines()[-1]
    new = np.load(OUT / (name + '0.npz'))
    text = f"{len(new['F'])} triangles"
    if OLD and not (OLD / (name + '0.npz')).exists():
        text += ', nothing to compare with'
    elif OLD:
        old = np.load(OLD / (name + '0.npz'))
        text += ', IDENTICAL' if old['V'].shape == new['V'].shape and (old['F'] == new['F']).all() and all(abs(old[k] - new[k]).max() < 1e-9 for k in 'VNU') else ', DIFFERENT'
    return name, text


with ThreadPoolExecutor(4) as pool:
    for name, text in pool.map(run, jobs.items()):
        print(f'{name:14} {text}')
