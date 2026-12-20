"""Passa os sítios do jogo das plantas Porto/Gaia e Marina para C++. Uso: python Tools/dados_porto_gaia.py"""
import json
from pathlib import Path
raiz = Path(__file__).resolve().parents[1]
pose = lambda q: f'{q["x"]:.3f},{q["y"]:.3f},{q["z"]:.3f},{(q["yaw"]+180)%360-180:.3f}'
CIDADES = {  # pasta: (prefixo, sítios que ficam no outro mapa, lojas e cais)
    "PortoGaia":("Twin",{8,10,14,27,34},2),
    "Marina":("Marina",{7,9,13},1),
}
L = ["// Gerado por Tools/dados_porto_gaia.py a partir de Assets/Mapas/*/planta.json. Metros e graus.",
     "struct FCitySite { int32 Id; double X,Y,Z,Yaw; };"]
for pasta,(nome,fora,balcoes) in CIDADES.items():
    jogo = json.loads((raiz/"Assets/Mapas"/pasta/"planta.json").read_text(encoding="utf-8"))["jogo"]
    ids = [s["id"] for s in jogo["sitios"]]
    assert sorted(ids)==[i for i in range(37) if not 15<=i<=24 and i not in fora],(pasta,sorted(ids))
    assert [len(jogo[k]) for k in ("entradas","caixas","paragens","lojas","cais")]==[8,10,5,balcoes,balcoes]
    L += ["",f"inline constexpr ShadyportBahia::FEntry {nome}Entries[]={{"]
    for e in jogo["entradas"]:
        c = jogo["caixas"][e["caixa"]]
        L.append(f'    {{TEXT("{e["nome"]}"),{e["x"]:.2f},{e["y"]:.2f},{e["z"]:.2f},{e["yaw"]},{c["x"]:.2f},{c["y"]:.2f},{c["z"]:.2f}}},')
    L += ["};",f"inline constexpr int32 {nome}Ids[]={{"+",".join(str(e["id"]) for e in jogo["entradas"])+"};",f"inline constexpr ShadyportBahia::FEntry {nome}Loot[]={{"]
    L += [f'    {{TEXT("{c["nome"]}"),{c["x"]:.2f},{c["y"]:.2f},{c["z"]:.2f},0,{c["x"]:.2f},{c["y"]:.2f},{c["z"]:.2f}}},' for c in jogo["caixas"]]
    L += ["};",f"inline constexpr FCitySite {nome}Sites[]={{"]
    L += [f'    {{{s["id"]},{pose(s)}}}, // {s["nome"]}' for s in sorted(jogo["sitios"],key=lambda s:s["id"])]
    L.append("};")
    for parte,k in (("Shops","lojas"),("Quays","cais"),("Parking","paragens")):
        L += [f"inline constexpr FCitySite {nome}{parte}[]={{"]+[f"    {{{i},{pose(q)}}}," for i,q in enumerate(jogo[k])]+["};"]
destino = raiz/"Source/Shadyport/Gameplay/ShadyportTwinData.h"
destino.write_text("\n".join(L)+"\n",encoding="utf-8",newline="\n")
print(destino.relative_to(raiz),len(L),"linhas")
