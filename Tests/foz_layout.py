"""Foz · offline checks for the study, independent of the UE binaries."""
from math import cos, dist, isclose, pi, radians, sin
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools"))
import foz
from baia import district


class FozTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.groups = foz.build()
        cls.parts = [p for group in cls.groups.values() for p in group]

    def test_layout(self):
        self.assertEqual(self.groups, foz.build())
        self.assertNotEqual(foz.MAP, "/Game/Shadyport/Maps/Baia")
        for (shape, color), parts in self.groups.items():
            self.assertIn(shape, ("Box", "Cylinder", "Sphere"))
            self.assertIn(color, foz.PALETTE)
            self.assertTrue(all(min(p[3:6]) > 0 for p in parts))

    def test_baia(self):
        for p in district():
            if p.solid and p.label not in ("Muralha", "Baía"):
                self.assertIn((p.x,p.y,p.z+p.dz/2,p.dx,p.dy,p.dz,0,p.pitch,0),self.parts)
        self.assertFalse(any(y > 224 and x == -14 and w == 322 and d == .8
                             for x,y,z,w,d,*_ in self.parts))

    def test_iron_bridge(self):
        roads = self.groups["Box","shale"]
        for height, span in [(4,180), (48,434)]:
            self.assertTrue(any(isclose(z+h/2,height) and (x,y,w,d,h)==(80,495,14,span,1.65) for x,y,z,w,d,h,*_ in roads))
        # Clear through both junctions at the top.
        self.assertFalse(any(x==73.2 and y==495 and z>48 and d>406
                             for x,y,z,w,d,*_ in self.parts))

    def test_river(self):
        from foz_douro import margem
        widths = [margem(x,2)-margem(x,1) for x in (-270,-110,80)]
        self.assertGreater(widths[0], widths[1])
        self.assertGreater(widths[1], widths[2])
        self.assertLess(abs(widths[2]-180),1)

    def test_harbour(self):
        from foz_marina import marina
        pieces = []
        marina(lambda *args, **kw: pieces.append((args,kw)))
        self.assertEqual(sum(a[0]=="Pontão" for a,k in pieces),6)
        for label in ("Farol sul","Molhe do Gancho","Molhe do Farol"):
            self.assertTrue(any(a[0]==label for a,k in pieces))

    def test_relief(self):
        from foz_arribas import relief, elevation
        self.assertEqual(set(relief()), {"leaf","terracotta","sand"})
        # The top is continuous on both sides of the canal, with no overturned
        # faces. The ridge on the seaward peninsula sits below the eastern hill.
        for a,b,c in relief()["leaf"]:
            self.assertLess((b[0]-a[0])*(c[1]-a[1])-(c[0]-a[0])*(b[1]-a[1]),0)
        self.assertGreater(elevation(383,53),elevation(-62,451))
        self.assertGreater(elevation(-62,451),elevation(-62,341)+22)
        self.assertGreater(elevation(383,53),elevation(383,260)+30)

    def test_channel(self):
        from foz_arribas import relief
        from foz_marina import marina
        pieces = []
        marina(lambda *args, **kw: pieces.append((args,kw)))
        path = [(-135,270),(143,270),(237,274),(279,281),(353,307),(381,311),
                (409,350),(407,406),(451,431),(527,440)]
        for a,b in zip(path,path[1:]):
            steps = round(dist(a,b)/4)
            for i in range(steps):
                x,y = (u+(v-u)*i/steps for u,v in zip(a,b))
                for (name,cx,cy,z,w,d,h,*_),props in pieces:
                    if z+h < -1.7 or z>1 or abs(cx-x)+abs(cy-y)>w+d+10:
                        continue
                    angle = radians(props.get("yaw",0))
                    u = (x-cx)*cos(angle)+(y-cy)*sin(angle)
                    v = (y-cy)*cos(angle)-(x-cx)*sin(angle)
                    if props.get("shape") == "Cylinder":
                        self.assertGreater((u/(w/2+3))**2+(v/(d/2+3))**2,1,(name,x,y))
                    else:
                        self.assertTrue(abs(u)>w/2+3 or abs(v)>d/2+3,(name,x,y))
                for faces in relief().values():
                    for p,q,r in faces:
                        if x<min(p[0],q[0],r[0]) or x>max(p[0],q[0],r[0]):
                            continue
                        edges = ((p,q),(q,r),(r,p))
                        self.assertTrue(any((v[0]-u[0])*(y-u[1])>(v[1]-u[1])*(x-u[0])
                                            for u,v in edges),(x,y))

    def test_main_route_clearance(self):
        """Check the centre of both decks and the lower route at 1.5 m."""
        from foz_douro import margem
        path = [(-101,y,5.5) for y in range(225,390)]
        path.extend((x,margem(x,i)+offset,5.5)
                    for x in range(-101,81) for i,offset in ((1,-14),(2,14)))
        path.extend((80,y,5.5) for y in range(395,600))
        path.extend((-101,y,5.5) for y in range(620,801))
        path.extend((-101-14*i/30,800+i,5.5) for i in range(31))
        path.extend((-115-i*100/280,830+i,5.5+6*sin(i*pi/182)) for i in range(183))
        path.extend((*foz.port(0,i),5.5) for i in range(75))
        path.extend((80,y,49.5) for y in range(285,706))
        for (shape,color), parts in self.groups.items():
            for x,y,z,w,d,h,a,b,r in parts:
                ca,sa,cb,sb = cos(radians(a)),sin(radians(a)),cos(radians(b)),sin(radians(b))
                self.assertEqual(r,0)
                for px,py,pz in path:
                    if abs(px-x)+abs(py-y)>w+d+h or abs(pz-z)>(abs(sb)*w+abs(cb)*h)/2:
                        continue
                    u,v = (px-x)*ca+(py-y)*sa,(py-y)*ca-(px-x)*sa
                    xx,yy,zz = 2*(u*cb+(pz-z)*sb)/w, 2*v/d, 2*((pz-z)*cb-u*sb)/h
                    if max(abs(xx),abs(yy),abs(zz))>1:
                        continue
                    if shape=="Cylinder" and xx**2+yy**2>1:
                        continue
                    if shape=="Sphere" and xx**2+yy**2+zz**2>1:
                        continue
                    self.fail((px,py,pz,shape,color,x,y,z))

    def test_marina_bridge(self):
        start = (-115,830,4)
        end = (*foz.port(0,0),4)
        pieces = []
        for x,y,z,w,d,h,yaw,pitch,_ in self.groups["Box","shale"]:
            if isclose(yaw,90+foz.HEADING) and d==14 and h==2:
                axis = (cos(radians(yaw))*cos(radians(pitch)),
                        sin(radians(yaw))*cos(radians(pitch)),sin(radians(pitch)))
                pieces.append([tuple(c+u*(w-.05)*s/2 for c,u in zip((x,y,z+1),axis))
                               for s in (-1,1)])
        self.assertEqual(len(pieces),10)
        for a,b in pieces:
            self.assertLess(dist(start,a),.001)
            start=b
        self.assertLess(dist(start,end),.001)
        self.assertTrue(any(dist((x,y),foz.port(0,25))<.001 and
                            isclose(z+h/2,4) and w==14 and d==50
                            for x,y,z,w,d,h,*_ in self.parts))


if __name__ == "__main__":
    unittest.main()

