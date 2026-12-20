# Painkillers · controlo do rótulo

Referência do jogador painkillers.png (1344 × 756). Controlo em controls.png e ampliação em reference.png. Frasco de 87,1 × 58 mm usado à altura do peito, uma unidade por personagem. Preservar malha original, UV, pivô, etiqueta curva de 0,16 mm e verso inferido da versão azul. Reutilizar os mapas VTD de med-pbr, com a mesma geometria verificada por SHA-256. Sem Tripo.

| Zona no PNG | Sinais a preservar | Tratamento |
|---|---|---|
| Tampa 490–850, 90–265 | Estrias, lascas claras em x610, cinzentas em x740 e x790, riscos na borda inferior e sulco esquerdo | Manter relevo e máscaras locais da tampa |
| Âmbar 518–825 | Ombro intacto, riscos oblíquos em x550, 610 e 642 na base, abrasão em x770 | Preservar desgaste e reforçar apenas marcas reconhecíveis |
| Papel 518–794, 296–598 | Vinco no topo direito e pé esquerdo, canto levantado em baixo à direita | Preservar UV e curvatura. Máscaras locais para abrasão |
| Faixa e cabeça | Faixa de 37 px. Cabeça à direita, 607–735, 405–557, raio negativo. Sem cápsula | Máscara do PNG em projeção cilíndrica. Tinta carmim, rugosidade inferior ao papel |

## Validação de 20 de dezembro de 2026

A versão vermelha usa a silhueta fornecida em painkillers.png. A máscara print.png preserva o raio aberto e a orientação do perfil. Base conservada em ../Pills. O original e o resultado foram comparados de frente, de lado e de costas. A macro confirma a separação da tinta e do papel. Mantiveram-se as ranhuras da tampa, o canto levantado, as marcas de uso e o volume do frasco. Os riscos na base e os vincos têm máscaras locais em paint.py. As vistas de controlo e a malha neutra estão em output/item-en/pbr.

O Blender 4.5.15 reabriu o ficheiro com mapas empacotados. O GLB autónomo passou em verificar.py, validar-materiais.py e comparar-geometria.py. O relatório khronos.json regista 88 236 triângulos, sem erros nem avisos. A geometria e os atributos coincidem com os do frasco anterior. O Unreal reutiliza SM_Pills e M_Pills_HD. Tools/import_painkillers.py importa apenas os três mapas de 2048 px e verifica as dependências. A inversão da normal verde acontece apenas na importação.

Para reproduzir numa cópia, executa python paint.py e blender -b --factory-startup --python-exit-code 1 -P finish.py na pasta desta receita. Os mapas originais de posição, curvatura, material e oclusão e as máscaras VTD de desgaste foram reutilizados à escala original. Mantém o PNG aprovado e a pasta Pills intactos.
