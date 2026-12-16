"""Draw the development plan from the collision layout, in the same orientation as the HUD."""
from pathlib import Path
from baia import district, STARTS

DEST = Path(__file__).resolve().parents[1] / "Docs" / "Baia.svg"

def render():
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1240" height="900" viewBox="0 0 1240 900">',
           '<title>Shadyport · Baía da Maré · Planta de desenvolvimento</title>',
           '<rect width="1240" height="900" fill="#101c29"/>',
           '<g fill="#eaf4ef" font-family="Segoe UI, sans-serif">']
    def label(x,y,t,size=16,c="#eaf4ef",w=500):
        svg.append(f'<text x="{x}" y="{y}" fill="{c}" font-weight="{w}" font-size="{size}">{t}</text>')
    def rect(x,y,w,h,c):
        svg.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{c}"/>')
    def coords(x,y):
        return 490+2*y,475+2*x
    def dot(x,y,c,r):
        x,y=coords(x,y)
        svg.append(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" stroke="#0d1925" stroke-width="2"/>')
    def route(points,color):
        line=" ".join("%s,%s"%coords(*p) for p in points)
        svg.append(f'<polyline points="{line}" fill="none" stroke="{color}" stroke-width="4" stroke-linejoin="round" stroke-dasharray="9 6"/>')
    mint,coral,gold,gray="#62f3ce","#ff927b","#ffdc51","#a4bcce"
    label(40,56,"Shadyport",36,mint,800)
    label(170,56,"Baía da Maré",34,"#ffffff",600)
    label(42,91,"PLANTA DE DESENVOLVIMENTO    /    450 × 350 m    /    NORTE ↑",15,gray)
    label(965,55,"BAÍA ABERTA",22,"#fff2dc",700)
    label(965,85,"A pé e de carro",16,gray)
    rect(31,116,918,718,"#174563")
    for b in district():
        if not b.solid: continue
        x,y=coords(b.x-b.dx/2,b.y-b.dy/2)
        color={"Baixa":"#253748","Quarteirão":"#64798b","Telhado":"#506679",
               "Cobertura":"#344c62","Largo":"#718497","Câmbio":"#8495a6",
               "Varanda":"#bf9552","Convés":"#39bfa9","Mercado do peixe":"#657988",
               "Alpendre do mercado":"#506679"}.get(b.label,"#8395a1")
        rect(x,y,b.dy*2,b.dx*2,color)
    for side,color in [(-1,mint),(1,coral)]:
        route([(-137,side*115),(-102,side*115),(-102,0),(-38,0),(10,0)],color)
        route([(10,0),(11,side*18),(30,side*18),(40,side*16),(120,side*16),(137,0),(167,0)],color)
    for x,y,z,side in STARTS:
        dot(x,y,mint if side<0 else coral,3.8)
    dot(10,0,gold,9)
    dot(167,0,mint,7)
    label(162,181,"GARAGEM POENTE",14,mint,700)
    label(665,181,"GARAGEM NASCENTE",14,coral,700)
    label(516,444,"Casa de câmbio",14)
    label(514,488,"Varanda",14,gold,700)
    label(535,654,"Mercado",15)
    label(517,752,"Cais",14)
    label(543,818,"Ferry",15,mint,700)
    label(966,161,"01    GARAGENS",16,mint,700)
    label(966,193,"Acesso aos veículos.",15)
    label(966,218,"F para entrar e sair.",15)
    label(966,292,"02    BAIXA",16,gold,700)
    label(966,324,"Sobe ao largo pelas",15)
    label(966,349,"escadas ou pelas rampas.",15)
    label(966,374,"Consulta a carta com M.",15)
    label(966,448,"03    MERCADO",16,coral,700)
    label(966,480,"Contorna o mercado por",15)
    label(966,505,"qualquer um dos lados.",15)
    label(966,579,"04    CAIS",16,mint,700)
    label(966,611,"Entrega o saque na faixa",15)
    label(966,636,"marcada ou no balcão.",15)
    label(966,740,"V para lançar a mala.",14,gray)
    label(966,763,"X abre a bagageira.",14,gray)
    label(966,786,"Esc abre as definições.",14,gray)
    rect(40,857,100,4,mint)
    label(153,865,"50 m",14,gray)
    label(665,865,"Shadyport   /   PROTÓTIPO  0.3",14,gray)
    svg.append("</g></svg>")
    DEST.parent.mkdir(exist_ok=True)
    DEST.write_text("\n".join(svg)+"\n", encoding="utf-8")

if __name__=="__main__":
    render()
