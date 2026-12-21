# Shadyport · Locomoção a pé

Ctrl agacha enquanto estiver premido. Agachado é a postura mais baixa. A velocidade máxima agachado é 300 cm/s e a semi-altura da cápsula é 59 cm.

Durante o sprint, Ctrl também agacha. A tecla pode ser alterada em Definições → Teclas. O [deslize foi retirado](Future/Slide/README.md).

**Disparar a correr.** Um novo clique de disparo com a tecla de correr premida cancela o sprint e dispara logo, no chão ou a meio de um salto. No ar conserva-se o balanço. No chão a velocidade passa à de corrida normal enquanto disparas. Com a tecla ainda premida, o sprint volta 0,45 s depois do último tiro. Voltar a premir a tecla de correr durante o disparo larga o gatilho e retoma o sprint.

O ensaio `Tests/Walkthrough.ps1 -Scenario LocomotionTest -Render -Fps 60 -NoCapture` verifica a passagem de sprint para agachamento, a deslocação agachada e o salto em corrida. Para rede, acrescenta `-Pair -LagMs 50` e repete com `-ClientLocomotion`.

## Mudança de direção e ombros com arma · 16 de dezembro de 2026

Fora da mira o corpo vira-se para o caminho. A rotação visível acelera e trava de forma contínua, sem alterar a velocidade nem a colisão. Enquanto o corpo roda, as pernas usam a passada em frente. Uma passada nova só entra quando a direção se mantém durante 0,1 s e continua na mesma fase do ciclo. A apontar, mantêm-se os passos laterais e o recuo, trocados quando a arma está no ombro esquerdo.

Com a arma em baixo, o tronco, o pescoço e os braços seguem o Gesto 11. Ao apontar, o peito abre para o alvo e fica a 30° na MK4-A e a 12° na PX9-S, sem mover as mãos nem a arma. Estes ângulos foram estudados no Clay Graph com o esqueleto do Ladrão e estão em `AimChest`. As clavículas têm um limite suave.

Na Baía, `-game -ShadyportPoseMotionTest` percorre as poses nos dois ombros, a recarga e seis trocas rápidas de teclas. Acrescentar `-PoseShots=<pasta>` para guardar imagens e procurar `SHADYPORT_TEST` no log.

## Referência aprovada e captura de movimento · 13 de dezembro de 2026

A personagem usa captura de movimento do [CMU Graphics Lab](https://mocap.cs.cmu.edu/), com financiamento NSF EIA-0196217. Conversão BVH por Bruce Hahne, distribuída no [arquivo CMU](https://github.com/una-dinosauria/cmu-mocap/tree/09a07f54f3bbb58797325f009282d0b2048a2871). A [nota de utilização](https://github.com/una-dinosauria/cmu-mocap/blob/09a07f54f3bbb58797325f009282d0b2048a2871/READMEFIRST.txt#L156-L162) permite projetos comerciais. Conservar estes créditos na distribuição.

| Gravação | Fotogramas originais a 120 Hz | Aplicação |
| --- | --- | --- |
| 09_01 | 8–96 | Ciclo de corrida frontal, bacia, tronco, joelhos, tornozelos e orientação dos pés |

Para regenerar os dados, executar `python -B Tools/BakeLocomotion.py` com NumPy e SciPy. O conversor verifica as assinaturas SHA-256, resolve a hierarquia BVH, adapta as medidas ao esqueleto e escreve [as pistas a 60 Hz](../Source/Shadyport/Visuals/Characters/ShadyportMotionData.inl). O [componente da personagem](../Source/Shadyport/Visuals/Characters/ShadyportBodyMesh.cpp) interpola estes dados diretamente no Unreal e ajusta as articulações ao piso. O deslocamento continua sob controlo da simulação. Não há ficheiros BVH a carregar em jogo nem sequências UAnimSequence novas no editor.
