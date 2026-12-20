"""Report same-action ABBA timings from Tests/carry_testzone.py pairs."""
from collections import defaultdict
from pathlib import Path
import re
import sys
import numpy as np


def compare(log):
    assert re.findall('CarryLayers switch ([01])', log) == ['1','0']*20
    assert 'CarryLayers applied GASP' in log and 'SHADYPORT_TEST PASS pose_motion' in log
    groups = defaultdict(list)
    for step, ms, trial in re.findall(r'CARRY_FRAME (\d+) ([\d.]+) trial=(\d+)',log):
        groups[int(step), int(trial)].append(float(ms))
    steps = [block*11 + action for block in range(4) for action in range(5)]
    assert len(groups) == 80 and all(len(groups[i,j]) >= 70 for i in steps for j in range(4))
    # Drop the entire first ABBA block for warmup. Treat each matched action
    # as a unit when estimating variability rather than assuming independent frames.
    a,b = [np.array([groups[i,x]+groups[i,y] for i in steps[1:]]) for x,y in [(0,3),(1,2)]]
    for mode, times in [('A',a),('B',b)]:
        print(mode, times.size, 'frames', round(1000/times.mean(),2), 'FPS',
              round(times.mean(),3), 'ms', round(np.percentile(times,95),3),'p95 ms')
    diff = b.mean(axis=1)-a.mean(axis=1)
    rng = np.random.default_rng(42)
    ci = np.percentile(rng.choice(diff, (10000,len(diff))).mean(axis=1),[2.5,97.5])
    print('B-A', round(diff.mean(),3),'ms',round(100*(a.mean()/b.mean()-1),2),'% FPS',
          'paired bootstrap interval (ms)',ci.round(3),'median delta',round(np.median(diff),3))
    print('pairs',diff.round(3))


if __name__ == '__main__':
    compare(Path(sys.argv[1]).read_text(errors='replace'))
