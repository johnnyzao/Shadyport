# Gesto 11 no Shadyport

A versão aprovada de 15 de dezembro de 2026 é a sequência de 28 ações de `output/gesto-11`, com Lastro, Eco, recuos independentes, salto em corrida e a última correção da perna que acompanha o deslize. O jogo lê `Content/Shadyport/Motion/Gesto11.bin` através do sistema de ficheiros do Unreal. A pasta está incluída em UFS. O jogo funciona sem Chrome e sem a pasta de estudo.

## Reproduzir

Com Unreal 5.9, Chrome e Playwright, executar `node Tools/Atelier/BakeGesto11.cjs` na raiz do Shadyport. O segundo argumento opcional é a pasta da galeria aprovada. O exportador usa a hierarquia real de SK_Ladrao, verifica as transformações e escreve 2 449 amostras incluindo os fins dos ciclos. SHA-256 da entrega aprovada `1bcbaa12742992adaccda871e17b823ef65d0f98269b8b99dc1c5faf2d92e2a7`.

## Reprodução e limites

A animação em terceira pessoa com mãos livres usa as rotações locais e a posição da bacia. A transição normal dura 160 ms. O equipamento mantém a sua camada de tronco e braços. As velocidades de deslocação, a colisão e a altura dos saltos continuam a cargo do CharacterMovement. A fase aérea acompanha a velocidade vertical. O salto parado combina os segmentos de subida, queda e aterragem. O salto em corrida entra na impulsão da pista 27. Os deslizes entram no início do impulso físico e continuam a recuperação após a saída da cápsula baixa. Uma ordem nova pode interromper a recuperação.

O planeio e a natação correspondem aos modos de voo e natação do Unreal. Subir um obstáculo não tem ação de jogo dedicada. O recuo agachado usa a elevação do passo baixo com o pé dirigido para trás, porque não havia uma pista própria na galeria.

## Verificação

Em desenvolvimento, no modo de jogo da Base e com as mãos livres, `-Gesto11Clip=N` reproduz uma das 28 ações completas no lugar, de 0 a 27, incluindo a altura visual do salto. Usar 11 para o deslize frontal, 12 e 13 para os laterais, 22 para a subida, 26 para o salto completo e 27 para o salto em corrida.

Na Baía, `-game -ShadyportWalkthrough -ShadyportLocomotionTest -ShadyportMotionCheck -ShadyportFreeHandsTest` verifica as amostras no esqueleto e o percurso de locomoção. Para um ensaio sem render adicionar `-nullrhi -benchmark -fps=90`. Procurar `Gesto11 parity` e `SHADYPORT_TEST` no log. O primeiro compara as pistas com o ficheiro exportado. O segundo avalia o jogo com os controlos e a física ativos.

## Braço esquerdo com equipamento

A referência desta camada é a [interação com itens](../../.runtime/previews/gesto-11/itens/index.html) do commit `b93e534`. Em terceira pessoa, `FShadyportFreeArm` usa as 12 poses de controlo, os ciclos de 1,28 s, 0,60 s e 0,51 s e a resposta de 215 ms da mira. A camada entra nos últimos 35% do gesto de sacar e precede a troca de ombro. A mão direita mantém a trajetória do jogo.

Depois de compilar ShadyportEditor Win64 DebugGame, executar `node Tests/gesto11_arm.cjs` na raiz. Acrescentar `--dx12` para renderizar ou `--30fps` para o ensaio em partida a 30 fps. O teste lê a galeria no Chrome sem alterar os ficheiros. Compara 2 434 amostras da Vaga e da Brasa em cinco ossos, da clavícula ao indicador, com a mesma postura de entrada. Verifica separadamente a pose final em partida com `ShadyportAimPoseTest`. A comparação angular isola a camada do braço e não mede a equivalência visual do corpo inteiro.

## Salto GASP (aprovado a 18 de dezembro de 2026)

O salto, a queda e a aterragem aprovados vêm de `Content/Shadyport/Motion/SaltoGASP.bin`: mocap do Game Animation Sample da Epic (Fab, UE 5.9, licença de conteúdo do Fab) adaptado ao SK_Ladrao nas mesmas 25 pistas do Gesto 11. Substitui as pistas 14, 15, 25 e 27 e traz os seus próprios tempos. O salto parado e o salto em corrida têm descida própria. A queda em loop só entra quando a queda ultrapassa a velocidade do salto, e essa queda termina na aterragem. É a predefinição em todas as versões, incluindo a distribuição. Em desenvolvimento, o salto antigo do Gesto 11 fica disponível só para comparação: `.\Tools\Atelier\Salto.ps1` alterna a sessão Live aberta pela porta MCP, sem consola (`GASP` ou `Gesto11` força um dos lados), e também servem `Shadyport.Salto 1` / `0` na consola.

Para reproduzir:
1. Correr `Tools/Atelier/SaltoGASPExport.py` no projeto do GASP, com `SHADYPORT_SALTO_OUT` a indicar o JSON de saída.
2. Correr `Tools/Atelier/Gesto11Ref.py` no Shadyport, com `SHADYPORT_GESTO11_REF` a indicar o JSON de saída.
3. Executar `python Tools/Atelier/BakeSaltoGASP.py --gasp <gasp.json> --ladrao <ladrao.json> --report <relatório>`.

O bake mantém as rotações dentro dos limites articulares, medidos pelo ângulo total em relação à pose de referência. Sobe a bacia onde um pé desceria mais de 1,2 cm abaixo do chão e devolve erro se algum limite falhar. `--from-gesto11` gera um ficheiro com as pistas aprovadas, para confirmar que a alternativa ligada fica idêntica ao Gesto 11.

## Locomoção GASP e porte da arma (em revisão desde 18 de dezembro de 2026)

Estudo A/B, ainda não aprovado. Só existe em desenvolvimento e o jogo arranca com o Gesto 11 e o porte com uma mão.

**Locomoção.** `Content/Shadyport/Motion/LocomocaoGASP.bin` traz 16 ciclos Neutral do Game Animation Sample (Fab, UE 5.9, licença de conteúdo do Fab), adaptados ao SK_Ladrao nas pistas do Gesto 11 com o mesmo retarget e os mesmos limites do salto. Substituem Idle, Walk, Run, Sprint, Back, RunBack, Left, Right, as diagonais, Crouch, LowWalk, LowLeft, LowRight e as viragens no sítio. Cada ciclo é um passo completo que começa no apoio do pé esquerdo, para a fase passar de um andamento ao seguinte no mesmo pé. A cadência acompanha a velocidade da cápsula entre 0,75× e 1,4× da tomada original. O arranque e a paragem do Gesto 11 ficam de fora e os ciclos fazem a transição direta para o idle. Os deslizes, a subida, o planeio e o salto GASP aprovado não mudam. As velocidades das tomadas são: passo 200, corrida 500, sprint 700, laterais 350, trás 150/300 e agachado 225/200 cm/s.

**Porte (estudo, não aprovado).** O porte aprovado continua a ser o de uma mão, com a rifle em baixo ao lado da perna (`Shadyport.Porte 0`, predefinido). A 18 de dezembro de 2026, o jogador esclareceu que «rifle para baixo» queria dizer esse porte, só com melhor animação. O estudo de duas mãos fica disponível em `Shadyport.Porte 1` (rifle em *low ready*) e em `Shadyport.Porte 2` (também a pistola em *high ready*). `Shadyport.Porte 3` põe todas as armas para cima: a arma vai de pé, só na mão direita e ao lado da cabeça, com o punho à altura do ombro e o cano para o céu (`Shadyport.PorteCima`, 84°). O braço esquerdo fica solto e balança com a passada. As transições seguem o relógio do gesto de sacar e guardar (Gesto10): ao guardar, a arma desce do porte para cima à medida que o gesto recua; ao sacar, sobe do coldre direto para cima no último terço do gesto. Ao trocar de arma, o gesto vira no coldre: uma arma entra e a outra sai no mesmo movimento, sem a mão vazia voltar ao repouso. Ao recarregar ou deslizar, desce em 0,2 s; ao apontar, sai do porte com a mesma curva com que entra a pose de mira. A pose parte da mira da própria arma. O ângulo do cano conta a partir da horizontal, e não da linha de mira: a corrida GASP inclina o peito para a frente e, contado a partir da mira, a descida dobrava. Na rifle a arma roda à volta do ombro direito, com o cano para baixo (`Shadyport.PorteBaixo`, 45° por defeito). Na pistola roda à volta do punho e aproxima-se do peito, com o cano para cima (`Shadyport.PorteAlto`, 70° por defeito). Ao apontar ou disparar, a arma volta à mira numa rotação contínua, com o envelope de 215 ms que já existia. Na Breaker, a mão esquerda fecha no guarda-mão também em baixo. O porte alto só vale para a pistola: numa rifle comprida, a mão de apoio subiria acima da cabeça. O porte alto da pistola ainda não foi visto no motor. Agachado e a deslizar, ficam as camadas próprias dessas ações.

Para alternar na sessão Live, sem consola: `.\Tools\Atelier\Locomocao.ps1` alterna a locomoção. `GASP` liga a locomoção GASP e `Gesto11` volta ao aprovado. O porte fica com uma mão, salvo com `-Porte 1|2`. Também servem `-Porte 0|1|2|3`, `-Baixo <graus>` e `-Alto <graus>`. Na linha de comando, usar `-LocomocaoGASP -PorteGASP`. Os testes oficiais fazem-se com a Breaker.

Para reproduzir:
1. Correr `Tools/Atelier/LocomocaoGASPExport.py` no projeto do GASP, com `SHADYPORT_LOCOMOCAO_OUT` a indicar o JSON de saída.
2. Executar `python Tools/Atelier/BakeLocomocaoGASP.py --gasp <gasp.json> --ladrao <ladrao.json> --report <relatório>`, com o `ladrao.json` do `Gesto11Ref.py`.

O bake de 18 de dezembro não ultrapassa nenhum limite articular. Travou o joelho esquerdo em 149,5° (vinha a 151,2°) e o tornozelo direito em 49,5° (vinha a 50,4°). A bacia sobe no máximo 1,7 cm no agachado para os pés não atravessarem o chão.
