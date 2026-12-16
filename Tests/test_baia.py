import math
import sys
import unittest
import tempfile
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"Tools"))
from baia import COLORS, STARTS, TARGETS, district
from barro import batches, PALETTE, REPLACE, SKIP
from sounds import generate

BLOCKS = district()
# Conservative capsule approximation. This isn't a substitute for UE collision tests.
def floor_at(x,y,base):
    surfaces=[]
    for b in BLOCKS:
        if not b.solid or abs(b.x-x)>b.dx/2+.4 or abs(b.y-y)>b.dy/2+.4:
            continue
        top=b.z+b.dz+math.tan(math.radians(b.pitch))*(x-b.x)
        if top <= base+.45:
            surfaces.append(top)
        elif b.z<base+1.84:
            raise AssertionError(f"blocked by {b.label} at {x},{y},{base}")
    if not surfaces:
        raise AssertionError(f"no floor at {x},{y}")
    return max(surfaces)

def walk(points):
    base=0
    dist=0
    for (x,y),(xx,yy) in zip(points,points[1:]):
        length=math.hypot(xx-x,yy-y)
        dist+=length
        count=math.ceil(length/.25)
        for i in range(1,count+1):
            next_z=floor_at(x+(xx-x)*i/count,y+(yy-y)*i/count,base)
            if base-next_z>.46:
                raise AssertionError("drop on walking route")
            base=next_z
    return base,dist

class TestBaia(unittest.TestCase):
    def test_dimensions(self):
        for b in BLOCKS:
            self.assertIn(b.color,COLORS)
            self.assertGreater(min(b.dx,b.dy,b.dz),0)
            if b.solid:
                self.assertLessEqual(abs(b.x)+b.dx/2,175.01)
                self.assertLessEqual(abs(b.y)+b.dy/2,225.01)

    def test_barro_scene(self):
        # Decorative geometry is batched separately. No collider may disappear.
        self.assertEqual(279, sum(b.solid for b in BLOCKS))
        self.assertFalse(any(b.solid and b.label in SKIP for b in BLOCKS))
        self.assertTrue(set(REPLACE.values()) <= set(PALETTE))
        groups=batches(BLOCKS)
        self.assertEqual(groups,batches(BLOCKS))
        self.assertLess(len(groups),160)
        self.assertLess(sum(map(len,groups.values())),65000)
        for (mesh,colour,distance),pieces in groups.items():
            self.assertIn(colour,PALETTE)
            self.assertTrue(mesh=="Box" or (ROOT/"Content/Shadyport/Art/Barro"/("SM_"+mesh+".uasset")).is_file())
            self.assertTrue((ROOT/"Content/Shadyport/Art/Barro"/("M_"+colour+".uasset")).is_file())
            self.assertGreaterEqual(distance,0)
            for transform in pieces:
                self.assertTrue(all(map(math.isfinite,transform)))
                self.assertGreater(min(transform[3:6]),0)
        for model in ("Body","Wheel","Lid","Bag"):
            self.assertTrue((ROOT/"Content/Shadyport/Art/Mare"/("SM_Mare"+model+".uasset")).is_file())

    def test_practice(self):
        self.assertEqual(len(set(STARTS)),6)
        self.assertEqual(len(set(TARGETS)),6)
        for x,y,z,side in STARTS:
            self.assertEqual(floor_at(x,y,0),0)
            self.assertGreater(z,.92)
            for i in range(1,16):
                self.assertEqual(floor_at(x+i,y,0),0)

    def test_both_garages_and_two_deck_approaches(self):
        distances=[]
        for side in (-1,1):
            path=[(-137,side*115),(-102,side*115),(-102,0),(-38,0),(10,0)]
            top,d=walk(path)
            self.assertEqual(top,2)
            distances.append(d)
            full=path+[(11,side*18),(30,side*18),(40,side*16),(120,side*16),
                       (137,0),(167,0)]
            self.assertAlmostEqual(walk(full)[0],.08)
        self.assertAlmostEqual(*distances)

    def test_ramps(self):
        for y in (-8,8):
            self.assertEqual(walk([(-51,y),(-18,y)])[0],2)

    def test_sounds(self):
        output = ROOT / "output"
        output.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=output, prefix="baia-") as folder:
            cues=generate(folder)
            self.assertEqual([p.stem for p in cues],["Tap","Snap","Ping","Chime","Latch","Slide","Stone","Metal","Glass","Wood"])
            for p in cues:
                with wave.open(str(p),"rb") as sound:
                    self.assertEqual(sound.getframerate(),44100)
                    self.assertEqual(sound.getnchannels(),1)
                    self.assertTrue(any(sound.readframes(sound.getnframes())))

if __name__=="__main__":
    unittest.main()
