# Facetas · Doca 07 e Baía

O desenho e a coreografia de inspeção dos três modelos foram aprovados na [galeria Facetas 02](../../../.runtime/previews/fuga-facetas-02/index.html#vortice). Na [audição Facetas 03](Facetas03/index.html#dueto) foi aprovada a mistura **Direto**. No jogo os 20 sons têm uma redução comum de **4 dB**. A audição original conserva o nível da comparação. A adaptação à primeira pessoa continua disponível para revisão no motor.

## Experimentar

Na Doca 07, usa diretamente as teclas **8, 9 e 0**. A roda percorre as facas e **Q** recupera a arma anterior. Na Baía, a seleção está disponível a pé, sem mala, para os perfis de polícia e ladrão.

Na [Simulação da Doca 09](../../README.md#simulação-local--doca-09), a loja fica à direita, depois do carro estacionado. Usa **E** junto ao balcão. As facas partilham os dez atalhos com as armas, pela ordem de compra. **K** abre o inventário e **Q** recupera a peça anterior.

| Modelo | Tecla na Doca 07 e na Baía | Ao sacar | Inspeção |
| --- | --- | --- | --- |
| Vórtice · Karambit | 8 | Giro e toque breve do anel, 0,72 s | Volta completa com pausa sobre o perfil, 2,72 s |
| Dueto · Butterfly | 9 | Abertura em tempos alternados, 0,90 s | As duas peças abrem, cruzam e voltam a alinhar com o verso à vista, 3,48 s |
| Vazante · Skeleton | 0 | Fricção de tecido e toque metálico, 0,67 s | Rotação pelo recorte central, suspensão e regresso, 3,18 s |

**F** inspeciona. Na Baía, se estiveres junto de um carro, **F** mantém a interação com o veículo. **I** permite inspecionar também nesse contexto. O botão esquerdo inicia o ataque rápido e o direito o ataque forte. Cada clique inicia um gesto. Podes interromper uma inspeção com um ataque. A extração do modelo e os dois ataques vão até ao fim. **F1** reduz o movimento. Na Doca, **Esc** pausa o gesto e **B** liga ou desliga o som.

O som de cada botão tem duas variantes. No ar ouve-se apenas o movimento. Um contacto acrescenta uma segunda voz, escolhida entre personagem, parede mineral, metal, vidro e madeira. Na Doca 07, aproxima-te de uma das duas barreiras laterais junto ao ponto de partida. Os painéis repetem os quatro acabamentos das paredes da Baía. A escolha de superfície usa a mesma classificação do resto do jogo.

A revisão é audiovisual. Os contactos não alteram a vida, as munições, os veículos ou a pontuação. Na Baía, o servidor valida o gesto e determina o contacto. O jogador local ouve o movimento imediatamente. Os observadores próximos recebem o gesto e o som sem duplicar o som do próprio jogador.

## Fontes

- [Cena Blender e FBX aprovados](../../Assets/Facas/Facetas/Modelos/02/) · [curvas de apresentação](../../Assets/Facas/Facetas/Modelos/02/motion.py) · [gerador das chaves do motor](../../Tools/facetas_curves.py).
- [Animação de primeira e terceira pessoa](../../Source/Fuga/Gameplay/Equipamento/FugaFacetas.cpp) · [sons e superfícies](../../Source/Fuga/Audio/FugaFacetAudio.cpp) · [eventos em rede](../../Source/Fuga/Gameplay/Equipamento/FugaFacetNetwork.cpp).
- [Fontes e sincronização do áudio](../../Assets/Facas/Facetas/Audio/README.md) · [importador Unreal 5.9](../../Tools/import_facetas02.py). Usa `-FacetasAudioOnly` para reimportar apenas o som. A importação completa requer `-run=pythonscript -AllowCommandletRendering -RenderOffscreen` para compilar o material. O conteúdo ativo está em [Approved](../../Content/Fuga/Facetas/Approved/).

## Regressão

Para verificar a identidade e a ordem dos efeitos sem usar o dispositivo de áudio, usa `Tests/Facetas.ps1 -DebugGame -OfflineMix`. No Unreal 5.9 desta máquina, o modo determinístico do editor registou intervalos a dobrar entre eventos. Serve para reconhecer os sons. Para verificar o ritmo, usa a captura em tempo real.

Executa `Tests/Facetas.ps1 -DebugGame` para verificar as 20 ondas, as superfícies, o ar, a entrada das teclas e a pose nos três modelos. Acrescenta `-WithAudio` para gravar a saída do motor em tempo real e comparar os 21 eventos com os WAV de origem, por ordem, com NumPy e SciPy. O ensaio avisa se o dispositivo de áudio ficar sem dados. Usa `-Reel` para uma sequência silenciosa com 24 amostras por segundo. Usa `Tests/Walkthrough.ps1 -DebugGame -Scenario Facets` na Baía e acrescenta `-Pair` para verificar a seleção replicada.
