# Shadyport · Duas perspetivas a pé

**Identidade aprovada · 13 de dezembro de 2026**

A pé, podes jogar em primeira ou em terceira pessoa e mudar a qualquer momento. A terceira dá-te visão periférica para acompanhar a rua e os colegas. A primeira deixa-te olhar pela mira sem perderes de vista o ponto que escolheste. Dentro de um veículo, todos os lugares usam exclusivamente a terceira pessoa.

## Câmara no carro

Na Baía, move o rato sem carregar em nenhum botão para olhar em redor do carro. Podes rodar a vista 360° e ajustar a altura sem mudar a direção do veículo. A câmara usa a sensibilidade do rato definida nos controlos.

**Desde 16 de dezembro de 2026**, a câmara segue o carro como no GTA V e no FiveM. Com o carro em andamento e o rato parado, a vista alinha-se atrás dele e acompanha as curvas com um ligeiro atraso. Numa derrapagem, roda em parte para o lado do movimento. O rato tem sempre prioridade: enquanto o moves, a vista é tua, e só volta para trás do carro 1,5 s depois de o largares. Com o carro parado, fica onde a deixaste. O condutor e os passageiros têm o mesmo comportamento.

Ao saíres do carro, a personagem vira-se para onde estavas a olhar e a vista mantém a inclinação, mesmo durante uma derrapagem.

## Como se joga

Em **Definições → Perspetiva**, escolhe entre três vistas:

- **Automática (predefinida).** Em jogo normal ficas em terceira pessoa. O botão direito entra em primeira pessoa pela mira do modelo. Quando sais da mira, voltas à terceira. Podes disparar só com o botão esquerdo, mantendo a terceira pessoa e o campo de visão normal.
- **Primeira (1.ª).** Jogas em primeira pessoa e, ao apontar, enquadras a mira do modelo.
- **Terceira (3.ª).** Jogas em terceira pessoa e, ao apontar, a câmara aproxima-se sobre o ombro.

Em **Modo de mira**, **Segurar** mantém a mira ativa enquanto carregas no botão direito. É o modo predefinido. Com **Alternar**, um toque ativa a mira e o seguinte desativa-a. O disparo, por si só, mantém a perspetiva e o campo de visão atuais nos três modos.

Em **Ombro**, escolhes de que lado fica a câmara de terceira pessoa:

- **Direito (predefinido).** A câmara fica fixa sobre o ombro direito.
- **Esquerdo.** A câmara fica fixa sobre o ombro esquerdo.

A câmara não muda de ombro automaticamente junto a paredes ou esquinas. **N**, por defeito (reatribuível em **Teclas**), troca de ombro a qualquer momento, também a meio de um combate e com a mira ativa. A troca dura **180 ms** e mantém-se até ao fim da partida sem alterar a escolha guardada. Ao mudar de ombro, a mira continua sobre os alvos distantes. Junto a uma parede, a vista não roda para o obstáculo. O servidor recebe o lado da câmara com cada disparo.

Em terceira pessoa, a personagem segura a arma do lado da câmara. Sobre o ombro direito, dispara com a mão direita. Sobre o ombro esquerdo, todo o corpo passa para a pose espelhada e a arma vai para a mão esquerda, com a coronha no ombro esquerdo e o cano junto da mira. As armas não se invertem: o modelo é o mesmo, empunhado por um canhoto. A passagem acompanha os 180 ms da câmara. Os deslizes e o andar lateral continuam a ler-se para o lado certo. Os consumíveis e a mala mantêm as poses da mão direita. Os outros jogadores veem o mesmo lado.

No carro, o condutor e os passageiros usam a vista exterior. Entrar cancela a mira, mesmo a meio da transição, e sair recupera a perspetiva escolhida a pé.

**Desde 17 de dezembro de 2026**, a câmara oficial de terceira pessoa segue o enquadramento de rua aberta escolhido no estudo 2b e aprovado pelo jogador. Sem mira, fica 195 cm atrás dos olhos, 62 cm para o lado do ombro e 12 cm acima, e o boneco aparece da cabeça às canelas no terço do lado da câmara. A apontar sobre o ombro, aproxima-se para 90 cm atrás, 64 cm para o lado e 4 cm acima, com a cabeça afastada do retículo. Junto a paredes, a câmara continua a encurtar como antes. O campo de visão é oficial e igual para todos: 94° sem mira e 85° a apontar sobre o ombro. Não há opção nas Definições nem tecla para o mudar, e o valor guardado por versões antigas é ignorado. As capturas do estudo estão em `output/` (local, 17 December 2026, version 3) e repetem-se com `Tests/Walkthrough.ps1 -Scenario CameraStudy -DebugGame -Render -CaptureDirectory <pasta>`.

**Desde 16 de dezembro de 2026.** Ao agachar em terceira pessoa, a câmara desce de 172 para 151 cm do chão, com uma transição de cerca de 150 ms. A apontar sobre o ombro, desce de 164 para 143 cm. São os mesmos 21 cm que a arma desce, para a vista manter a altura sobre ela. Assim, quem se abriga atrás de um carro vê e dispara menos por cima dele. O tiro acompanha a altura da câmara.

## Controlos no Unreal

A escolha de perspetiva aplica-se à Baía e à Zona de testes. **Z**, por defeito, alterna diretamente entre as duas vistas fixas e guarda a escolha. Podes reatribuir o atalho em **Teclas** e voltar a **Automática** em **Perspetiva**. **Trocar de ombro** também se reatribui em **Teclas**.

Se pedires a outra vista durante uma troca, a câmara inverte o percurso no ponto em que vai.

O percurso completo dura **150 ms para entrar** e **100 ms para voltar**. O rato continua ativo durante a troca.

## Critérios de aceitação

1. Na Baía, manter a orientação do rato ao atravessar uma silhueta com o retículo, ao disparar e ao trocar de vista nos dois sentidos. A deslocação lateral da câmara produz paralaxe natural nos objetos próximos. Repetir junto a uma parede, sem atravessar a fachada nem ver o interior da personagem.
2. Na Baía ou na Zona de testes, verificar que o botão esquerdo sozinho dispara em terceira pessoa com o campo de visão normal. Confirmar a entrada pela mira ao premir o botão direito e o regresso à vista de jogo ao largá-lo nos sete modelos.
3. Experimentar **Alternar** com dois toques em **Automática**. Confirmar que **Primeira** conserva a vista ao terminar a mira e que **Terceira** continua sobre o ombro ao apontar. Alternar entre as duas com o atalho e recuperar **Automática** nas Definições.
4. Entrar no carro a partir de cada vista e a meio da troca. Verificar condutor e passageiros, incluindo a saída em andamento e a recuperação da vista a pé. Confirmar que a vista volta para trás do carro com o rato parado, que o rato tem prioridade em andamento e que a vista não roda com o carro parado.
5. Confirmar que a câmara de terceira pessoa arranca sobre o ombro direito e se mantém desse lado junto a uma parede, sem trocar automaticamente. Trocar de ombro com **N** a pé, a correr e com a mira ativa, e confirmar que **Direito** e **Esquerdo** em **Definições** fixam o lado escolhido. Confirmar que a arma muda para a mão do lado da câmara, parado, a andar, a correr e a deslizar, e que outro cliente vê a mesma mão. Sobre o ombro esquerdo, disparar em primeira pessoa e largar a mira: o retículo continua sobre o mesmo ponto.
6. Repetir a 30, 60 e 120 FPS. Medir a duração nos dois sentidos e avaliar com o jogador se consegue recuperar a visão lateral sem perder a orientação.

## Ensaios no Unreal 5.9

O ensaio na Baía verificou a troca em movimento, o centro da vista, o recuo junto a uma parede, a inversão durante a mira, a saída do condutor em andamento e a vista do passageiro ao entrar e sair. As cadências da tabela são passos fixos de simulação. A medição vai do comando à primeira amostra da vista estabilizada.

| Simulação | Entrar em primeira | Voltar à terceira |
| --- | ---: | ---: |
| 30 FPS | 200 ms | 133 ms |
| 60 FPS | 167 ms | 117 ms |
| 120 FPS | 158 ms | 108 ms |

Para repetir no projeto, usa `Tests/Walkthrough.ps1 -Scenario PerspectiveTest` na Baía. O ensaio confirma a mão da arma nos dois ombros e o ponto visado ao entrar e sair da primeira pessoa sobre o ombro esquerdo (deriva medida de 0,02 cm). Corre-o com `-Render`: sem renderização, a pose da personagem não é calculada. O ensaio de pose de mira (`-ShadyportAimPoseTest`) aceita `-AimLeft` para repetir as verificações sobre o ombro esquerdo. Os ensaios a 60 FPS passaram nos sete modelos, nas vistas fixas e na troca por **Z**. O ensaio `Tests/Walkthrough.ps1 -Scenario Settings` confirmou a seleção dos três modos e a gravação da preferência.
