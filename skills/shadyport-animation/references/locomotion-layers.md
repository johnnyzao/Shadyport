# Camadas e locomoção

1. Identifica a fonte do deslocamento físico e da pose. Para mocap segue a seleção e o registo de origem de Assets.md. Confirma escala, hierarquia, pose de referência e eixos após retargeting.
2. Para a cadeia afetada, anota por ordem quem escreve cada transformação, em que espaço, com que peso e se soma ou substitui. Inclui correções posteriores à animação, mira, equipamento e IK.
3. Quando surgir uma rotação estranha, compara a transformação local e a acumulada antes e depois de cada camada no mesmo instante. Isola a primeira que introduz o erro. Evita anulá-lo com uma rotação inversa noutra camada.
4. Preserva passada, apoios e trajetória física ao sobrepor o gesto. Verifica mudanças de velocidade, direção e ombro durante o contacto. Resolve pegas sobre a pose composta e inspeciona novamente depois de qualquer ajuste tardio.
5. Testa pesos zero, intermédios e completos, assim como uma interrupção a meio da mistura. Procura saltos de posição, inversões articulares e correções que persistam no regresso ao repouso.
