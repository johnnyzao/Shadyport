---
name: shadyport-wardrobe
description: Criar, adaptar, equipar e testar vestuário modular do Shadyport nos dois Humanoits. Usar para roupa, bandanas, máscaras e acessórios vestíveis com alterações de forma, ajuste, pesos ou encaixe. Exclui skins só de superfície, props e ícones isolados.
---

# Vestuário modular dos Humanoits

Trabalha a partir da raiz do Shadyport. Esta receita contém o percurso completo de uma peça. Usa as regras locais de autorização, licença, filas e validação. Guarda cada estudo em output/ com versões independentes. Distingue conceito, molde, prova no Vestuário e equipamento em partida. Regista até onde chegou o pedido.

## 1. Referência e escolha do molde

Pesquisa em Assets, Content, Source e Docs por nome, sinónimos, slot e esqueleto. Confirma o que está realmente instalado. Abre o original, verifica licença, cobertura, fechos, pontos de contacto, material e escala. Recupera um molde pelo movimento exigido. Uma máscara facial rígida pode reutilizar o rig de uma bandana sem herdar os pesos do pescoço. Guarda o original e capturas de controlo. Para alteração apenas de cor ou textura preserva geometria, rig e UV.

Antes de direção artística ou preview no Codex confirma autorização explícita para Astra 6.3 nesta tarefa. Inspeciona visualmente a referência. Distingue características visíveis e hipóteses. Se faltar uma vista que altere a construção, propõe uma solução verificável. Prepara um prompt pronto a usar, mesmo sem imagem. Usa o gerador autorizado ou entrega o prompt e pede o PNG. Não submeter a serviços externos nem gastar créditos sem autorização.

> Desenha uma única peça original [tipo e zona coberta] em [materiais, cores e desgaste localizado]. Preserva [contorno e elementos identificadores]. Mostra frente, perfil e costas ortográficos à mesma escala no mesmo manequim neutro, sem cabelo a esconder os contactos. Mostra [aberturas, costuras, fixações e folga] nas três vistas, com a mesma construção. Luz difusa, fundo liso, peça inteira, sem texto, marcas inventadas, mãos ou interface.

Confirma o conceito antes de reconstruir. Cria uma [ficha de controlo](references/prova.md). Marca por vista os detalhes a conservar, defeitos a corrigir e zonas inferidas.

## 2. Molde, rig e acabamento

Trabalha em cópias Blender dos SK_Rua_F e SK_Rua_M. Mede em espaço comum, testa a conversão metros para centímetros e mantém a pose de ligação e os nomes do esqueleto SK_Mannequin. Constrói cada tamanho com base na superfície visível, incluindo as variantes de rosto e corpo. Não escales uniformemente o primeiro tamanho.

- Tecido articulado — acompanha os anéis das articulações, dá folga nas axilas e virilhas, transfere pesos por superfície da mesma região, normaliza e verifica a torção. Corrige a topologia antes de criar correções de pose. Valida entrada e saída de cada correção.
- Acessório rígido — fixa ao osso apropriado, separa as zonas flexíveis. Usa transformações coerentes por placa. Confere a estabilidade dos ornamentos e a visibilidade dos olhos, boca, cabelo e orelhas.
- Analisa as camadas em conjunto. Evita tapar penetrações com escala global. Só oculta pele totalmente coberta e restaura-a ao desequipar.

Compara a silhueta neutra nas vistas aprovadas. Modela espessura, recortes e relevos que mudam sombra ou perfil. Preserva costuras e marcas locais na UV, com margens para mipmaps. Separa tecido, metal e forro. Usa base color sRGB, normal tangente e rugosidade e metal lineares. Em glTF usa normal OpenGL, G para rugosidade e B para metal. Converte a normal uma vez para DirectX no Unreal. Verifica sob luz móvel, junto à peça e à distância de jogo. Guarda BLEND com recursos empacotados e exporta FBX esquelético. Reabre o resultado e confere escala, orientação, morphs, pesos e materiais. Se houver GLB, valida-o com Khronos.

## 3. Prova e integração

Executa a matriz da ficha. Corrige, repete e compara com a versão anterior a 100% antes dos pormenores. Uma falha visível bloqueia a aprovação mesmo quando as medidas passam. Para preview autorizada usa Chrome desktop com rotação, zoom, comparação, alternância F/M, variantes e movimentos relevantes. Preserva a referência e o controlo.

Na integração autorizada cria IDs distintos, mantém peças existentes e escolhas guardadas, valida desequipar, trocar corpo, desfazer e reabrir. Expõe textos em inglês e pt-PT. Usa Leader Pose quando os esqueletos são compatíveis e aplica os morphs necessários à própria peça. Verifica em Unreal Development o asset carregado e os materiais reais sem fallback. Não publiques originais locais licenciados. Para partida verifica também LOD, orçamento do corpo vestido, armas, mochilas, transições, observador de rede e custo na TestZone. Entrega resultados e lacunas por fase.
