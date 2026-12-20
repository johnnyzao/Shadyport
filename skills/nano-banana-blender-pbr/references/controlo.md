# Ficha de controlo por objeto

Guarda a ficha preenchida junto das capturas. Regista versão, fonte, escala real, distância de utilização e faces inferidas. Antes de modelar, aponta os componentes e as técnicas. Preenche as últimas colunas durante a revisão. Uma linha por pormenor observável, incluindo os pequenos.

| Componente e zona no PNG | Forma, material e sinal distintivo | Técnica e escala | Vista de controlo | Desvio observado e correção | Resultado e caminho da captura final |
|---|---|---|---|---|---|

## Mapa de imperfeições

Antes de editar identifica no PNG cada marca distintiva ou grupo de marcas, incluindo zonas intactas. Usa coordenadas relativas à peça, com origem no canto superior esquerdo da vista indicada, ou pontos de referência inequívocos. Guarda a máscara ou a receita reproduzível. Quando não houver marcas relevantes, regista essa observação e preserva o acabamento limpo.

| ID e zona | Posição e orientação | Comprimento, largura, contraste e densidade | Visível a 100% ou só em macro | Camada PBR e máscara | Captura antes e depois |
|---|---|---|---|---|---|

Distingue risco superficial, tinta lascada e metal exposto. Usa rugosidade e normal subtil para fricção, cor onde a tinta mudou e metalicidade apenas onde aparece substrato metálico. Não copies brilho, sombra ou compressão do PNG como dano. Verifica continuidade nas costuras e leitura depois da redução de textura. No Estiva, procura o grupo de riscos à direita do fecho direito, os traços oblíquos na parte inferior da frente e as lascas na junta da tampa. Confirma cada sinal no PNG antes de o reproduzir.

## Comparação de regressões

Regista para cada ID o que melhorou, se manteve ou piorou entre o PNG, a versão anterior e a nova. Usa o mesmo tamanho aparente da peça a 100%, câmara, luz e exposição entre versões 3D. Confirma primeiro a vista geral e depois luz rasante, macro e distância de jogo. Não exageres microdetalhes só para se verem de longe. Rejeita marcas importantes perdidas, desgaste genérico em vez de marcas localizadas e regressões nos elementos já aprovados. Repete o teste depois da exportação final.

Em revisões apenas de materiais, compara os dados das malhas, índices, UV, normais, transformações e pivôs. Para GLB estáticos do Blender usa `python skills/nano-banana-blender-pbr/scripts/comparar-geometria.py anterior.glb novo.glb`. Se a representação mudar, investiga a diferença antes de concluir. A contagem de triângulos por si só é insuficiente.

## Vistas que provam o acabamento

1. Emparelha referência e reconstrução com ângulo, perspetiva e ocupação equivalentes. Compara posições, contornos, folgas, espessuras e sobreposições. Regista também perfil, verso e vista de jogo com escala real. Identifica simulações de distância fora do motor.
2. Inspeciona cada zona distintiva a 200% e 400%. Aproxima a câmara 3D e volta a renderizar para conservar resolução. Confere o recorte correspondente do PNG. Se o original não resolver o detalhe, identifica a inferência.
3. Mantém câmara, exposição e enquadramento ao comparar versões. Usa luz difusa de estúdio e depois uma luz lateral rasante em movimento. Verifica em fundo claro e escuro, com PBR ligado e desligado. Confirma que o relevo responde à luz, o metal mantém o veio e as transparências deixam ver o interior ao rodar.
4. Abre as capturas e compara visualmente. Testa no Chrome os controlos, descarregamentos e vistas. Regista o resultado dos validadores e da reabertura do BLEND e GLB. Distingue sempre estudo, aprovação e integração.

## Quando repetir

Rejeita a passagem se faltar uma peça visível, a simplificação alterar a identidade, o relevo parecer plano, materiais distintos se confundirem, o desgaste parecer aleatório ou excessivo, aparecerem costuras, distorções, interpenetrações, símbolos desfocados ou reflexos que ocultem detalhes. Volta à construção para corrigir volumes e aos materiais para corrigir superfícies. Repete a comparação no mesmo ângulo e guarda evidência de antes e depois. Se tudo passar à primeira, regista o que verificaste. Não inventes alterações. Uma falha pendente exige descrição e imagem, sem selo de conclusão.
