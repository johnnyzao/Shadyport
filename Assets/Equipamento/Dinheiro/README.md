# Maço de dinheiro

O jogador forneceu o GLB Tripo `cash stack 3d model.glb`, preservado como `Cash.glb`. Licença não indicada. SHA-256 `AD9BA52E467AE06C91C892A92B8AF5ECFB16EC2A716A9218E83FCC7E31B67CFA`. O original mede 1 × 0,273083 × 0,431363 m em glTF, Y vertical. Não usa meshopt.

| Peça | Ligação e movimento | Pivô e contacto | Material e face exposta |
|---|---|---|---|
| Notas | Raiz rígida, desloca-se o maço completo | Centro da base, extremos X para as mãos | Papel impresso, verso visível ao levantar |
| Cinta | Fixa às notas, sem troca ou abertura | Mesmo pivô, contacto com mesa e pilha | Papel laranja no atlas, contorno visível nos dois lados |

A malha conserva as UV do Tripo e o detalhe das folhas. A cinta não tem movimento ou acabamento independente. Um maço mede 15 × 7 × 1,8 cm em XYZ, Z vertical. Cada grupo de cinco mede 9 cm de altura. Usar instâncias da mesma malha com origem no centro da base.

## Reprodução

Na raiz do projeto, correr `blender -b --factory-startup --python-exit-code 1 -P Assets/Equipamento/Dinheiro/finish_cash.py` com Blender 4.5. O script grava o editável, o FBX e os três mapas PNG 2K a partir dos originais 4K. A rugosidade passa a 0,64 + 0,32 G e B fica a zero para o papel. A normal é OpenGL no Blender e o importador inverte o verde no Unreal.

Em seguida, passar o caminho absoluto de `import_cash.py` a `-run=pythonscript -script=<ficheiro>` no UnrealEditor-Cmd com os parâmetros de lote do projeto e a fila `python Tools/Testar.py -n 1 --`. Destino `/Game/Shadyport/Equipamento/Dinheiro/SM_CashStack`, material `M_CashStack`, Nanite e geração de colisão simples.

## Verificação

Blender 4.5.15. O original tem 22 970 triângulos. A soldadura a 1 µm remove cinco faces degeneradas ou coincidentes. A reabertura do FBX confirma 22 965 triângulos e 15 × 7 × 1,8 cm. O editável reaberto contém os três mapas a 2048 × 2048. A inspeção das seis faces e duas diagonais está em `output/cash-hd/`. A superfície original inclui folhas sobrepostas, três ilhas adicionais perto do topo, 1 244 arestas de fronteira e 108 com mais de duas faces. Não se fecharam estes contornos automaticamente. Não usar como volume estanque de colisão.

Falta confirmar o aspeto no motor, incluindo contacto com a mesa, repetição, pega e transições de distância.

A importação por commandlet no Unreal 5.9 terminou com código 0 e `CASH_IMPORT PASS` em `output/cash-hd/import.log`. Material confirmado, Nanite ativo e limites de (−7,5, −3,5, 0) até (7,5, 3,5, 1,8) cm. O motor reportou 2 595 triângulos para a malha de recurso no LOD 0. O FBX de origem mantém os 22 965 triângulos.
