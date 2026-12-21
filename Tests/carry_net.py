"""Native TestZone carry comparison. Gesture 10 now exchanges models at the holster.
The high carry already raises the wrist, so sight completion is measured on the
two pose channels instead of using the old low-carry wrist-height threshold.
"""
from pathlib import Path
import datetime
import sys
from gesture_net import check_blends, events


def check(folder, enabled):
    server = (folder / 'server.log').read_text(errors='replace')
    assert 'GESTURENET placed' in server and 'Bringing World /Game/Shadyport/Maps/TestZone' in server
    sequences = []
    for peer, role in [('GestureA', 'owner'), ('GestureB', 'proxy')]:
        log = (folder / (peer + '.log')).read_text(errors='replace')
        assert not any(e in log for e in ('Ensure condition failed', 'Fatal error', 'Network Failure'))
        assert ('CARRY_NET moving role=' + role in log) == enabled, role
        assert ('CarryLayers applied GASP' in log) == enabled, role
        rows = []
        for line in log.splitlines():
            if 'GESTURE_SAMPLE ' in line:
                row = list(map(float, line.split('GESTURE_SAMPLE ')[1].split()))
                # Both local processes use the same OS clock. Game clocks start
                # at different times and are adjusted independently by UE.
                row[1] = datetime.datetime.strptime(line[1:24], '%Y.%m.%d-%H.%M.%S:%f').timestamp()
                rows.append(row)
        assert rows and rows[-1][0] >= 22, (peer, 'incomplete')
        check_blends(peer, rows)
        tracks = {}
        for label, index, expect in [
                ('model', 2, [0, -1, 0, 1, -1, 1, 0]),
                ('visible', 3, [1, 0, 1, 0, 1]),
                ('aim', 4, [0, 1, 0, 1, 0, 1, 0, 1, 0]),
                ('blend', 13, [0, 1, 0, 1, 0, 1, 0, 1, 0])]:
            seq = events(rows, lambda r: int(r[index] >= .5) if index==13 else int(r[index]))
            assert [v for _, v in seq] == expect, (peer, label, seq)
            tracks[label] = seq
        assert all(not r[3] for r in rows if r[2] == -1)
        assert all(r[3] for r in rows if r[4] and r[13] >= .99)
        assert sum(r[12] > 85 and r[4] for r in rows) > 5
        assert all(r[13] == 0 for r in rows[-5:])
        for size in (0, 1):
            for direction in (-1, 1):
                assert any(a[2]==b[2]==size and 1<b[5]<14 and direction*(b[5]-a[5])>0
                           for a,b in zip(rows, rows[1:])), (peer, size, direction)
        sequences.append(tracks)
        print(peer, len(rows), 'samples')
    for label in sequences[0]:
        diff = [abs(a[0]-b[0])*1000 for a,b in zip(sequences[0][label][1:],sequences[1][label][1:])]
        print(label, len(diff), 'changes, max observed difference', round(max(diff)), 'ms')


if __name__ == '__main__':
    check(Path(sys.argv[1]), '--control' not in sys.argv)
