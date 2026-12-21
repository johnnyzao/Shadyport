"""Monta a interface do estudo de impactos a partir da galeria Lambda."""

import json
from pathlib import Path
import re
from shutil import copyfile


BASE = Path(__file__).resolve().with_name("Gallery")
PROPOSTAS = {
    "direto": ("Seco", "Fibra e rasgo curto"),
    "cinema": ("Peso", "Pancada grave e cauda de sala"),
    "arcade": ("Corte", "Corte rápido e ressalto"),
    "pop": ("Crosta", "Quebra granular e estalo"),
    "neon": ("Pulso", "Textura elétrica e grave curto"),
    "anterior": ("Anterior", "Impactos do Estalo na primeira galeria Lambda"),
}
FOCO = """
#duo{display:grid;grid-template-columns:1fr 1fr 1.15fr;align-items:end;gap:8px;
 margin-top:12px;padding:8px 10px 10px;background:#e8ebe4;border-radius:9px}
#duo label{font-size:12px;font-weight:600;min-width:0}
#duo select{display:block;width:100%;margin-top:4px;padding:4px 3px;border:1px solid #bcc4be;
 color:var(--ink);border-radius:5px;background:#fff;font:inherit;font-size:13px;height:30px}
#duo button{background:var(--ink);color:#fff;border-radius:6px;gap:4px;height:30px;font-size:13px;
 font-weight:700;justify-content:center;white-space:nowrap}
#duo button svg {width:14px}
#duo button[data-running]{background:#923718}
@media(min-width:901px) and (max-height:740px){
 #duo{margin-top:7px;padding:5px 7px 7px}
 #sound{justify-content:safe center;overflow-y:auto}
}
@media(max-width:375px){#duo{gap:4px;padding:6px}}
#compare {
  background: var(--ink);
  color: #fff;
  border-radius: 6px;
  padding-inline: 8px;
  white-space: nowrap;
}
#compare[data-running] { background: #a73514; color: #fff; }
#materials .impact-zone {
  border-color: #9c533e;
  font-weight: 700;
}
#materials .impact-zone.selected { background: #923718; color: #fff; }
#tone { margin-bottom: 0; min-height: 1.23em; }
#impact-actions { margin-top: clamp(10px, 2vh, 23px); }
#solo[aria-pressed=true] {
  background: var(--ink);
  color: #fff;
  border-radius: 6px;
  padding-inline: 8px;
}
#playlist button { grid-template-columns: 41px 63px minmax(0, 1fr) 16px; }
@media (max-width: 415px) {
  #playlist button { grid-template-columns: 31px 48px minmax(0, 1fr) 14px; }
}
"""


def trocar(fonte: str, original: str, novo: str) -> str:
    """Falha cedo se a galeria base mudar o ponto de integração."""
    if fonte.count(original) != 1:
        raise ValueError(f"O modelo da galeria mudou junto a {original[:72]!r}")
    return fonte.replace(original, novo, 1)


def preparar_html(fonte: str, propostas=PROPOSTAS) -> str:
    trocas = [
        ("FUGA · Lambda · Doca 07", "FUGA · Impactos · Doca 07"),
        ("<small>Lambda · 07</small>", "<small>Impactos</small>"),
        ('aria-label="Estúdio de som"', 'aria-label="Estudo de impactos"'),
        ("<small>Mistura</small>", "<small>Impactos</small>"),
        ("Ouvir a mesma ação nas cinco misturas", "Ouvir a mesma zona nas cinco propostas"),
        ('aria-label="Comparar misturas"', 'aria-label="Pares de impactos"'),
        ("Impacto seco, metal e tecido em primeiro plano.", "Fibra e rasgo curto"),
        ("<small>Contacto</small>", "<small>Zona de impacto</small>"),
        ('id="solo" disabled', 'id="solo" aria-pressed="false" disabled'),
        ("Compensa a diferença de intensidade entre a versão anterior e as novas",
         "Iguala a intensidade dos impactos para comparar as texturas"),
        ("Escolhe um modelo para comparar os disparos, os impactos e a recarga.",
         "Escolhe um modelo para testar os impactos com o seu disparo Estalo."),
        ("Lambda   /   Vaga", "Impactos   /   Vaga"),
        ("Cinco sons em 25 s", "Cinco pares em 25 s"),
        ("Em cada trecho ouves um disparo, dois acertos no manequim (corpo e cabeça), o som da cabeça isolado e a recarga.",
         "Cada trecho começa com a cabeça e o corpo isolados. "
         "Depois ouves cada impacto com o disparo Estalo e uma sequência de corpo e cabeça."),
        ("FUGA · Lambda</small>", "FUGA · Impactos</small>"),
        (
            "Escolhe uma mistura para repetir a mesma ação e tomada. Em <strong>Comparar 5</strong> ouves a mesma ação nas cinco misturas. Com <strong>V</strong> passas à seguinte. Para ouvir só a resposta do manequim usa <strong>Isolar impacto</strong>. A opção Anterior recupera a mistura Direto de Ecos 07.",
            "Os disparos e as recargas usam o Estalo nas sete armas. Cada proposta troca os impactos de cabeça e corpo. "
            "Escolhe uma zona e usa <strong>Comparar 5</strong> para ouvir a mesma tomada em sequência. "
            "<strong>Isolar impacto</strong> alterna entre o som do contacto sozinho e o som com o disparo. "
            "Com <strong>V</strong> passas à proposta seguinte. "
            "<strong>Anterior</strong> recupera os impactos originais do Estalo.",
        ),
    ]
    for original, novo in trocas:
        fonte = trocar(fonte, original, novo)
    acoes = ('<div class="strip"><small>Ações</small><button id="demo" data-icon="play">'
             'Ouvir tudo</button></div>\n<div id="gestures"></div>')
    zonas = ('<div class="strip contact"><small>Zona de impacto</small>'
             '<button id="solo" aria-pressed="false" disabled>Isolar impacto</button></div>\n'
             '<div id="materials" role="group" aria-label="Superfície de contacto"></div>')
    fonte = trocar(fonte, acoes + "\n" + zonas,
                   zonas + "\n" + acoes.replace('class="strip"', 'class="strip" id="impact-actions"', 1))
    opcoes = "".join(f'<option value="{chave}">{nome}</option>'
                     for chave, (nome, _) in propostas.items())
    duo = (f'<div id="duo"><label>Cabeça<select id="chooseHead">{opcoes}</select></label>'
           f'<label>Corpo<select id="chooseBody">{opcoes}</select></label>'
           '<button id="pair" data-icon="play" title="Ouvir cabeça e depois corpo">Ouvir par</button></div>')
    fonte = trocar(fonte, zonas, zonas + "\n" + duo)
    for chave, (nome, _) in propostas.items():
        botao = re.compile(r'(<button data-v="' + chave + r'">)[^<]*(</button>)')
        fonte, total = botao.subn(r"\g<1>" + nome + r"\2", fonte)
        if total != 1:
            raise ValueError(f"Falta o botão da proposta {chave!r}")
    if fonte.count("Lambda-25s.wav") != 2:
        raise ValueError("A galeria base já não liga as duas ações ao mesmo WAV")
    return fonte.replace("Lambda-25s.wav", "Impacts-25s.wav")


def preparar_js(fonte: str, propostas=PROPOSTAS) -> str:
    descricoes = json.dumps({chave: desc for chave, (_, desc) in propostas.items()},
                           ensure_ascii=False)
    fonte, total = re.subn(r"^const diffs=.*$", "const diffs=" + descricoes, fonte, flags=re.M)
    if total != 1:
        raise ValueError("Falta a descrição das misturas na galeria base")
    trocas = [
        ("function interrupt(){", """function interrupt(){
 if($('pair').dataset.running){$('pair').innerHTML=svg('play')+'Ouvir par';delete $('pair').dataset.running}"""),
        ("const compare=opts.compare||queue[0]?.[2]\n   const b=$(compare?'compare':'demo')",
         """const duo=opts.duo||queue[0]?.[4]
   const compare=!duo&&(opts.compare||queue[0]?.[2])
   const b=$(duo?'pair':compare?'compare':'demo')"""),
        ("const compare=!!remain[0][2],btn=$(compare?'compare':'demo')",
         """const duo=remain[0][4],compare=!duo&&!!remain[0][2],btn=$(duo?'pair':compare?'compare':'demo')"""),
        ("launch(g,{rest,isolated:iso,compare})","launch(g,{rest,isolated:iso,compare,duo})"),
        ("$('compare').onclick=()=>{", """$('chooseBody').value='cinema'
$('chooseBody').onchange=$('chooseHead').onchange=stop
$('pair').onclick=()=>{
 if($('pair').dataset.running){stop();return}
 loop=false;toggle('repeat',false)
 version=$('chooseHead').value;surface=2
 launch(0,{duo:true,isolated:solo,rest:[[0,3,$('chooseBody').value,solo,true]]})
}
$('compare').onclick=()=>{"""),
        ("a.download='FUGA-Lambda-'+version+'.zip'",
         "a.download='FUGA-Impactos-'+mixTitle()+'.zip'"),
        ("a.querySelector('span').textContent='WAV · '+Object.keys(BANK[version]).length",
         "a.querySelector('span').textContent='WAV · '+mixTitle()"),
        ("index=(i+items.length)%items.length;solo=false",
         "index=(i+items.length)%items.length"),
        ("function change(key){stop();solo=false;", "function change(key){stop();"),
        ("  surface=mannequinAt(e)||surface\n  launch(0)",
         "  ouvirZona(mannequinAt(e)||surface)"),
        ("if(k==='v'){version=mixes[(mixes.indexOf(version)+1)%5];launch(gesture,{isolated:solo});return}",
         "if(k==='v'){ouvirProposta(mixes[(mixes.indexOf(version)+1)%5]);return}"),
        ("if(k==='h'||k==='c'){surface=k==='h'?2:3;launch(0,{hold:true});return}",
         "if(k==='h'||k==='c'){ouvirZona(k==='h'?2:3);return}"),
        ("let version='direto',gesture=0,surface=2,solo=false,take=0",
         "let version='direto',gesture=0,surface=2,solo=false,take=0\n"
         "let zonaComparada=2\n"
         "const eZonaDoManequim=zona=>zona===2||zona===3\n"
         "function ouvirZona(zona){\n"
         " surface=zona\n"
         " launch(0,{isolated:solo,hold:true})\n"
         "}\n"
         "function ouvirProposta(mistura){\n"
         " version=mistura\n"
         " launch(gesture,{isolated:solo,hold:true})\n"
         "}"),
        (" b.onclick=()=>{surface=i;launch(0,{hold:true})}",
         " b.classList.toggle('impact-zone',eZonaDoManequim(i))\n"
         " b.onclick=()=>ouvirZona(i)"),
        (" $('tone').textContent=diffs[version];updateLink()",
         " updateLink()"),
        (" $('tone').textContent=version==='anterior'&&surface&&!hasContact()&&!gesture?'Sem impacto anterior para esta zona. Ouves só o disparo.':diffs[version]",
         " $('solo').setAttribute('aria-pressed',String(solo))\n"
         " $('solo').title=solo?'Ouvir impacto com disparo':'Ouvir só o impacto'\n"
         " $('tone').textContent=diffs[version]"),
        (" gesture=i;solo=!!opts.isolated\n  if(!hasContact()||i===1)solo=false",
         " gesture=i;solo=!!opts.isolated\n"
         "  if(i===0&&eZonaDoManequim(surface))zonaComparada=surface\n"
         "  if(!hasContact()||i===1)solo=false"),
        (" launch(gesture,{compare:true,isolated:solo,rest:mixes.slice(1).map(m=>[gesture,surface,m,solo])})",
         " surface=zonaComparada\n"
         " launch(0,{compare:true,isolated:solo,rest:mixes.slice(1).map(m=>[0,surface,m,solo])})"),
        ("$('solo').onclick=()=>{if(hasContact())launch(0,{isolated:true,hold:true})}",
         "$('solo').onclick=()=>{if(hasContact())launch(0,{isolated:!solo,hold:true})}"),
        ("""document.querySelectorAll('[data-v]').forEach(b=>b.onclick=()=>{
 version=b.dataset.v
 launch(gesture,{isolated:solo&&surface!==0,hold:true})
})""",
         "document.querySelectorAll('[data-v]').forEach(b=>b.onclick=()=>ouvirProposta(b.dataset.v))"),
        ("+['Metal e vidro','Graves e eco','Duas notas','Salto de tom','Energia elétrica'][i]+",
         "+diffs[mix]+"),
        (" version=mixes[sampleIndex()];reel.pause();$('listen').close();surface=2;take=0;launch(0)",
         " version=mixes[sampleIndex()]\n reel.pause();$('listen').close();ouvirZona(zonaComparada)"),
    ]
    for original, novo in trocas:
        fonte = trocar(fonte, original, novo)
    return fonte


def montar(out: Path, propostas=PROPOSTAS) -> None:
    out.mkdir(parents=True, exist_ok=True)
    for name, preparar in (("index.html", preparar_html), ("gallery.js", preparar_js)):
        fonte = (BASE / name).read_text(encoding="utf-8-sig")
        (out / name).write_text(preparar(fonte, propostas), encoding="utf-8")
    copyfile(BASE / "sound.css", out / "sound.css")
    estilos = (BASE / "echoes.css").read_text(encoding="utf-8-sig")
    (out / "echoes.css").write_text(estilos + FOCO, encoding="utf-8")
