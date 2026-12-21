# Mesa do dinheiro

Conceito Nano Banana do jogador (`concept.png`), modelado em Blender 4.5.15 sem créditos Tripo. Aprovado pelo jogador a 20 de dezembro de 2026.

| Peça | Medidas | Malha | Unreal |
|---|---|---|---|
| `SM_MesaDinheiro` | 154 × 58 × 78 cm, pivô no chão | 6 712 triângulos, madeira e metal, mapas 2K | Nanite, cinco caixas de colisão (tampo e pernas) |
| `SM_CashBrick` | pilha de 5 maços, 15 × 7 × 9 cm, pivô na base | 60 triângulos, mapas 1K cozidos de `SM_CashStack` | Instâncias, sem colisão |

Destino `/Game/Shadyport/Equipamento/Dinheiro`. Normais OpenGL, verde invertido uma vez no importador.

## Reproduzir
1. `blender -b --factory-startup --python-exit-code 1 -P Assets/Equipment/CashTable/export_table.py`
2. `import_table.py` com UnrealEditor-Cmd `-run=pythonscript`, pela fila `python Tools/Testar.py -n 1 --`. Termina com `CASH_TABLE_IMPORT PASS`.
3. `sources/` guarda os scripts de construção. Foram corridos em `output/mesa-dinheiro/` e usam caminhos dessa pasta. `build-rule.mjs` gera a tabela de `ShadyportCashRules.h` a partir de `pyramid.mjs`.

## No jogo
Só na TestZone, com admin. Nasce com 2 100 000 em três pirâmides de 14 pilhas. Retira-se sempre a última pilha colocada. Na integração o dinheiro ficou 3 cm mais perto do jogador do que na preview aprovada.

## Verificação
`Tests/CashRules.cpp` (apoio, sobreposição e conservação) e `Tests/cash_cycle.py --capture` passam no Unreal 5.9 em Development, duas vezes seguidas. Capturas vistas com a mesa cheia, a meio e vazia.
Por verificar: contacto da mão com o gesto novo e ganho de desempenho da pilha leve. O maço solto e o da mão saem cinzentos até `M_CashStack` receber a permissão para instâncias.
