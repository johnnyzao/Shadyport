---
name: nano-banana-blender-pbr
description: Converter imagens Nano Banana em assets 3D Blender PBR do Shadyport. Usar automaticamente ao pedir um item novo, refazer um modelo, criar um prop ou avaliar geração 3D no Tripo, mesmo sem imagem anexada. Exclui ícones isolados, mera importação e cenário corrente do mapa sem conceito Nano Banana pedido ou aprovado.
---

# Nano Banana → Blender PBR · 2.1

Aplica a [regra da raiz](../../../AGENTS.md), a seleção de bases em [shadyport-graphics](../shadyport-graphics/SKILL.md) e as [regras de assets](../../../Docs/Rules/Assets.md). Aproveita pesquisa já feita. Distingue estudo e implementação. No Codex confirma autorização explícita para Astra 6.3 antes da direção artística ou preview. Não assumas autorização de outra tarefa.

Para cenário corrente sem conceito Nano Banana pedido ou aprovado para esta versão, usa [Blender + VTD](../blender-vtd-pbr/SKILL.md) sem pedir PNG.

## Antes de modelar

- Identifica o item em Assets, Content, Source e Docs. Recupera ícone, modelo, medidas, pivô, interação e estado aprovado. Mantém o original como controlo. Para itens inéditos usa orientação e escala da família e assinala hipóteses.
- Procura o conceito Nano Banana aprovado para esta versão. Se faltar, entrega a melhor imagem existente e um prompt pronto a colar, adaptado ao objeto. Sem original, parte da descrição. Pede o PNG antes da reconstrução. Não submetas ficheiros, encomendes 3D ou gastes créditos.
- No prompt especifica silhueta, cores, materiais por peça, sinais de uso e detalhes reconhecíveis em jogo. Pede a peça inteira com contactos visíveis, fundo uniforme, luz difusa, sem mãos, marcas inventadas ou interface. Para vistas complementares segue a família. Assinala faces inferidas e pede outra vista se uma incógnita mudar a função.
- Abre visualmente o PNG, a seringa como padrão de precisão e os exemplos relevantes da [biblioteca de materiais](materials/recipes.md). O PNG do pedido determina identidade e conservação. Amplia cada componente e começa a [ficha de controlo](references/quality-control.md) na pasta do estudo antes de construir. Inclui todos os detalhes pedidos e distintivos. No Estiva, por exemplo, se visíveis, separa dobra das patilhas, rebites, arames, nervuras, textura da pega, escovado da haste e os três anéis.

Antes de qualquer alteração cria o [mapa de imperfeições](references/quality-control.md#mapa-de-imperfeições) do PNG e guarda uma vista inicial. Identifica também o que a versão anterior já acertou. Se o pedido for só de materiais, a passagem de construção verifica e preserva a base aprovada. Trabalha numa cópia, sem remodelar, refazer UV ou mudar pivôs.

## Passagem 1 · Construção

Trabalha numa cópia em escala real no Blender. Separa peças móveis, pega, pivôs e transparências. Modela o que altera contorno, sombra, contacto, folga ou paralaxe, incluindo espessuras e gravações visíveis. Compara a malha neutra com o conceito no mesmo ângulo e em perfil e verso. Corrige a forma antes de texturizar. Se o PNG ampliar uma das peças, preserva a escala física e oferece também uma comparação individual de igual enquadramento.

## Passagem 2 · Materiais

1. Adapta as receitas da biblioteca em pasta isolada. Prepara UV com margens e sem sobreposição nas zonas de desgaste único. Distingue materiais, orienta o veio ou escovado e usa o [procedimento VibeTextureDesigner](../../../Docs/Rules/Assets.md#texturas-pbr-com-vibetexturedesigner) para composição e desgaste. Combina curvatura, oclusão, posição e máscaras com pintura localizada. Reproduz cada marca distintiva da referência com máscara própria em UV ou coordenadas locais, incluindo riscos em painéis lisos fora das zonas de contacto. Separa essas máscaras do desgaste procedural para que reduzir ruído ou polir o material não apague marcas identificadas. Coloca desgaste secundário onde há fricção. Evita ruído uniforme e luz pintada na cor.
2. Liga ao Principled BSDF cor base sRGB, normal tangente e rugosidade/metal lineares. Em glTF usa normal OpenGL, G para rugosidade e B para metal. Converte para DirectX uma única vez na integração. Escolhe resolução e escala de detalhe pela família. Testa cada material à luz móvel, mesmo em atlas partilhado. Justifica parâmetros constantes para vidro, tinta ou outras peças simples.
3. Guarda PNG, scripts, versões, BLEND com texturas empacotadas e GLB autónomo. Reabre sem depender de caminhos externos. Confere dimensões, pivôs, tangentes, materiais, triângulos e custo. Valida com Khronos, investiga avisos e executa na raiz com Python e Pillow, substituindo o caminho.

```powershell
python .agents/skills/nano-banana-blender-pbr/scripts/verify.py caminho.glb
python .agents/skills/nano-banana-blender-pbr/scripts/validate-materials.py caminho.glb
```

## Passagem 3 · Polimento e rejeição

Executa o [protocolo visual completo](references/quality-control.md). Os testes de ligações e píxeis não certificam qualidade artística. Corrige por iniciativa própria cada falha, repete as vistas afetadas e os testes do ficheiro final. Compara PNG, revisão anterior e resultado a 100% antes das ampliações. Se uma marca distintiva visível na referência à mesma escala desaparecer ou se perder um detalhe já conseguido, corrige e volta a comparar. Uma falha visível bloqueia a conclusão. Se persistir uma limitação concreta, apresenta o estudo como incompleto com evidência. Não esperes que o jogador faça a primeira inspeção.

Na preview autorizada em Chrome desktop permite consultar o PNG, rodar e ampliar original e resultado em sincronia com luz e escala equivalentes. Sem original compara a base sem acabamento com a peça final e identifica-a como estudo. Inclui macro, perfil, verso, malha e opção de desligar o PBR. Preserva as versões anteriores. Guarda capturas em output/ por execução.

Para implementação autorizada arquiva as fontes na família, segue Caldeira e as regras de ícones, catálogo, idioma, contactos e validação no Unreal Development. Uma preview não prova integração. Só considera Tripo com uma limitação persistente documentada após a correção. Mostra a vista, impacto em jogo, alternativas tentadas e benefício esperado. Segue o controlo de créditos da skill de gráficos. Nunca dispares uma operação automaticamente.
