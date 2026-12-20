---
name: blender-vtd-pbr
description: Criar, redesenhar e texturizar elementos correntes do cenário do Shadyport em Blender e VibeTextureDesigner sem Nano Banana. Inclui módulos urbanos, interiores, mobiliário e estudos de acabamento em bases existentes. Exclui itens jogáveis, veículos jogáveis, roupa, skins e peças com conceito Nano Banana pedido ou aprovado.
---

# Blender e VibeTextureDesigner

Em cópias parciais, confirma primeiro quais os recursos presentes. Se faltar o catálogo, pesquisa os materiais em `Assets/` e `Content/` e indica que não foi possível verificar a biblioteca completa. Não deduzas que uma textura é inédita. Recupera as regras e verificadores exigidos antes da etapa que depende deles. Para instalar o VTD consulta a [revisão da Doca 07](https://github.com/ViniCortez/VibeTextureDesigner/tree/cd2ed2f5855dc8ad30f9e803f1d6fb8758ac8a28#setup).

Segue [Gráficos](../shadyport-graphics/SKILL.md) e o [procedimento VTD](../../../Docs/Regras/Assets.md#texturas-pbr-com-vibetexturedesigner). Confirma as condições de [preview e direção artística](../../../Docs/Regras/Previews.md) antes de qualquer trabalho visual. Mantém o ensaio em pasta própria de `output/`. Para módulos e espaços usa também [Cidade](../shadyport-city/SKILL.md). Segue a escolha de processo do [AGENTS.md](../../../AGENTS.md) pela função do objeto. Usa referências locais, fotografias documentadas ou a descrição do pedido. Dispensa geração de imagem e pedido de PNG.

## 0. Escolher a base e o detalhe

Antes de compor mapas ou procurar texturas externas, consulta a [biblioteca de materiais](../../../Assets/Partilhados/Materiais/README.md) e o [catálogo](../../../Assets/Partilhados/Materiais/catalogo.json). Pesquisa pelo uso e pela superfície, incluindo sinónimos. Para uma janela, por exemplo, verifica separadamente vidro, caixilho e peitoril. Cruza com as instâncias existentes em Content. Compara escala, canais, repetição e custo à distância prevista. Regista no estudo os IDs reutilizados ou a lacuna que exige mapas novos. Se bastar ajustar parâmetros ou máscaras, preserva os mapas comuns e passa à validação. Para um conjunto reutilizável aprovado, acrescenta uma pasta e atualiza ambos os índices com a proveniência, escala, receita e hashes.

Pesquisa também modelos e módulos reutilizáveis. Regista distância mínima, frequência, escala e contactos. Para peças novas ou redesenho autorizado, adapta uma cópia ou modela no Blender à escala real. Confere a silhueta, espessuras, chanfros que recebem luz, apoios e folgas. Prepara pivôs, colisões, peças móveis e UV com margens. Verifica a malha neutra de vários ângulos e guarda a primeira versão como controlo. Num pedido só de acabamento, preserva a construção existente.

- Em pavimentos e fachadas usa materiais repetíveis à escala real. Quebra repetições com variação local e decals. Testa juntas entre módulos.
- Em objetos repetidos partilha malhas e materiais. Varia marcas com máscaras ou parâmetros compatíveis com instâncias. Evita um conjunto de texturas exclusivo por cópia.
- Em peças vistas de perto investe nos contactos e nas zonas onde o desgaste é legível. Reserva mapas únicos para o que depende da geometria. A resolução da Doca 07 é uma referência de estudo, não um mínimo de produção.

## 1. Fixar o controlo

Quando existir, recupera a versão texturizada entregue, a receita e a malha completa. Compara a lista de peças com a do ficheiro usado no bake. Na Doca 07, por exemplo, `bin.glb` só contém o corpo do contentor. A tampa, rodas e sinalética estão na cena. Trabalha numa cópia com a mesma escala, malha, UV e pivôs. Regista em separado limitações que exigiriam remodelação.

Usa as vistas existentes ou referências fotográficas documentadas. Distingue observação de hipótese. Para cada componente regista material, evento de uso, zona atingida, zona protegida, dimensão da marca e canais afetados. Identifica também o que a versão atual já acerta. Uma fotografia informa cor e posição, mas deixa incerteza sobre metalicidade e rugosidade.

## 2. Construir a receita

- Confirma versão do VTD e caminhos com o guia de Assets. Executa os scripts a partir da instalação local, com destinos na pasta do ensaio. Consulta o `--help` da revisão instalada. Usa `tools/blender/bake_mesh_maps.py` para posição, normal de mundo, curvatura, oclusão e IDs. Mantém o mesmo referencial entre conjuntos. Confere eixos e limites em `maps/mesh_info.json` antes de localizar marcas. A base de uma peça suspensa pode estar longe do chão.
- Mede a dimensão pretendida em texels dividindo os metros da marca por `meters_per_px`. Se ficar abaixo de um texel, testa maior densidade com novo bake ou detalhe repetível em escala física. Ampliar um mapa pronto conserva os limites do original. Documenta a resolução de trabalho e a de entrega.
- Separa por material e peça com IDs, ilhas UV ou coordenadas locais. Combina exposição geral, danos localizados e microtextura. Por exemplo, restringe a abrasão de uma pega à zona de contacto e os escorridos à superfície abaixo da origem. Reserva áreas intactas. Guarda máscaras únicas separadas dos padrões procedurais.
- Compõe com `tools/layer_composite.py`. Inspeciona máscaras com `--preview 512` e isola problemas com `--until`. Confere se alguma camada posterior apaga as anteriores. Verifica tinta dielétrica, metal exposto e óxido separadamente. Evita transferir a mesma mancha para todos os canais.
- Liga cor sRGB e dados lineares ao Principled BSDF. Usa normal OpenGL no GLB e ORM linear com oclusão, rugosidade e metalicidade em R, G e B. Para Unreal converte a normal para DirectX uma vez.

## 3. Medir e corrigir

Compara A original e B acabado com a mesma câmara, luz, exposição e tamanho no ecrã. Se a resolução mudou, compara também as duas receitas à mesma resolução e com os mesmos mapas de malha. Na Doca 07, compara C e B para isolar a receita e B e D para isolar tampa, rodas e eixos. Verifica à distância de jogo, a 100%, em macro, de perfil e de trás. Move a luz para detetar relevo invertido, brilho uniforme e sombras pintadas. Inspeciona costuras, repetição, marcas fora da peça e perda de detalhes. Corrige e repete as vistas afetadas.

Quando houver mapas de referência, usa `tools/vtd_reference.py` para comparar regiões. Com uma foto ou descrição, consulta `tools/vtd_prop.py` para preparar a receita. Regista falhas por componente mesmo quando a pontuação global melhora. Para GLB autónomo executa [verificar.py](../nano-banana-blender-pbr/scripts/verificar.py), [validar-materiais.py](../nano-banana-blender-pbr/scripts/validar-materiais.py) e Khronos. Confirma a reabertura das fontes empacotadas.

Guarda receita, máscaras, scripts, versões, origens, medições e resultados junto do estudo. Reporta triângulos, dimensões dos mapas e custo de armazenamento separadamente. Só atribui ganhos no jogo após medição no Unreal. Preserva os controlos. Na integração, arquiva as fontes na família e valida no Unreal Development a distância real de jogo, LOD, colisões, materiais, chamadas de desenho e memória com uma quantidade representativa de instâncias. Segue o método da Cave antes de propagar o acabamento.
