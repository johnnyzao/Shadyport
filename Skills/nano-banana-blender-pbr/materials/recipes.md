# Biblioteca de acabamento

Abre o conceito e a captura correspondente. As imagens são referências internas do projeto. Nas comparações médicas o resultado está à direita. Na Mist a coluna da direita é o Tripo original. Usa-a para aferir desgaste, sem reutilizar a malha ou os mapas Tripo. Só incorpora novos padrões após aprovação do jogador.

| Estudo | Conceito | Resultado | Inspeção |
|---|---|---|---|
| Seringa | [PNG](../references/syringe/syringe.png) | [comparação](../references/syringe/syringe-check.png) | [líquido](../references/syringe/syringe-detail.png), [metal](../references/syringe/syringe-detail2.png) |
| Frasco | [PNG](../references/pills/pills.png) | [comparação](../references/pills/pills-check.png) | [tampa](../references/pills/pills-detail.png), [papel](../references/pills/pills-detail2.png) |
| Kit | [PNG](../references/medical-kit/kit.png) | [comparação](../references/medical-kit/kit-check.png) | [fecho](../references/medical-kit/kit-detail.png) |
| Mist | [PNG](../references/grenade/smoke.png) | [comparação](../references/grenade/mist-check.png) | Contorno, riscos e desgaste junto aos orifícios |

## Receitas por superfície

Valores iniciais de rugosidade dos estudos, a ajustar ao PNG e à luz. Confere o resultado em movimento. Não imponhas um acabamento gasto a uma peça nova.

- **Metal escovado** · [Texturas da seringa](syringe/paint.py). Alinha os sulcos UV ao eixo da haste ou em círculos nas faces torneadas. Varia a rugosidade em torno de 0,29 com o veio. Usa metal próximo de 1 no aço exposto. Mantém o contraste da gravação quando o reflexo atravessa a peça.
- **Esmalte e aço pintado** · [Máscaras Mist](painted-metal/texture.py). Separa tinta dielétrica de aço exposto. Para um esmalte acetinado começa perto de 0,3 e aumenta nas zonas baças. Mascara as lascas por contacto e curvatura. A ferrugem do exemplo só pertence a metal oxidado. Testa o reflexo contínuo ao longo da chapa.
- **Borracha** · [Kit](medical/paint.py). Começa em 0,57, metal zero. Usa grão fino em normal e variação suave onde os dedos alisam a superfície. Modela anéis e ranhuras que projetem sombra.
- **Plástico** · [Kit e frasco](medical/paint.py). Distingue carcaça, fechos e tampa pela rugosidade, cerca de 0,50, 0,38 e 0,44. Mascara separadamente riscos, lascas e moldagem. Preserva arestas de contacto e detalhes de encaixe.
- **Papel** · [Folha curva](medical/uv.py). Mantém espessura e levantamento real se visível. Usa fibras discretas, papel perto de 0,73 e tinta um pouco mais lisa. Inspeciona a impressão em UV para excluir cortes e halos.
- **Vidro** · [Seringa](syringe/make.py). Separa invólucro, vedantes e haste. Testa espessura e ordenação nos dois fundos. A receita histórica usa alfa e realces UV estilizados. Não os confundas com refração nem copies luz fixa para superfícies opacas.
- **Líquido** · [Seringa](syringe/make.py). Constrói o volume interno com folga mínima, menisco e bolhas quando presentes. Verifica interseções, legibilidade da escala e sobreposição em rotação. O âmbar do frasco aprovado era opaco.

## Como reutilizar

Copia apenas a pasta de receita para uma subpasta nova de output/ e trabalha aí. Os scripts escrevem resultados no diretório de trabalho e usam cenas limpas em Blender 4.5 em segundo plano. Nunca os executes sobre um original. Usa Python com NumPy, Pillow e OpenCV. Para os mapas consulta a [revisão VTD do projeto](../../../Docs/Rules/Assets.md#texturas-pbr-com-vibetexturedesigner). Adapta nomes, dimensões, IDs, coordenadas e resolução antes de transferir uma receita para outra peça.

- **seringa** · Compõe steel.json com layer_composite.py para steel/ (basecolor.png e roughness.png, 1024). Executa paint.py e depois Blender em segundo plano com make.py na mesma pasta.
- **medicos** · Executa create.py e uv.py no Blender, por ordem. Para kit e pills gera os mapas de cada *-uv.glb com bake_mesh_maps.py em *-maps, tamanho 2048, 5 amostras e distâncias de curvatura 0,0015 e oclusão 0,009. Compõe o JSON de cada peça com layer_composite.py e --save-masks para *-wear. Executa paint.py em Python e finish.py no Blender. A versão de arquivo empacota os PNG.
- **metal-pintado** · Copia smoke.png da referência Mist junto de texture.py e executa em Python. O símbolo é extraído do PNG. Para outra peça substitui a máscara e a projeção cilíndrica. Usa os detalhes do Estiva para estudar esmalte limpo, sem importar o grafismo da Mist.
