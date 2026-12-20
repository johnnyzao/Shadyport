# Escolha por efeito e custo

| Necessidade | Primeira experiência no Shadyport | Limite a verificar |
|---|---|---|
| Metal, tinta, madeira | PBR com base color, roughness, metallic e normal. Partilha um material mestre e instancia parâmetros para variantes de uma arma. | Confirma sob luz e sombra. Muitas variantes estáticas aumentam permutações de shaders. |
| Ferrugem, grafítis, humidade | Máscaras, vertex painting para manchas largas e decals locais no cais. | Pintura depende da densidade de vértices. Mede sobreposição de decals. |
| Cantarias e perfis | Trim sheets para arestas repetidas, atlas para peças pequenas. | Reserva margens nos mipmaps e confirma resolução de perto. |
| Calçada | Normal ou bump primeiro. Compara POM apenas perto e em ângulo rasante. | POM acrescenta amostras por píxel. Lancis, silhuetas e degraus precisam de geometria. |
| Vedações e vegetação | ISM/HISM para módulos repetidos. Compara LOD por objeto, HLOD para conjuntos distantes e Nanite em malhas elegíveis. | Mede visibilidade, memória e custo de materiais mascarados. Preserva interação e a rota obrigatória de cada família. |
| Luz indireta | Compara GI pré-calculada para espaços fixos com Lumen se a iluminação mudar e o perfil suportar. | Verifica suporte a luz estática, tempo de bake e memória de lightmaps ou custo GPU dinâmico. |
| Piso molhado e espelhos | Ajusta roughness e testa SSR. Considera reflexão planar num espelho importante quando faltar informação fora do ecrã. | A captura extra pode ser cara. Testa também ao rodar a câmara. |
| Feixes na névoa | Iluminação volumétrica localizada onde houver benefício visível. | Mede GPU e rastos temporais em movimento. Verifica visibilidade dos adversários. |
| Contraste e lente | Compara gama dinâmica HDR, exposição, bloom e pós-processamento com a referência. Testa grão ou efeitos de lente isoladamente. | Evita perder detalhe nas altas luzes, no HUD e na mira. Distingue processamento HDR da saída HDR do monitor. |
| Arestas e resolução | Compara FXAA, TAA e TSR nas opções existentes. TAAU combina reconstrução temporal e aumento de resolução. MSAA depende do caminho de renderização compatível. | Compara cintilação, nitidez, rastos e tempo de GPU a resolução de saída igual. |

Testa só o que responde ao problema. Para integração, compara antes e depois na TestZone com renderização ativa, mesma máquina, perfil, resolução, percurso, luz e quantidade de objetos. Após aquecimento, repete e regista variação, FPS, ms de CPU/GPU e VRAM disponíveis. Verifica perto, longe, em movimento e em uso. Para cenários confirma também no destino. Distingue medições em falta de resultados positivos.
