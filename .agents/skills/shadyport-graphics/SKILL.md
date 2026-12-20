---
name: shadyport-graphics
description: Usar no Shadyport ao criar, adaptar ou escolher assets 3D, cenários, materiais, iluminação e efeitos gráficos, e antes de cada operação paga no Tripo. Pesquisa reutilização e avalia custo visual e de desempenho. Exclui UI 2D isolada.
---

# Decisão gráfica no Shadyport

Lê o AGENTS.md da raiz, incluindo as secções aplicáveis para além do excerto automático. Respeita a autorização do Astra para direção artística e previews. Uma pesquisa técnica não precisa de uma preview.

## Antes de gerar

Define a distância mínima na câmara de jogo, a quantidade em cena e o que exige silhueta, colisão, articulação ou pega. Os passos 1 a 5 servem para escolher a base. O passo 6 é obrigatório para criação e redesenho. Para lotes, agrupa apenas variantes com a mesma base e requisitos.

1. Pesquisa originais e conteúdo local a partir da raiz com `python .agents/skills/shadyport-graphics/scripts/procurar.py caixote crate caixa`. Substitui os termos por nomes PT/EN e nomes internos. Procura também em Source e Docs com rg. Confirma no README, HANDOFF e referências do Unreal se o candidato está aprovado, integrado e utilizável. Um resultado vazio por nome não esgota a pesquisa.
2. Tenta adaptar uma cópia ou instância. Verifica escala, pivôs, UV, rig, materiais, direitos e peças móveis. Preserva originais e revisões.
3. Para diferenças de superfície, experimenta parâmetros, máscaras, decal ou normal. Consulta [técnicas](references/tecnicas.md) para escolher e medir. Não regeneres uma malha por uma cor.
   Se faltar uma técnica de shader, segue a [consulta do Estúdio](../../../Docs/Regras/Estudio.md#referências-externas) para estudar um exemplo no Shadertoy. Compara o efeito e o custo GPU com a solução local na mesma cena.
4. Para formas simples ou repetidas, combina módulos, primitivas e instâncias. Garante colisão real e separa partes interativas.
5. Consulta a biblioteca disponível, incluindo packs locais, Fab e recursos licenciados acessíveis. Confirma licença, proveniência e custo de adaptação antes de incorporar. Não compres nem publiques por iniciativa própria.
6. Para roupa modular e acessórios dos Humanoits aplica [Vestuário](../shadyport-wardrobe/SKILL.md) e passa ao ponto 7. Para alterar só a skin de uma peça aprovada mantém a geometria e avalia a superfície no original. Para criar, redesenhar ou acabar cenário corrente do mapa sem conceito Nano Banana pedido ou aprovado para essa versão, aplica [Blender + VTD](../blender-vtd-pbr/SKILL.md) e passa ao ponto 7. Para criar ou redesenhar outro asset 3D, aplica sempre [nano-banana-blender-pbr](../nano-banana-blender-pbr/SKILL.md), mesmo quando encontres uma base nos passos anteriores. Usa a imagem Nano Banana, executa a modelação e o acabamento PBR no Blender, verifica o GLB e compara o resultado com a referência. Cumpre as três passagens da versão 2.1, o mapa de imperfeições, a verificação de regressões à escala normal, os dois verificadores PBR e a ficha visual com correções antes de apresentar o resultado. Cores lisas, uma malha de estudo ou um único render frontal não satisfazem esta etapa.
7. Só avalia nova geração 3D no Tripo se o registo mostrar a falha que restou depois de corrigir e voltar a testar no Blender, o impacto visível ou funcional e como a geração poderá resolvê-la. A categoria do objeto nunca basta. Preserva as autorizações abaixo e aplica a rota Image-to-3D apenas nessa exceção.

Para acabamentos de cenários, aplica o [método da Cave](../../../Docs/Regras/Assets.md#método-da-cave), incluindo a verificação de materiais substituídos pelo Unreal. Para compor materiais PBR ou gerar desgaste a partir da geometria, segue o [procedimento aprovado do VibeTextureDesigner](../../../Docs/Regras/Assets.md#texturas-pbr-com-vibetexturedesigner).

## Controlo do gasto

Antes de cada operação Tripo paga ou de custo incerto, apresenta o asset, operação, quantidade e custo ou incerteza e espera pela autorização explícita do utilizador para essa operação. Um pedido de asset, uma aprovação artística ou uma chamada anterior não autorizam gastos. Cada repetição exige nova autorização. Nunca confirmes pelo utilizador, alteres o bloqueio ou uses o Studio, API, Blender ou outra via para o contornar. Se o controlo impedir a execução, deixa a submissão ao utilizador.

Antes de submeter, deixa no plano ou no registo do asset uma linha com os candidatos concretos, a limitação das alternativas, a operação, a quantidade e os créditos previstos quando conhecidos. Identifica custos desconhecidos. Verifica tarefas em curso e resultados recuperáveis. Nunca reenvies um pedido de estado incerto. Recupera primeiro pelo ID. Testa uma unidade antes de escalar uma família. Só repete se identificares o defeito, a alteração que o resolve e a cobertura pela autorização existente. Não excedas o orçamento autorizado.

Guarda ID, original, custo observado quando disponível e decisão no README ou HANDOFF correspondente. Em reutilização, indica a origem e o que mudou. Distingue estudo, importação e validação no jogo. Não extrapoles poupanças. Consulta a [auditoria inicial](../../../Docs/Auditoria-Grafica.md) como ponto de partida e confirma sempre o estado atual.
