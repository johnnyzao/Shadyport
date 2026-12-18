# Ícones das armas · cartões de saque 01 (estudo, não integrado)

Estes cartões partem dos 9 conceitos do Nano Banana (`output/concepts/icon_*.jpg`).
O gerador reprodutível fica em `Assets/Equipamento/Armas/Icones2D/gerar_cartoes.py` e as raridades e contagens em `armas.json`.

    python Assets/Equipamento/Armas/Icones2D/gerar_cartoes.py --preview .runtime/previews/shadyport-icones-armas-01

A preview tem de ser servida por HTTP local (por exemplo `python -m http.server` nesta pasta), porque o painel do browser não carrega ficheiros relativos em `file://`. No Chrome abre também diretamente.
Ligações diretas: `#<variação>/<arma>/<raridade>[/tamanhos|inventario|recorte]`, por exemplo `#sombra/awp/covert/inventario`, ou `#colecao`.

Raridades (da melhor para a pior): Lendária, Covert, Épica, Rara (azul), Incomum (verde), Comum (cinzento). O sniper existe em Lendária e Covert, os rifles (ak47, m4) também em Épica, as restantes armas nas seis. Ficheiros: `cartoes/<variação>/<arma>_<raridade>_q{256,128,64}.png` e `_t{256,128,64}.png`.

A Sombra foi aprovada pelo jogador como variação final (18/12/2026). As outras quatro do estudo (Saque, Vivo, Moldura, Raios) foram apagadas; o gerador ainda as recria com `--variantes todas`. Na Sombra, a lendária não tem halo: só muda a cor.

Por decidir: as contagens, o nome em português de «Covert» e os nomes das armas sem nome próprio (usps, ak47, superi_smg) ou com nome assinalado com «?».
