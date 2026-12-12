"""Cobertura dos modelos visuais de Foz usados pelas instâncias do Unreal."""
from math import dist
import unittest
from foz_circuito import foz, Geometry, route, examine
from foz_pecas import catalogo
from foz_vida import Ambiente, local, alcance
from foz_anel import retorno


class VidaTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.vida=Ambiente()
        cls.base=foz.build(cls.vida)
        cls.mods=cls.vida.modelos
        cls.kits=catalogo()

    def test_identidade(self):
        outra=Ambiente()
        foz.build(outra)
        self.assertEqual(self.mods,outra.modelos)
        self.assertEqual(self.vida.luzes,outra.luzes)
        self.assertTrue(set(self.mods)<=set(self.kits))
        for nome,m in self.kits.items():
            self.assertEqual(len(m.vertices),len(m.uv))
            self.assertEqual(len(m.vertices)%3,0)
            for i in range(0,len(m.vertices),3):
                a,b,c=m.vertices[i:i+3]
                self.assertGreater(min(dist(a,b),dist(b,c),dist(c,a)),.001,nome)
        self.assertLessEqual(len(self.kits),25)
        self.assertLess(sum(len(k.vertices)//3 for k in self.kits.values()),3500)

    def test_variedade(self):
        for i in range(5):
            self.assertGreater(len(self.mods["Janela"+str(i)]),25)
        self.assertGreater(len(self.mods["Correio"]),13)
        self.assertGreater(len(self.mods["Paragem"]),6)
        self.assertGreater(len(self.mods["Chamine"]),len(self.mods["Fumo"]))
        self.assertTrue(self.mods["Fumo"])
        altura={h for label,x,y,z,w,d,h,a in self.vida.lotes if label=="Casas da encosta"}
        self.assertGreater(len(altura),4)
        self.assertLessEqual(max(altura),8)

    def test_cidade_oficial(self):
        outra=Ambiente()
        grupos=foz.build(outra,jogavel=True)
        self.assertEqual(self.mods,outra.modelos)
        self.assertEqual(self.vida.luzes,outra.luzes)
        self.assertFalse(any(p.label=="Muralha" and p.y>0 for p in foz.nucleo()))
        self.assertFalse(any(p.label=="Baía" for p in foz.nucleo()))
        self.assertTrue(any(p.label=="Ferry" and p.solid for p in foz.nucleo()))
        self.assertEqual(sum(map(len,self.base.values())),
                         sum(map(len,grupos.values()))+sum(p.solid for p in foz.nucleo()))
        fisica={(forma,cor):lotes for (forma,cor,colide),lotes in grupos.items() if colide}
        self.assertNotIn(("Box","wave"),fisica)
        nodes=retorno(foz.port)
        geo=Geometry(fisica)
        erros=examine(geo,route(nodes),(-3.5,-2,0,2,3.5),"shale")
        erros+=examine(geo,[("Retorno",nodes)],tuple(range(-5,6)),"shale")
        self.assertFalse(erros,"\n".join(erros[:8]))

    def test_luzes(self):
        self.assertEqual(len(self.vida.luzes),len(self.mods["Poste"])+len(self.mods["Led"]))
        self.assertLessEqual(max(sum(dist(p[:3],q[:3])<78 for p in self.vida.luzes)
                                 for q in self.vida.luzes),10)
        for nome in self.mods:
            if nome not in ("Telha","Barro"):
                self.assertTrue(0<alcance(nome)<=250)

    def test_estradas_com_equipamento(self):
        # Inclui o volume envolvente, em coordenadas locais, de cada kit novo.
        grupos=dict(self.base)
        for nome,locais in self.mods.items():
            if nome=="Fumo":
                continue
            volumes=[]
            kit=self.kits[nome]
            caixas=kit.caixas if nome in ("Led","Poste") else (kit.vertices,)
            for vertices in caixas:
                bounds=list(zip(*vertices))
                u,v,t=((min(p)+max(p))/2 for p in bounds)
                sx,sy,sz=(max(p)-min(p) for p in bounds)
                for x,y,z,w,d,h,yaw,_,_ in locais:
                    volumes.append((*local(x,y,yaw)(u*w,v*d),z+t*h,w*sx,d*sy,h*sz,yaw,0,0))
            grupos["Box",nome]=volumes
        geo=Geometry(grupos)
        nodes=retorno(foz.port)
        erros=examine(geo,route(nodes),(-3.5,-2,0,2,3.5),"shale")
        erros+=examine(geo,[("Retorno",nodes)],tuple(range(-5,6)),"shale")
        self.assertFalse(erros,"\n".join(erros[:8]))

