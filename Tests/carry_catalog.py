"""Audit the real geometry in a -PoseCatalog capture before interpreting collision results."""
from collections import defaultdict
from pathlib import Path
import struct
import argparse

WEAPONS = 'SM_MK4A SM_PX9S SM_R880 SM_AWX SM_KA47 SM_MX7 SM_GR12 SM_VX9 SM_DesertHawk'.split()
MODELS = WEAPONS + 'Mist_HD Tremor_HD Glare_HD Kelp_HD'.split()
LEGACY = WEAPONS[:8] + 'Nevoa Sismo Lume Breu Farol Alga Eco'.split()
CASES = {name + suffix for name in ('idle','run','sprint','aim','aim_fwd') for suffix in ('','_l')}
KITS = ('Buoy DocksideWrap Seashell', 'LighthouseKeeper DoubleStow Backwash', 'Astrolabe Sunset LowMist')


def inspect(folder, models=MODELS, *, kit=None, transitions=False, full_skin=False):
    samples = defaultdict(set)
    meshes = defaultdict(set)
    missing = defaultdict(set)
    observed = defaultdict(set)
    split = defaultdict(list)
    parts = defaultdict(set)
    assembled = defaultdict(set)
    vertex_count = sum(line.startswith('v ') for line in
                       (folder / 'skin_topology.txt').read_text(encoding='utf-8-sig').splitlines())
    assert vertex_count, 'No skin topology'
    if full_skin:
        assert 'PoseFullSkin' in (folder / 'catalog.log').read_text(errors='replace')
    def cases(i):
        extra = {'walk', 'walk_l'} if transitions else set()
        if transitions and models[i] in WEAPONS:
            extra.update(('reload', 'reload_l'))
        return CASES | extra
    with (folder / 'skin.bin').open('rb') as source:
        while header := source.read(32):
            case, profile, age, _, count = struct.unpack('<16s4f', header)
            i = int(profile)
            key = i, case.rstrip(b'\0').decode()
            assert profile == i and 0 <= i < len(models) and key[1] in cases(i), key
            tick = round(age*60)
            assert tick not in samples[key], (key, tick)
            samples[key].add(tick)
            props = {source.read(72)[:32].rstrip(b'\0').decode() for _ in range(int(count))}
            meshes[i].update(props)
            reloading = key[1].startswith('reload')
            fixed = reloading and models[i]+'_Fixed' in props
            if fixed:
                split[key].append(tick)
                parts[key].update(props)
            if models[i] in props or fixed:
                observed[key].add(tick)
            expected = {models[i]+'_Fixed' if fixed else models[i], 'SM_Duffel'}
            if models[i] in WEAPONS:
                chosen = i%3+1 if kit is None else kit
                if chosen:
                    expected.update('SM_'+part for part in KITS[chosen-1].split())
                    if chosen>1: expected.add(('','SM_TagLighthouse','SM_TagTide')[chosen-1])
                    # The detachable magazine leaves the gun during reload.
                    # Its presence before and after the split is checked separately.
                    if fixed:
                        expected.discard('SM_'+KITS[chosen-1].split()[1])
            if reloading and not fixed and expected <= props:
                assembled[key].add(tick)
            # The item is intentionally out of sight during the holster.
            if not transitions or tick >= 60 and (not key[1].startswith('idle') or tick >= 240):
                if expected - props: missing[key].update(expected - props)
            for width in (12,48):
                length, = struct.unpack('<f',source.read(4))
                assert length == int(length) and length > 0
                if width == 12: assert length == vertex_count, (key,tick,length,vertex_count)
                source.seek(int(length)*width,1)
        assert source.tell() == (folder / 'skin.bin').stat().st_size, 'Truncated skin capture'
    for i, name in enumerate(models):
        print(i, name, sum(len(samples[i,c]) for c in cases(i)), sorted(meshes[i]))
        for c in cases(i):
            ticks = samples[i,c]
            assert ticks and observed[i,c], (i,c,'no model')
            if transitions:
                drawing = c.startswith('idle') and name in WEAPONS
                assert min(ticks)<=1 and max(ticks)>=(270 if drawing else 132), (i,c,min(ticks),max(ticks))
                assert ticks==set(range(min(ticks),max(ticks)+1)), (i,c,'dropped frame')
                if drawing:
                    assert any(30<=t<=60 for t in observed[i,c]), (i,c,'missing before holster')
                    assert any(100<=t<=150 for t in ticks-observed[i,c]), (i,c,'never holstered')
                if c.startswith('reload'):
                    assert split[i,c] and name+'_Piece' in parts[i,c], (i,c,'reload not observed')
                    assert assembled[i,c] and min(assembled[i,c]) < min(split[i,c]), (i,c,'missing before reload')
                    assert max(assembled[i,c]) > max(split[i,c]), (i,c,'missing after reload')
            else:
                assert ticks==set(range(60,133)), (i,c,len(ticks))
        for prop in meshes[i]:
            assert (folder / f'prop_{prop}.txt').stat().st_size>0, prop
    assert not missing, dict(missing)
    print('PASS', len(samples), 'cases', sum(map(len,samples.values())), 'frames')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    parser.add_argument('--legacy', action='store_true', help='Pre-DesertHawk capture with seven original utilities')
    parser.add_argument('--kit', type=int, choices=range(4))
    parser.add_argument('--transitions', action='store_true')
    parser.add_argument('--full-skin', action='store_true')
    args = parser.parse_args()
    inspect(args.folder, LEGACY if args.legacy else MODELS,
            kit=args.kit, transitions=args.transitions, full_skin=args.full_skin)
