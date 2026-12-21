# Gesto 11 no Shadyport

A versão aprovada de 15 de dezembro de 2026 é a sequência de 28 ações de `output/gesto-11`, com Lastro, Eco, recuos independentes, salto em corrida e a última correção da perna que acompanha o deslize. O jogo lê `Content/Shadyport/Motion/Gesto11.bin` através do sistema de ficheiros do Unreal. A pasta está incluída em UFS. O jogo funciona sem Chrome e sem a pasta de estudo.

## Reproduzir

Com Unreal 5.9, Chrome e Playwright, executar `node Tools/Atelier/BakeGesture11.cjs` na raiz do Shadyport. O segundo argumento opcional é a pasta da galeria aprovada. O exportador usa a hierarquia real de SK_Ladrao, verifica as transformações e escreve 2 449 amostras incluindo os fins dos ciclos. SHA-256 da entrega aprovada `1bcbaa12742992adaccda871e17b823ef65d0f98269b8b99dc1c5faf2d92e2a7`.

## Reprodução e limites

A animação em terceira pessoa com mãos livres usa as rotações locais e a posição da bacia. A transição normal dura 160 ms. O equipamento mantém a sua camada de tronco e braços. As velocidades de deslocação, a colisão e a altura dos saltos continuam a cargo do CharacterMovement. A fase aérea acompanha a velocidade vertical. O salto parado combina os segmentos de subida, queda e aterragem. O salto em corrida entra na impulsão da pista 27. Os deslizes entram no início do impulso físico e continuam a recuperação após a saída da cápsula baixa. Uma ordem nova pode interromper a recuperação.

O planeio e a natação correspondem aos modos de voo e natação do Unreal. Subir um obstáculo não tem ação de jogo dedicada. O recuo agachado usa a elevação do passo baixo com o pé dirigido para trás, porque não havia uma pista própria na galeria.

## Verificação

Em desenvolvimento, no modo de jogo da Base e com as mãos livres, `-Gesture11Clip=N` reproduz uma das 28 ações completas no lugar, de 0 a 27, incluindo a altura visual do salto. Usar 11 para o deslize frontal, 12 e 13 para os laterais, 22 para a subida, 26 para o salto completo e 27 para o salto em corrida.

Na Baía, `-game -ShadyportWalkthrough -ShadyportLocomotionTest -ShadyportMotionCheck -ShadyportFreeHandsTest` verifica as amostras no esqueleto e o percurso de locomoção. Para um ensaio sem render adicionar `-nullrhi -benchmark -fps=90`. Procurar `Gesto11 parity` e `SHADYPORT_TEST` no log. O primeiro compara as pistas com o ficheiro exportado. O segundo avalia o jogo com os controlos e a física ativos.

## Braço esquerdo com equipamento

A referência desta camada é a [interação com itens](../../.runtime/previews/gesto-11/itens/index.html) do commit `b93e534`. Em terceira pessoa, `FShadyportFreeArm` usa as 12 poses de controlo, os ciclos de 1,28 s, 0,60 s e 0,51 s e a resposta de 215 ms da mira. A camada entra nos últimos 35% do gesto de sacar e precede a troca de ombro. A mão direita mantém a trajetória do jogo.

Depois de compilar ShadyportEditor Win64 DebugGame, executar `node Tests/gesture11_arm.cjs` na raiz. Acrescentar `--dx12` para renderizar ou `--30fps` para o ensaio em partida a 30 fps. O teste lê a galeria no Chrome sem alterar os ficheiros. Compara 2 434 amostras da MK4-A e da PX9-S em cinco ossos, da clavícula ao indicador, com a mesma postura de entrada. Verifica separadamente a pose final em partida com `ShadyportAimPoseTest`. A comparação angular isola a camada do braço e não mede a equivalência visual do corpo inteiro.

## Salto GASP (aprovado a 18 de dezembro de 2026)

O salto, a queda e a aterragem aprovados vêm de `Content/Shadyport/Motion/SaltoGASP.bin`: mocap do Game Animation Sample da Epic (Fab, UE 5.9, licença de conteúdo do Fab) adaptado ao SK_Ladrao nas mesmas 25 pistas do Gesto 11. Substitui as pistas 14, 15, 25 e 27 e traz os seus próprios tempos. O salto parado e o salto em corrida têm descida própria. A queda em loop só entra quando a queda ultrapassa a velocidade do salto, e essa queda termina na aterragem. É a predefinição em todas as versões, incluindo a distribuição. Em desenvolvimento, o salto antigo do Gesto 11 fica disponível só para comparação: `.\Tools\Atelier\Jump.ps1` alterna a sessão Live aberta pela porta MCP, sem consola (`GASP` ou `Gesto11` força um dos lados), e também servem `Shadyport.Jump 1` / `0` na consola.

Para reproduzir:
1. Correr `Tools/Atelier/JumpGASPExport.py` no projeto do GASP, com `SHADYPORT_SALTO_OUT` a indicar o JSON de saída.
2. Correr `Tools/Atelier/Gesture11Ref.py` no Shadyport, com `SHADYPORT_GESTURE11_REF` a indicar o JSON de saída.
3. Executar `python Tools/Atelier/BakeJumpGASP.py --gasp <gasp.json> --thief <ladrao.json> --report <relatório>`.

O bake mantém as rotações dentro dos limites articulares, medidos pelo ângulo total em relação à pose de referência. Sobe a bacia onde um pé desceria mais de 1,2 cm abaixo do chão e devolve erro se algum limite falhar. `--from-gesto11` gera um ficheiro com as pistas aprovadas, para confirmar que a alternativa ligada fica idêntica ao Gesto 11.

## Locomoção GASP (em revisão) e porte da arma para cima (aprovado a 18 de dezembro de 2026)

Estudo A/B, ainda não aprovado. Só existe em desenvolvimento e o jogo arranca com o Gesto 11.

**Locomoção.** `Content/Shadyport/Motion/LocomocaoGASP.bin` traz 16 ciclos Neutral do Game Animation Sample (Fab, UE 5.9, licença de conteúdo do Fab), adaptados ao SK_Ladrao nas pistas do Gesto 11 com o mesmo retarget e os mesmos limites do salto. Substituem Idle, Walk, Run, Sprint, Back, RunBack, Left, Right, as diagonais, Crouch, LowWalk, LowLeft, LowRight e as viragens no sítio. Cada ciclo é um passo completo que começa no apoio do pé esquerdo, para a fase passar de um andamento ao seguinte no mesmo pé. A cadência acompanha a velocidade da cápsula entre 0,75× e 1,4× da tomada original. O arranque e a paragem do Gesto 11 ficam de fora e os ciclos fazem a transição direta para o idle. Os deslizes, a subida, o planeio e o salto GASP aprovado não mudam. As velocidades das tomadas são: passo 200, corrida 500, sprint 700, laterais 350, trás 150/300 e agachado 225/200 cm/s.

**Porte da arma (aprovado a 18 de dezembro de 2026).** Todas as armas vão para cima: a arma vai de pé, só na mão direita e ao lado da cabeça, com o punho à altura do ombro e o cano para o céu (`Shadyport.CarryUp`, 84°). O braço esquerdo fica solto e balança com a passada. Vale com o Gesto 11 e com o GASP. O porte antigo com uma mão ao lado da perna e os estudos de duas mãos em baixo e de pistola em cima foram retirados no mesmo dia. As transições seguem o relógio do gesto de sacar e guardar (Gesto10): ao guardar, a arma desce à medida que o gesto recua; ao sacar, sobe do coldre direto para cima no último terço do gesto. Ao trocar de arma, o gesto vira no coldre: uma arma entra e a outra sai no mesmo movimento, sem a mão vazia voltar ao repouso. Ao recarregar ou deslizar, desce em 0,2 s; ao apontar, sai do porte com a mesma curva com que entra a pose de mira (envelope de 215 ms). Agachado, ficam as camadas próprias dessa ação. Os testes oficiais fazem-se com a MK4-A; a pistola antiga (`SM_Carvao`) continua partida.

Para alternar na sessão Live, sem consola: `.\Tools\Atelier\Locomotion.ps1` alterna a locomoção. `GASP` liga a locomoção GASP e `Gesto11` volta ao aprovado. Na linha de comando, usar `-LocomotionGASP`.

**Camadas do porte em pé · em revisão.** Na TestZone a solo, em desenvolvimento, `Insert` alterna A (porte atual, predefinido) e B (`Shadyport.CarryLayers`). Experimentar em corrida e sprint com a MK4-A ou a PX9-S e trocar de ombro com `N`. A escolha é local e não fica guardada. A variante B lê a passada normalizada, mistura o braço livre com a tomada correspondente de `LocomocaoGASP.bin` e usa rotações relativas à média da tomada na coluna, pescoço e clavículas antes de resolver a pega. Ao apontar, a camada de passada perde peso. Em B, as correções finais do pescoço, ombros, pulsos, pernas e pés continuam ativas em pé com arma, incluindo a mira. A pega é ajustada por arma e por ombro. A rotação extra da coronha da MK4-A desaparece ao apontar. A raiz e a bacia seguem A. O banco de locomoção selecionado mantém-se. A promoção de B depende da aprovação do jogador.

**Cobertura do porte B · 18 de dezembro de 2026.** Nas configurações testadas, MK4-A e PX9-S passaram. R-880, AWX, KA-47, MX7 e GR-12 respeitam as amplitudes mas atravessam o corpo. Os sete utilitários mantêm os desvios articulares de A. Rever a pega ao trocar de GR-12 para Névoa à direita. Manter A como predefinição. O ensaio de rede com B está separado das partidas normais pelo argumento de teste `-ShadyportGestureNet` em clientes da TestZone.

Com o módulo Development atualizado, executar `python Tests/carry_testzone.py catalog` e repetir com `--control` para A. Em cada pasta de saída, usar `Tests/carry_catalog.py` para confirmar a presença dos modelos, `Tests/amplitudes.py` para os limites e `Tests/skin.py` para os contactos. A captura recolhe um em cada três vértices em todos os fotogramas da janela medida. Para rede, usar `python Tests/carry_testzone.py net` com e sem `--control`. O teste de rede cobre MK4-A e PX9-S com dois clientes locais. Para tempos, correr `python Tests/carry_testzone.py pairs` e analisar o ficheiro `pairs.log` com `Tests/carry_fps.py`. A sequência emparelhada começa em A, alterna para B, repete B e volta a A em cada movimento.

Para repetir a comparação, usar a TestZone com `?Admin?Parque?Profile=1?Kit`, renderização, passo fixo a 60 Hz, `-ShadyportPoseMotionTest -PoseLayerAB -PoseEveryFrame -PoseSkin=<pasta>` e o log `run.log` na mesma pasta. O teste prime Insert uma vez, pelo que a execução A arranca com `-CarryLayers` e a B sem esse argumento. Guardar as duas execuções em pastas novas separadas e esperar que terminem antes de abrir os binários. Correr `python Tests/carry_layers.py <A> <B>` para isolamento e `Tests/amplitudes.py` e `Tests/skin.py` em cada pasta para anatomia.

Para reproduzir:
1. Correr `Tools/Atelier/LocomotionGASPExport.py` no projeto do GASP, com `SHADYPORT_LOCOMOCAO_OUT` a indicar o JSON de saída.
2. Executar `python Tools/Atelier/BakeLocomotionGASP.py --gasp <gasp.json> --thief <ladrao.json> --report <relatório>`, com o `ladrao.json` do `Gesture11Ref.py`.

O bake de 18 de dezembro não ultrapassa nenhum limite articular. Travou o joelho esquerdo em 149,5° (vinha a 151,2°) e o tornozelo direito em 49,5° (vinha a 50,4°). A bacia sobe no máximo 1,7 cm no agachado para os pés não atravessarem o chão.

## Agachamento em oito direções · predefinição de 18 de dezembro de 2026

Ativo por defeito. Nas sessões Live, usar `Tools/Atelier/Locomotion.ps1 -Agachado 0` para comparar com o anterior e `-Agachado 1` para voltar. Se o ficheiro estiver ausente ou inválido, o jogo usa o agachamento anterior. Mantém a seleção de locomoção em pé. Com arma em descanso, o tronco e o braço livre acompanham a passada desarmada. O braço da arma mantém o porte aprovado ao alto. A mira e o disparo recuperam a pega da arma.

Origem no Game Animation Sample da Epic (Fab, licença do conteúdo Fab), UEFN Mannequin, M_Neutral_Crouch_Idle_Loop e M_Neutral_Crouch_Loop_{F,LL,RR,B,FL,FR,BL,BR}. Exportar como na secção de locomoção e passar `--crouch-only --out Content/Shadyport/Motion/CrouchGASP.bin` ao BakeLocomotionGASP.py. Os índices 28–32 são exclusivos deste ficheiro. A correção de apoio da passada frontal usa o ciclo de 55 intervalos dessa tomada.

Na TestZone, Development a 60 Hz, `-ShadyportPoseMotionTest -CrouchGASP -PoseSkin=<pasta>`, passaram pose_motion e as medições de articulações e colisões da pele em 288 amostras de low e low_walk (designs 0 e 1, dois ombros). A recolha guarda um fotograma em cada dois e não devolveu a malha das armas. Falta validar as pegas e os canos, os restantes sentidos, as transições, a mira em baixo e o corpo desarmado. Evidência local em `output/crouch-8way-1218/v6/`.

## Estudo dos deslizes · 18 de dezembro de 2026

Em revisão. O Gesto 11 continua ativo por defeito. A alternativa mistura a orientação da bacia com a pose, conserva a passada na entrada e acompanha o peito ao rodar com arma. As entradas duram 180 ms de frente e 205 ms de lado, com 235 ms no regresso à locomoção. O impulso da cápsula mantém os 540 ms.

O frontal de mãos livres usa M_Relaxed_Slide_FootOut_Into_Lfoot, M_Relaxed_Slide_FootOut_Loop e M_Relaxed_Slide_FootOut_Out_Moving_Run do Game Animation Sample da Epic (Fab, licença de conteúdo do Fab). Tools/Atelier/SlideGASPExport.py e BakeSlideGASP.py produzem Content/Shadyport/Motion/SlideGASP.bin para o SK_Ladrao, 91 amostras a 60 Hz. A classificação das diagonais continua a seguir o impulso de jogo.

Para QA em Development, Tools/Atelier/Slide.ps1 GASP e Tools/Atelier/Slide.ps1 Gesto11 selecionam o estudo e a referência. Na TestZone, usar -ShadyportPoseMotionTest -PoseSlides -PoseSkin=<pasta> a 60 Hz com Shadyport.SlideGASP a 0 e 1 em execuções separadas. Verificar com Tests/amplitudes.py e Tests/skin.py. A conclusão dos 15 gestos confirma apenas que os impulsos arrancaram.

A comparação da DLL 7523 mediu 173,8° de rotação máxima da coluna na referência e 38,5° no estudo. A malha ainda falha a tolerância de 1,2 cm, sobretudo entre a canela e a coxa oposta nos laterais e entre o antebraço e a coxa no frontal sem arma. Rever também a anca na recuperação e o punho de apoio. A validação completa contra os objetos empunhados está pendente. Não promover esta versão.
