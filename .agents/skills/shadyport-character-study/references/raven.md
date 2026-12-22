# Medições da Raven

Estudo local de 21 de dezembro de 2026. A Raven é a Fit12 Slim exportada, material corporal 0 do arquivo de estudo. O ensaio estático Slim.blend e a sua animação experimental são versões diferentes. Mantém estes resultados separados.

## 1. Anatomia e silhueta

Para comparar secções, define H como a distância vertical do chão ao primeiro corte em que braço e tronco se juntam na projeção frontal. Isto localiza uma dobra visível, não o centro da articulação.

Método para uma malha com pés na origem e altura em Z após conversão dos eixos. Intersetar as faces com planos horizontais, projetar os segmentos no eixo lateral e unir intervalos com folga até 0,01 cm. No lado de X positivo, procurar a união entre 121 e 145 cm por bisseção. Na Raven, H foi 132,04 cm, assumindo a escala métrica do GLB. Os rácios abaixo independem dessa escala. Conferir manualmente as secções se roupa, cabelo ou acessórios invadirem a zona.

| Medida frontal em % de H | Raven |
|---|---:|
| Meia largura do tronco a 95% de H | 10,60 |
| Folga entre braço e tronco nesse plano | 5,10 |
| Largura projetada de um braço nesse plano | 7,58 |
| Distância do centro do corpo ao meio da secção do braço | 19,50 |
| Meia largura exterior a 103% de H | 18,93 |

A roupa e a pose podem alterar muito a leitura. A largura de um corte oblíquo não mede a espessura muscular. Antes de decidir, repetir com os braços ao mesmo ângulo e medir secções perpendiculares ao eixo ombro–cotovelo. Usar uma vista de perfil para verificar o recuo do cotovelo sem o confundir com afastamento lateral.

## 2. Topologia e deformação

A unidade U corresponde a H/100. Em cada lado, usar como centro lateral da axila o meio da folga no corte H − U, espelhado a partir do lado positivo. Contar as faces pelo centroide, incluindo ambas as faces da superfície corporal visível de frente e de costas. A janela da axila estende-se ±2 U lateralmente e ±3 U em altura. A janela exterior do ombro vai de 2 a 8 U para fora desse centro e de −3 a +6 U em altura. São regiões de amostragem, não limites musculares.

| Zona | Triângulos | Triângulos/U² de superfície | Aresta mediana em U | Qualidade mediana |
|---|---:|---:|---:|---:|
| Axila, Fit12 | 861 | 6,24 | 0,63 | 0,77 |
| Ombro, Fit12 | 1 211 | 4,85 | 0,73 | 0,83 |

Qualidade = 4√3 × área / soma dos quadrados das três arestas. Um triângulo equilátero vale 1. Após agrupar posições à precisão de 0,001 cm, as 1 292 arestas com ponto médio na janela da axila têm duas faces incidentes. Isto não exclui sobreposições ou más dobras.

A Fit12 já tem densidade local suficiente para investigar a deformação antes de subdividir. Nos LOD, compara o contorno e a dobra depois da redução e protege as zonas que perderem continuidade.

### Teste de movimento da Raven

A partir da raiz, executar `python -B .agents/skills/shadyport-character-study/scripts/raven_motion.py` com NumPy e os arquivos locais indicados no script. O cálculo é em memória. Reconstrói a malha por mistura linear das matrizes dos 89 ossos com os pesos do FBX. Mede área deformada dividida pela área em repouso. A janela de marcha cobre os fotogramas 10–119 e a de corrida 137–239, sem arranque, transição ou travagem. Cada amostra corresponde a uma face num fotograma.

| Axila | Percentis 5 / 50 / 95 do rácio | Amostras abaixo de metade | Pior fotograma |
|---|---|---:|---:|
| Marcha original base1 | 0,75 / 0,93 / 1,49 | 0,59% | 0,93% |
| Marcha com ajuste front2 | 0,76 / 0,93 / 1,39 | 0,60% | 0,93% |
| Corrida original base1 | 0,68 / 0,99 / 1,80 | 1,92% | 3,14% |
| Corrida com ajuste front2 | 0,68 / 0,95 / 1,53 | 1,89% | 3,37% |

Na corrida ajustada, apenas 0,18% das amostras do ombro exterior caem abaixo de metade, contra 1,89% na axila. Inspecionar o fotograma 145 e os vizinhos. O limiar de metade é uma triagem. Uma dobra pode comprimir sem penetrar. Verificar também inversão, contacto, velocidade do cotovelo e leitura visual. As capturas são de sessões diferentes. Não atribuir toda a variação ao ajuste sem um novo ensaio controlado.

## 3. Materiais

Na Raven, conferir no código ShadyportStreet.cpp as variantes M_RavenLayers e M_RavenArmLayers e os interruptores HideArm, HideHeart, HideScar e HideMakeup. A receita local de material em output/raven-layers-private/material.py mistura cor, rugosidade e normal. Nessa receita o vermelho do controlo participa no coração, o azul nas alterações faciais e o verde na rugosidade. Confirmar o material carregado antes de extrapolar à variante do braço.

Comparar quatro passagens na mesma pose e luz. Primeiro silhueta, depois material mate uniforme, depois normal e finalmente tatuagem e roupa. Se a cavidade aparecer apenas ao ligar o relevo, investigar tangentes e orientação do canal verde. Se a silhueta já abrir, rever pose e volume antes de pintar sombras.

## 4. Personalização

Na Raven, a função ApplyRavenForm usa 0, 1,85, 1,18 e 1,30 para Slim, Lean, Athletic e Bulky. A receita raven_forms.py gera alvos para corpo, casaco e alça. Um multiplicador superior a 1 amplifica deslocamentos. Registar o peso pedido e confirmar o aplicado. Fazer ensaios isolados de corpo, corpo com casaco e corpo com alça, com a mesma postura. Verificar a região sem tatuagem, depois com tatuagem. Se só uma camada falhar, corrigir essa camada. Se a abertura surgir em todas, comparar o centro do braço e o raio local antes de decidir entre pose e forma.

