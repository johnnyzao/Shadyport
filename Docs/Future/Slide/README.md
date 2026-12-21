# Futuro · Deslize da personagem

Retirado do jogo em 21 de dezembro de 2026 por decisão do jogador. Ctrl agacha mesmo a correr. A derrapagem dos veículos é independente. As instruções abaixo descrevem a versão antiga.

## Recuperar a implementação

O commit `f25ed264` contém a implementação anterior à remoção, com alguns nomes anteriores à tradução das pastas. Consultar o histórico por componente e adaptar apenas os trechos necessários. O banco antigo pode aparecer como `Gesto11.bin`. A raiz local tinha também alterações por integrar, incluindo um segundo banco para a Raven.

1. Em ShadyportKeys e ShadyportCharacter, recuperar a ação com duas atribuições, partilha de Ctrl e leitura dos perfis. Em ShadyportLocomotion e ShadyportGlideMotion, recuperar o impulso, a previsão, o pedido numerado ao servidor e a replicação do estado. O impulso travava após 70 ms, saía a 175 cm/s e tinha 240 ms de espera.
2. Em ShadyportMotionPlayer, recuperar os IDs 11, 12 e 13 e gerar de novo os dois bancos Gesture11 com as mesmas pistas. Manter o ID 23 retirado. Em ShadyportBodyMesh e ShadyportRig, rever a fase dos pés, a bacia, os joelhos, a arma e a câmara. As pistas laterais Cut e Lower vinham das tomadas CMU 127_13 e 133_01 de Tools/BakeLocomotion.py.
3. Rever a altura de tiro em ShadyportShot e a dispersão em ShadyportFpsRules. Em ShadyportFootAudio recuperar as oito variantes Movement12 (dois pisos, quatro tomadas) com ganho 0,57. Rever importadores, inventário, diagnóstico e localização.
4. Recuperar os cenários antigos de ShadyportLocomotionTest, ShadyportPoseMotionTest e field_inventory.py. Comparar a [referência frontal](../../Identity/FrontSlide/README.md), as entradas laterais, os dois ombros, o teto baixo e o uso de placas. Testar em Development a 60 Hz, a solo e em rede com 50 ms de atraso, alternando quem controla a personagem.

## Controlos anteriores

Para deslizar, prime Ctrl durante o sprint no chão, já a pelo menos 640 cm/s. A trajetória determina se o deslize é frontal ou lateral. Dura até 0,54 s. Mantém Ctrl para terminar agachado ou larga para te levantares se houver espaço.

**Agachar** e **Deslizar** são ações separadas em **Definições → Teclas**. Partilham Ctrl por defeito e podem ter a mesma tecla. Com teclas diferentes, a de agachar nunca desliza, mesmo em corrida, e a de deslizar só atua durante o sprint e termina de pé, salvo se a tecla de agachar estiver premida ou faltar espaço. Para as voltar a juntar, atribui a mesma tecla às duas. Os perfis antigos conservam nas duas ações a tecla que tinham.

## Estudo dos deslizes · 18 de dezembro de 2026

Estado à data do estudo, em revisão. O Gesto 11 era a predefinição. A alternativa mistura a orientação da bacia com a pose, conserva a passada na entrada e acompanha o peito ao rodar com arma. As entradas duram 180 ms de frente e 205 ms de lado, com 235 ms no regresso à locomoção. O impulso da cápsula mantém os 540 ms.

O frontal de mãos livres usa M_Relaxed_Slide_FootOut_Into_Lfoot, M_Relaxed_Slide_FootOut_Loop e M_Relaxed_Slide_FootOut_Out_Moving_Run do Game Animation Sample da Epic (Fab, licença de conteúdo do Fab). Tools/Atelier/SlideGASPExport.py e BakeSlideGASP.py produzem Content/Shadyport/Motion/SlideGASP.bin para o SK_Thief, 91 amostras a 60 Hz. A classificação das diagonais continua a seguir o impulso de jogo.

Para QA em Development, Tools/Atelier/Slide.ps1 GASP e Tools/Atelier/Slide.ps1 Gesture11 selecionam o estudo e a referência. Na TestZone, usar -ShadyportPoseMotionTest -PoseSlides -PoseSkin=<pasta> a 60 Hz com Shadyport.SlideGASP a 0 e 1 em execuções separadas. Verificar com Tests/amplitudes.py e Tests/skin.py. A conclusão dos 15 gestos confirma apenas que os impulsos arrancaram.

A comparação da DLL 7523 mediu 173,8° de rotação máxima da coluna na referência e 38,5° no estudo. A malha ainda falha a tolerância de 1,2 cm, sobretudo entre a canela e a coxa oposta nos laterais e entre o antebraço e a coxa no frontal sem arma. Rever também a anca na recuperação e o punho de apoio. A validação completa contra os objetos empunhados está pendente. Não promover esta versão.
