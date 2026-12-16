# Personagens independentes · retoma de 14 de dezembro de 2026

## Últimas indicações do jogador

Conversa de 13 de dezembro de 2026 no BitBuddies. O jogador rejeitou a Sarja por reconhecer a base anterior e considerar a movimentação estranha. Pediu que o estudo ficasse totalmente à parte do Shadyport.

> «Eu não quero que compres nada.»
>
> «Esquece a nossa base, o nosso projeto.»
>
> «Estas personagens são completamente à parte»

Usar fotografias e vídeos públicos para avaliar proporções, qualidade da pele, cabelo, roupa, texturas, postura e movimento de personagens originais. Sem comprar recursos ou reaproveitar os modelos, esqueletos, animações ou direção artística do Shadyport. Manter a Sarja descartada. O jogador pediu o Astra 6.3 para esta direção artística. Não há aprovação das últimas propostas nem pedido de integração nesta fase.

## Onde retomar

O [estudo independente](Estudos/Figuras-urbanas/LEIA-ME.md) está guardado em documentação, fora do conteúdo jogável. Para continuar, extrair a [versão 01 completa](Estudos/Figuras-urbanas/Figuras-urbanas-01.zip) numa pasta de trabalho fora do Shadyport. Preservar esta versão para comparação.

| Referência | Estado em 13 de dezembro |
|---|---|
| [Nico](Estudos/Figuras-urbanas/referencias/Nico.png) e [Íris](Estudos/Figuras-urbanas/referencias/Iris.png) | Conceitos em imagem. Faltam os modelos 3D e os movimentos. |
| [Nilo ilustrado](Estudos/Figuras-urbanas/referencias/Nilo.png) | Comparar com os renders reais de [corpo inteiro](Estudos/Figuras-urbanas/Nilo-Corpo.png) e [rosto](Estudos/Figuras-urbanas/Nilo-Retrato.png). A diferença de acabamento continua visível. |
| [Cena estática](Estudos/Figuras-urbanas/Nilo.blend) e [cena animada](Estudos/Figuras-urbanas/Nilo-Marcha.blend) | Protótipo independente em Blender 5.2.5, 28 ossos. A marcha no lugar tem 24 fotogramas a 24 fps. Confirmados o fecho do ciclo e o apoio de pelo menos uma sola em cada fotograma. |
| [Vídeo a 360°](Estudos/Figuras-urbanas/Nilo-360.mp4) e [script da marcha](Estudos/Figuras-urbanas/Marcha.py) | O vídeo mostra três ciclos da geometria real. Falta validar deslocação, mudanças de velocidade, curvas e transporte. |
| [Terceira pessoa](Estudos/Figuras-urbanas/referencias/Terceira-pessoa.png), [Íris com caixa](Estudos/Figuras-urbanas/referencias/Iris-carga.png) e [pedidos de geração](Estudos/Figuras-urbanas/referencias/Prompts.md) | Ilustrações geradas para estudar enquadramento, roupa e distribuição do peso. Não são capturas de jogo. |

## Conceito FLUX · 14 de dezembro de 2026

O [ladrão gerado no FLUX.1-schnell](Identidade/Personagens/Ladrao-Conceito-FLUX/COMO-FOI-GERADO.md) é grátis e tem licença Apache 2.0. O jogador escolheu-o como base. O [prompt para o Astra 6.3](Identidade/Personagens/Ladrao-Conceito-FLUX/PROMPT-ASTRA.md) completa as vistas e leva a personagem para 3D dentro do jogo.

**Fase 1 aprovada para modelação.** [Direção escolhida e referências FLUX](Identidade/Personagens/Ladrao-Conceito-FLUX/vistas/README.md). Rosto B, cabelo A e roupa das figuras 2 e 5 da folha 7. O lenço sobe durante os assaltos e fica ao pescoço em repouso. A [série local](Identidade/Personagens/Ladrao-Conceito-FLUX/vistas/LOCAL.md) usa FLUX.1-schnell (Apache 2.0) em GGUF Q3_K_S com stable-diffusion.cpp e CUDA na RTX 3060 Ti. Há estudos do lenço baixo e alto. O jogador escolheu o primeiro grande plano local e a faixa estreita. A [folha de seis vistas](Identidade/Personagens/Ladrao-Conceito-FLUX/vistas/seis-vistas/revisao-02/README.md) foi revista com o rosto frontal preservado, cabelo cobre, saco maior, bainhas escuras e ajuste dos três quartos. O jogador aprovou os rostos e o tamanho do saco para o estudo 3D. Perfil separado do C2.

**Fase 2 em revisão.** [Galeria local](http://127.0.0.1:18754/index.html#frente) · [reprodução e limites](../.artifacts/ladrao-fase2/LEIA-ME.md). TRELLIS (MIT) pré-processou as seis imagens, mas a quota de GPU impediu a geração. Malha independente construída no Blender 5.2.5 LTS (GPL), com texturas incorporadas e inspeção WebGL em Three.js (MIT). Reabertos o BLEND e o GLB. Faltam aprovação do volume, retopologia para deformação, acabamento dos materiais e validação no Unreal. Sem rig nem animações.

## O que falta terminar

1. Abrir lado a lado o conceito do Nilo e os dois renders reais. Corrigir proporções, rosto, cabelo, mãos, ligação das mangas aos ombros e deformação da roupa. Trabalhar pregas, costuras, fechos e diferenças de brilho entre pele, tecido, metal e nylon.
2. Construir as figuras que ainda só existem em imagem. Verificar o acabamento de frente, de perfil, de costas e à distância da câmara de terceira pessoa, com a mesma luz em todas as comparações.
3. Completar repouso, marcha, corrida, arranque, travagem, viragem e transporte. Rever a transferência do peso, o contacto das solas, os braços, a alça e a bolsa. Comparar a caminhada livre com a postura de quem segura uma caixa ou leva um volume em cada mão.
4. Entregar modelos editáveis, renders reais e vídeo de movimento. Identificar o que continuar por validar. Manter o trabalho independente até nova indicação do jogador.
