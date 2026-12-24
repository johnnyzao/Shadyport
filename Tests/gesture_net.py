"""Compare Gesture 10 owner and simulated proxy logs from a -ShadyportGestureNet session."""
from pathlib import Path
import datetime
import sys


def events(rows, value):
    out = []
    for row in rows:
        key = value(row)
        if not out or key != out[-1][1]:
            out.append((row[1], key))
    return out


def check_blends(peer, rows):
    # Both hands and the shoulder layer must follow the same envelope on
    # each machine. Network transit time precedes the local transition.
    assert all(len(r) in (18, 19) and abs(r[13]-r[14]) <= .000002 for r in rows), (peer, 'phase mismatch')
    coverage = set()
    durations = []
    for i in range(1, len(rows)):
        if rows[i][4] == rows[i-1][4]:
            continue
        target = rows[i][4]
        # A held request can precede the end of the equip clip. Use the independent
        # action flag, never the first nonzero weight, so a late start still fails.
        request = rows[i-1][0]
        if target and len(rows[i]) == 19:
            while i < len(rows) and rows[i][18]:
                assert rows[i][4] == target and rows[i][13] == 0, (peer, 'aim during equip', request)
                i += 1
            assert i < len(rows) and rows[i][4] == target, (peer, 'lost queued aim', request)
        start = rows[i-1][0]
        if start > request:
            print(peer, 'aim queued during equip (ms)', round(1000*(start-request)))
        # A later aim cycle cannot complete an interrupted one.
        end = next((j for j in range(i, len(rows))
                    if rows[j][4] != target or rows[j][13] == target), len(rows))
        assert end < len(rows) and rows[end][4] == target, (
            peer, 'incomplete blend', start, target, rows[end-1][13], rows[end-1][0])
        segment = rows[i:end+1]
        assert len(segment) >= 3, (peer, 'undersampled', start, len(segment))
        direction = 1 if target else -1
        assert all(direction*(b[13]-a[13]) >= 0 for a,b in zip(segment,segment[1:])), (peer, start)
        assert any(.1 < r[13] < .9 for r in segment), (peer, 'instant change', start)
        assert rows[end-1][0]-start <= .217 and rows[end][0]-start >= .213, (peer, 'timing', start, rows[end][0])
        # Rotations are read from the last completed mesh evaluation.
        for channel in (15, 16, 17):
            angles = [r[channel] for r in rows[i:end+2]]
            assert sum(a > .0001 for a in angles) >= 2, (peer, 'frozen joint', start, channel)
        durations.append(round(1000*(rows[end][0]-start)))
        coverage.add((int(rows[i][2]), any(r[12] > 85 for r in segment), bool(target)))
    assert len(coverage) == 8, (peer, 'missing size/motion/direction', coverage)
    print(peer, 'transition completion at frame boundaries (ms)', durations)


def check(folder):
    pairs = []
    for peer in ('GestureA', 'GestureB'):
        lines = (folder / (peer + '.log')).read_text(errors='replace').splitlines()
        rows = []
        for line in lines:
            if 'GESTURE_SAMPLE ' in line:
                row = list(map(float, line.split('GESTURE_SAMPLE ')[1].split()))
                # Compare local peers on the same clock, as in carry_net.py.
                row[1] = datetime.datetime.strptime(line[1:24], '%Y.%m.%d-%H.%M.%S:%f').timestamp()
                rows.append(row)
        assert rows and rows[-1][0] >= 22, (peer, 'incomplete')
        assert not any('Ensure condition failed' in s or 'Fatal error' in s for s in lines)
        check_blends(peer, rows)
        model = events(rows, lambda r: int(r[2]))
        visible = events(rows, lambda r: bool(r[3]))
        aim = events(rows, lambda r: bool(r[4]))
        # In the right-shoulder up carry the weapon hand is already high at
        # rest. The support hand rises to the weapon on each aim cycle.
        # The hand can also cross chest height while swapping weapons.
        # Count only the sight gesture, using the independent equip flag.
        raised = events(rows, lambda r: r[11] > 30 and not (len(r) == 19 and r[18]))
        assert [x for _, x in model] == [0, -1, 0, 1, -1, 1, 0], (peer, model)
        # Only the two holsters empty the hand. Direct swaps retain the prop.
        assert [x for _, x in visible] == [True, False]*2+[True], (peer, visible)
        assert all(not r[3] for r in rows if r[2] == -1), (peer, 'visible while holstered')
        assert all(r[3] for r in rows if r[4] and r[13] >= .99), (peer, 'hidden while aiming')
        assert [x for _, x in aim] == [False, True]*4+[False], (peer, aim)
        assert [x for _, x in raised] == [False, True]*4+[False], (peer, raised)
        assert all(abs(a[0]-b[0]) < .5 for a, b in zip(aim, raised))
        assert all(r[11]<12 for r in rows[-5:]), (peer, 'not relaxed')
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
