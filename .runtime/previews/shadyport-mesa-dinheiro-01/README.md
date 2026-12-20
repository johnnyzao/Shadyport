# Mesa do dinheiro · estudo 01

Estudo em Blender, por aprovar. Nada foi integrado no Unreal. Conceito Nano Banana do jogador em `conceito.png`. Sem créditos Tripo.

## Mesa
154 × 58 × 78 cm, origem no centro do chão, frente −Y no Blender. 6 712 triângulos, dois materiais (madeira e metal), mapas 2K BaseColor, Normal OpenGL e ORM. Blender 4.5.15. No Unreal, inverter o verde da normal uma vez.
A profundidade de 58 cm vem da câmara resolvida a partir do conceito. A mesa de cubos do jogo tem 34 cm. Na integração, manter a borda da frente em X = −17 e crescer para trás (centro em X = +12). Confirmar a folga atrás da mesa nos dois mapas.

## Dinheiro espalhado
Regra em `piramide.mjs`. Três pirâmides ao longo do tampo (x 0, −49 e +49 cm), de tijolos de 5 maços (50 000), os mesmos que a mão já transporta. Crescem em conjunto. As três ficam completas com 3, 15 e 42 tijolos: 150 000, 750 000 e 2 100 000. Os tijolos pousados não mudam de sítio e cada um assenta em quatro. O que não chega a 50 000 fica solto à frente, ao centro. O limite visual atual do jogo é 500 000.
Altura máxima 27 cm sobre o tampo. Extensão X ±72 cm, Y de −16,4 a +5,4 cm, com os maços soltos até −26,7.

## Pilha leve
`SM_CashBrick`: cinco maços numa peça de 60 triângulos e um material, com cor, normal e rugosidade cozidas a 1024 a partir do maço original. Na preview, a mesa cheia passa de 629 790 para 2 520 triângulos de dinheiro. O maço detalhado da preview já está reduzido a 2 999 triângulos. O resto abaixo de 50 000 continua em maços soltos detalhados.
No jogo, `SM_CashStack` já usa instâncias e Nanite, por isso o ganho real tem de ser medido no Unreal. Com a mesa cheia são 42 instâncias em vez de 210. Reproduzir com `tijolo.py`.

## Ficha de controlo
Origem das coordenadas no canto traseiro esquerdo do tampo, em mm.

| ID | Conceito | Técnica | Resultado |
|---|---|---|---|
| Forma | Pernas, travessas, barra em H, reforços, pés | Geometria, câmara do conceito sobreposta | Coincide, pés corrigidos |
| M01 | Anel queimado em 1247, 370, raio 104 | Máscara de cor e rugosidade | Presente a 100 % |
| M02–M07 | Seis golpes de faca entre x 238 e 480 | Cor, sulco e lábio na normal | Presentes |
| M08–M12 | Nódoas escuras | Cor e rugosidade | Presentes |
| Juntas | y 185 e 395 | Três tábuas separadas | Presentes |
| Tinta | Lascas nas arestas da frente, pés e reforços | Máscaras por posição, metal exposto | Presentes, salpicos a mais removidos |
| Verso e fundo | Não visíveis | Inferidos, desgaste mais leve | Por confirmar pelo jogador |

Diferenças: veio da madeira procedural, com desenho próprio, e topo um pouco mais claro sob a luz da preview do que no conceito.

## Verificação
Khronos sem erros nem avisos. `verificar.py` e `validar-materiais.py` passam. BLEND e GLB reabertos sem dependências externas. Regra testada de 0 a 2 100 000 em passos de 2 500. Página aberta em Chrome de desktop a partir do disco, sem erros.
Por validar no Unreal: materiais, colisão, alcance das mãos, rede de contactos e desempenho.
Fontes e scripts em `output/mesa-dinheiro/`. Desgaste base do metal com VibeTextureDesigner 0.1.0. three.js e fontes com as licenças incluídas.

## Alcance das mãos, por resolver na integração
A fila de trás fica a cerca de 73 cm em frente do ponto onde o jogador para (na mesa atual, 61). As pilhas das pontas ficam até 65 cm para o lado, e o código atual já faz o jogador andar de lado até à pilha escolhida (`Stand` em `ShadyportCashDesk.cpp`). Falta testar com estas posições.
