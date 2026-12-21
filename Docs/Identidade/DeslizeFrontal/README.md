# Deslize frontal · referência de movimento do FUGA

Aprovado pelo jogador a 13 de dezembro de 2026. A referência é a forma como a personagem passa da corrida para os dois joelhos, conserva o impulso e volta a apoiar os pés. Referência histórica do [deslize retirado](../../Futuro/Slide/README.md).

| Entrada | Descida |
| --- | --- |
| ![Entrada](Locomocao-10-Entrada.png) | ![Descida](Locomocao-03-Frontal.png) |
| **Apoio visto de perfil** | **Saída** |
| ![Apoio](Locomocao-07-Joelhos.png) | ![Saída](Locomocao-11-Saida.png) |

## O que preservar

- À frente, o tronco permanece levantado e os pés seguem atrás. Os dois joelhos recebem o peso. A anca de lado pertence ao outro deslize.
- A ação dura 0,54 s. O peso da pose cresce com uma curva suave até 0,15 s e começa a aliviar aos 0,34 s. O filtro de entrada usa taxa de 21 por segundo e a saída usa 14.
- Na pose completa, a bacia tem como alvo (0, −16, 48) cm no espaço da malha. Os tornozelos ficam a 15 cm de cada lado e recuados 48 e 58 cm. O apoio corrige a altura pela sola. O tronco tem inclinação de −5°.
- Conservar a velocidade de entrada durante 0,07 s e desacelerar até 175 cm/s. A uma entrada de 860 cm/s, o percurso ensaiado mediu 229,50 cm aos 0,30 s e 305,18 cm aos 0,55 s.
- A corrida anterior pode receber captura de movimento. A contribuição da corrida termina até aos 75 ms da entrada. A curva frontal e os alvos de apoio mantêm a autoria original do FUGA.

## Como comparar uma revisão

Executar `Tests\Walkthrough.ps1 -Scenario LocomotionTest -Render -Fps 60` na raiz do projeto. Comparar as capturas indicadas e as linhas `FUGA_LOCOMOTION frontal=` com [Trajetoria.csv](Trajetoria.csv). As coordenadas estão em centímetros, relativas ao centro da personagem no piso plano. X aponta para a frente, Y para a direita e Z para cima. E e D identificam esquerda e direita.

Esta referência visual foi regravada no Unreal 5.9 com a corrida nova, a partir da curva frontal aprovada. Não existe uma gravação da sessão original do jogador. As 36 amostras incluem a saída e a desaceleração após soltar os comandos. Comparar também em movimento, porque a leitura do esqueleto pode variar um fotograma na transição.
