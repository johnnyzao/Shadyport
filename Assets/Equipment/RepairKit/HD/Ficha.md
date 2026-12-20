# RepairKit v3 · Controlo de materiais 2.1
Origem no canto superior esquerdo do PNG de 1376 × 768. Medidas em píxeis da referência. As coordenadas e os traços individuais estão na receita marcas.py. Recortes · Vista inicial. Um conjunto, 322 mm com rebordo, chave de 240 mm. Distância simulada de 2 m. Verso e base inferidos na v2, sem novas marcas nessas zonas.

|ID|Posição e sentido|Extensão, largura, intensidade|Leitura|Máscara e canais|
|---|---|---|---|---|
|A|À direita do fecho direito, de 1110,358 para 1153,366|Grupo de 4 traços quase horizontais, 13–44 × 1, claros e descontínuos|100%|Fricção, cor, normal e rugosidade|
|B|Acima de A, de 1086,342 a 1144,320|Pontuações e dois traços de 4–7 × 1, fracos|macro|Fricção ligeira|
|C|Frente inferior, 936,504 a 967,467 e 968,488 a 983,456|Dois arcos ascendentes, 35–49 × 1, claros|100%|Risco superficial em esmalte|
|D|Junta esquerda, 327–390, y 303–315|Duas fiadas interrompidas, 2–19 × 1–2, contraste alto|100%|Lascas de tinta e aço|
|E|Junta direita, 1137–1167, y 239–257|Pequenas ilhas em dois níveis, 2–12 × 1–2|100%|Lascas de tinta e aço|
|F|Canto inferior esquerdo, 333–407, y 505–518 e ponto 365,550|Bordo raspado irregular, 1–2 de largura e uma picada|100% e macro|Lascas na sapata|
|G|Canto direito, 1100,482 e bordo a 1151,437|Traços muito curtos, 2–7 × 1|macro|Fricção de aresta|
|H|Nervura esquerda, 387,232|Uma pequena picada, 2 × 3|macro|Depressão e esmalte ferido|
|I|Extremo do cabo, 204,663 e 204,708|Duas mossas escuras de 2–4 × 2|macro|Polímero, sem metal|
|J|Símbolo, descontinuidades nas mandíbulas e travessa|Pequenas falhas de 1–5 px já no recorte da v2|macro|Preservar recorte|
|K|Patilhas, curva de tinta coral|Faixa irregular já presente em ambas|100%|Preservar máscara existente|
|L|Restante chapa, pega, fechos, anéis, haste, virola e ponta|Sem danos adicionais inequívocos. Reflexos e grão excluídos|100% e macro|Preservar v2 fora das máscaras|

## Comparação com a base

PNG, v2 e v3 a 100% · Chave a 100% · Ensaio antes da correção · Frente revista

|ID|Evolução da v2 para a v3 face ao PNG|Comparação a 200% e 400%|
|---|---|---|
|A|Recuperei os riscos exteriores do painel com trajetórias distintas e pequenas interrupções.|200% · 400%|
|B|Pontuações recuperadas, mantidas discretas como no PNG.|200% · 400%|
|C|Dois arcos separados onde a frente estava lisa. A redução a 2K suaviza as interrupções.|200% · 400%|
|D|Faltavam fragmentos claros no extremo esquerdo. Reforcei a leitura sobre os dois lábios.|200% · 400%|
|E|Reaparecem lascas curtas junto ao extremo direito, sem alterar a linha inteira.|200% · 400%|
|F|A faixa inicial refletia como uma linha contínua. Reduzi a força e interrompi a máscara no bordo.|200% · 400%|
|G|Fricção localizada no contorno. O brilho da curva já existia na v2.|200% · 400%|
|H|Picada isolada na curva da nervura. A posição é aproximada por causa da curvatura.|200% · 400%|
|I|Duas mossas no polímero. Atenuei o contraste da primeira versão.|200% · 400%|
|J|Mantive o recorte com falhas já presentes. Sem nova tinta.|200% · 400%|
|K|Mantive a irregularidade do banho coral e as peças de aço.|200% · 400%|
|L|Nada mudou nos restantes píxeis. Permanecem o grão da pega e dos três anéis, aço escovado e reflexo da chapa.|200% · 400%|

## Resultado das três passagens

1. A construção da v2 foi preservada. Perfil neutro e verso neutro. O [comparador](comparar-geometria.log) confirmou malhas, índices, UV, normais, tangentes, pivôs, transformações, nós e cenas idênticos. Os 30 blocos binários sem imagens permaneceram iguais byte a byte.
2. Reutilizei o atlas e os mapas VTD da v2, incluindo posição, curvatura, oclusão, material e máscara de lascas. As nove máscaras A–I são independentes da geração de desgaste da v2. Mantive a oclusão. As lascas D–F alteram metalicidade. A–C e G–I não acrescentam metal. A [verificação dos PNG extraídos do GLB](proof.log) encontrou 1186 píxeis na união das máscaras em 4 194 304, zero diferenças fora. O esmalte, a pega, os fechos e as restantes superfícies preservam os mapas anteriores fora dessas marcas.
3. Revisão à luz lateral, estúdio, fundo claro, PBR desligado, malha e distância simulada. A resolução 2K suaviza as falhas mais finas e o reflexo na sapata esquerda continua mais forte do que no PNG. Mantive os microdetalhes discretos a 2 m. Sem validação no Unreal ou alteração do jogo.

## Ficheiros e validação

[GLB](repairkit.glb) com seis conjuntos, 61 396 triângulos, atlas de 2048 × 2048 e um material. [Blender](repairkit.blend) com três PNG empacotados e reabertos. Cor sRGB, normal tangente OpenGL e ORM linear. Reabertura do GLB, ligações, canais e [Khronos](khronos.json) sem erros ou avisos. Teste do visor com rotação, luz lateral, fundos, aproximação, alternância PBR, teclado, rato e download.

Fonte do conceito fornecida pelo jogador, SHA-256 71799490B62281ADA062131FDF987EFEB8CD52907D15A48625005CACCD79D889. Base aprovada copiada em v2.glb e v2.blend. Blender 4.5.15 LTS, Python 3.13.15, NumPy 2.4.4, OpenCV 5, Pillow 13, Node 24.22.2, Khronos 2.0.0-dev.3.10 e mapas VTD da revisão cd2ed2f5855dc8ad30f9e803f1d6fb8758ac8a28.
