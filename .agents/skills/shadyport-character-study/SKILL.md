---
name: shadyport-character-study
description: Estuda personagens 3D de referência e diagnostica a Raven ou outros personagens originais do Shadyport. Usa para analisar a silhueta, camadas de roupa e pele, máscaras de materiais, deformação dos ombros e níveis de detalhe antes de modelar ou rever uma variante.
---

# Estudo de personagens para o Shadyport

Lê as regras do projeto. Distingue estudo, ensaio isolado e integração. Um pedido de estudo termina no diagnóstico. Usa shadyport-character para produção autorizada, shadyport-wardrobe para roupa modular e shadyport-animation para movimento. Mantém as referências de terceiros separadas da produção. Trabalha sobre bases próprias ou licenciadas, com identidade, formas, UVs e texturas próprias.

## Comparar a Raven

Para ombros, axilas, materiais ou variantes da Raven, lê a [medição das quatro áreas](references/raven.md). Usa as secções normalizadas como diagnóstico da pose observada. Não transponhas medidas de uma pose aberta para a personagem relaxada. Compara os dois lados, uma segunda variante vestida e o controlo sem tatuagem. Distingue centro do braço, espessura e folga junto ao tronco.

Para reproduzir os testes arquivados, corre `python -B .agents/skills/shadyport-character-study/scripts/raven_motion.py` na raiz. Se faltarem os arquivos, identifica o teste indisponível e continua com as medições existentes. Regista o pior fotograma e os percentis por região antes de recomendar mudanças. Mais triângulos, por si sós, não corrigem uma dobra. Verifica a topologia local, o comportamento da pele e a contribuição do material em separado.

## Identificar o que existe

Executa `python -B scripts/audit.py "<pasta ou GLB>"` a partir desta skill. O relatório JSON vai para a consola. Separa os pacotes mesmo quando têm ficheiros homónimos. Distingue dados de exportação de evidência do processo de autoria. Regista como observado, inferido ou desconhecido cada conclusão que mude uma decisão.

Para cada opção visual, distingue malha, material, máscara, decal e variação de cor. Verifica as primitivas, os componentes conexos antes e depois de agrupar posições coincidentes em memória e as regiões UV. Regista a precisão de agrupamento. Uma costura pode duplicar vértices e duas superfícies encostadas podem coincidir. Confirma com as faces vizinhas. Não confundas número de ficheiros com chamadas de desenho.

Cruza os canais das texturas com amostras UV de zonas conhecidas. Testa a orientação vertical inversa como controlo. Evita inferir o shader pelo nome. Se não houver pesos, pede ou usa uma captura autorizada do movimento para analisar a silhueta. Não atribuas o resultado a um osso específico sem evidência.

## Criar uma proposta original quando autorizada

1. Define a constituição, a identidade e as decisões realmente editáveis. Para roupa fixa, avalia uma superfície vestida com máscara de pele. Para peças substituíveis, usa uma cobertura própria por peça e testa as zonas que reaparecem quando a retiras. Preserva as interfaces do pescoço e dos pulsos nos LOD.
2. Compara frente, perfil, costas e três quartos à mesma escala. Alinha pés e bacia, regista lente, pose e oclusões. Mede separadamente largura exterior dos ombros, distância entre articulações, folga axila–braço e posição do cotovelo e pulso. Usa proporções relativas à altura visível. Não convertas píxeis em centímetros sem calibração.
3. No caso da Raven, verifica a continuidade entre pescoço, ombro e braço, a dobra posterior da axila e o recuo do cotovelo de perfil. Conserva espaço para o balanço dos braços. Isola uma variável por ensaio, mantendo uma versão de controlo. Compara a pose de referência, a pose do menu e o movimento antes de alterar o esqueleto.
4. Testa Slim, Lean, Athletic e Bulky com os pesos efetivos de cada variante. Distingue aumento de volume local de deslocamento lateral de todo o braço. Verifica se o centro das secções transversais se afasta das articulações. Sincroniza as peças vestíveis e testa as combinações com e sem acessórios.
5. Na marcha e corrida, mede por fotograma a elevação relativa ao tórax, extensão do braço, penetração mão–coxa e compressão das faces na axila. Inspeciona também arranque e paragem. Se houver problemas, compara com o controlo e identifica os já existentes. Um estudo estático não valida a animação. Na integração autorizada valida no Unreal.

Entrega uma tabela curta de evidência, incertezas e testes seguintes. Explica que dados faltam para confirmar a técnica de autoria. Não uses um orçamento de referência como limite do projeto sem medir custo e silhueta na câmara de jogo.
