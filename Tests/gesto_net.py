"""Compare Gesto 10 owner and simulated proxy logs from a -ShadyportGestoNet session."""
from pathlib import Path
import sys


def events(rows, value):
    out = []
    for row in rows:
        key = value(row)
        if not out or key != out[-1][1]:
            out.append((row[1], key))
    return out


def check(folder):
    pairs = []
    for peer in ('GestoA', 'GestoB'):
        lines = (folder / (peer + '.log')).read_text(errors='replace').splitlines()
        rows = [tuple(map(float, s.split('GESTO_SAMPLE ')[1].split()))
                for s in lines if 'GESTO_SAMPLE ' in s]
        assert rows and rows[-1][0] >= 22, (peer, 'incomplete')
        assert not any('Ensure condition failed' in s or 'Fatal error' in s for s in lines)
        model = events(rows, lambda r: int(r[2]))
        visible = events(rows, lambda r: bool(r[3]))
        aim = events(rows, lambda r: bool(r[4]))
        raised = events(rows, lambda r: r[8] > 30)
        assert [x for _, x in model] == [0, -1, 0, 1, -1, 1, 0], (peer, model)
        assert [x for _, x in visible] == [True, False]*4+[True], (peer, visible)
        assert [x for _, x in aim] == [False, True]*4+[False], (peer, aim)
        assert [x for _, x in raised] == [False, True]*4+[False], (peer, raised)
        assert all(abs(a[0]-b[0]) < .5 for a, b in zip(aim, raised))
        assert all(r[8]<12 for r in rows[-5:]), (peer, 'not relaxed')
        moving = sum(r[12]>85 and r[4] for r in rows)
        assert moving>5, (peer, 'missing moving aim')
        for size in (0, 1):
            for direction in (-1, 1):
                assert any(a[2]==b[2]==size and 1<b[5]<14 and direction*(b[5]-a[5])>0
                           for a, b in zip(rows, rows[1:])), (peer, size, direction)
        print(peer, len(rows), 'samples,', moving, 'moving aim samples')
        pairs.append((model, visible, aim, raised))
    for label, owner, observer in zip(('model', 'visible', 'aim', 'hand'), *pairs):
        diff = [abs(a[0]-b[0]) for a,b in zip(owner[1:], observer[1:])]
        print(label, len(diff), 'changes, max observed difference', round(max(diff)*1000), 'ms')


if __name__ == '__main__':
    check(Path(sys.argv[1]))
