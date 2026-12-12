"""Checks for the village and the waterfall on Ilha do Meio."""
from math import cos, radians, sin
from pathlib import Path
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"Tools"))
from foz import port
from foz_aldeia import agua, RIBEIRO
from foz_anel import travessia,ilha
from foz_circuito import ground_height


class VillageTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.parts=[]
        travessia(lambda *a,**kw: cls.parts.append((a,kw)),lambda *a:None,port)
        cls.terrain=[tri for faces in ilha().values() for tri in faces]

    def test_house_footings(self):
        houses=[(a,k) for a,k in self.parts if a[0]=="Casa da ilha"]
        self.assertEqual(len(houses),13)
        for (_,x,y,z,w,d,h,color),props in houses:
            a=radians(props["yaw"])
            for dx in (-w/2,w/2):
                for dy in (-d/2,d/2):
                    ground=ground_height(self.terrain,x+dx*cos(a)-dy*sin(a),y+dx*sin(a)+dy*cos(a))
                    self.assertIsNotNone(ground)
                    self.assertTrue(0<ground<=z)
        for label in ("Chaminé","Porta","Soco"):
            self.assertEqual(sum(a[0]==label for a,k in self.parts),len(houses))

    def test_directional_signs(self):
        panels=[(a,k) for a,k in self.parts if a[0].endswith(" · face")]
        self.assertEqual(len(panels),2)
        for (name,x,y,z,*_),props in panels:
            # The normal of the front is local +Y. Arrival from Porto is
            # along +Y so the Marina sign needs to face the opposing direction.
            self.assertIn(name,("MARINA · face","PORTO · face"))
            self.assertGreater(cos(radians(props["yaw"]))*(-1 if name.startswith("MARINA") else 1),.95)
            self.assertGreater(z,7)

    def test_cascade(self):
        self.assertGreater(RIBEIRO[0][2],22)
        self.assertLess(RIBEIRO[-1][2],-1.6)
        for a,b in zip(RIBEIRO,RIBEIRO[1:]):
            self.assertLess(b[2],a[2])
            self.assertLess(b[0],a[0])
        for face in agua():
            for (x,y,z),(across,downstream) in face:
                ground=ground_height(self.terrain,x,y)
                if ground is not None:
                    self.assertGreater(z,ground,(x,y,z,ground))
                self.assertGreaterEqual(downstream,0)
                self.assertLessEqual(abs(across),7)


if __name__=="__main__":
    unittest.main()
