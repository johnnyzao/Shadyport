"""Audit the real geometry in a -PoseCatalog capture before interpreting collision results."""
from collections import defaultdict
from pathlib import Path
import struct
import sys

MODELS = 'SM_Breaker SM_Ember SM_Salina SM_Crag SM_Dune SM_Northwind SM_Basalto SM_Riptide Nevoa Sismo Lume Breu Farol Alga Eco'.split()
CASES = {name + suffix for name in ('idle','run','sprint','aim','aim_fwd') for suffix in ('','_l')}
KITS = ('Boia DobraCais Concha', 'VigiaFarol EstivaDupla Rebojo', 'Astrolabio PorDoSol BrumaBaixa')


def inspect(folder):
    samples = defaultdict(set)
    meshes = defaultdict(set)
    missing = defaultdict(set)
    with (folder / 'skin.bin').open('rb') as source:
        while header := source.read(32):
            case, profile, age, _, count = struct.unpack('<16s4f', header)
            i = int(profile)
            key = i, case.rstrip(b'\0').decode()
            tick = round(age*60)
            assert tick not in samples[key], (key, tick)
            samples[key].add(tick)
            props = {source.read(72)[:32].rstrip(b'\0').decode() for _ in range(int(count))}
            meshes[i].update(props)
            expected = {MODELS[i], f'SM_Mochila{1+i%5:02}'}
            if i < 8:
                expected.update('SM_'+part for part in KITS[i%3].split())
                if i%3: expected.add(('','SM_TagFarol','SM_TagMare')[i%3])
            if expected - props: missing[key].update(expected - props)
            for width in (12,48):
                source.seek(int(struct.unpack('<f',source.read(4))[0])*width,1)
    for i, name in enumerate(MODELS):
        print(i, name, sum(len(samples[i,c]) for c in CASES), sorted(meshes[i]))
        for c in CASES:
            assert samples[i,c]==set(range(60,133)), (i,c,len(samples[i,c]))
        for prop in meshes[i]:
            assert (folder / f'prop_{prop}.txt').stat().st_size>0, prop
    assert not missing, dict(missing)
    print('PASS', len(samples), 'cases', sum(map(len,samples.values())), 'frames')


if __name__ == '__main__':
    inspect(Path(sys.argv[1]))
