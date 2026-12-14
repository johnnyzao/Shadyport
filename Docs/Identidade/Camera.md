# FUGA · Duas perspetivas a pé

**Identidade aprovada · 13 de dezembro de 2026**

A pé, podes jogar em primeira ou em terceira pessoa e mudar a qualquer momento. A terceira dá-te visão periférica para acompanhar a rua e os colegas. A primeira deixa-te olhar pela mira sem perderes de vista o ponto que escolheste. Dentro de um veículo, todos os lugares usam exclusivamente a terceira pessoa.

## Como se joga

Em **Definições → Perspetiva**, escolhe entre três vistas:

- **Automática (predefinida).** Em jogo normal ficas em terceira pessoa. O botão direito entra em primeira pessoa pela mira do modelo. Quando sais da mira, voltas à terceira. Podes disparar só com o botão esquerdo, mantendo a terceira pessoa e o campo de visão normal.
- **Primeira (1.ª).** Jogas em primeira pessoa e, ao apontar, enquadras a mira do modelo.
- **Terceira (3.ª).** Jogas em terceira pessoa e, ao apontar, a câmara aproxima-se sobre o ombro.

Em **Modo de mira**, **Segurar** mantém a mira ativa enquanto carregas no botão direito. É o modo predefinido. Com **Alternar**, um toque ativa a mira e o seguinte desativa-a. O disparo, por si só, mantém a perspetiva e o campo de visão atuais nos três modos.

Em **Ombro**, escolhes de que lado fica a câmara de terceira pessoa:

- **Automático (predefinido).** Começa sobre o ombro direito. Se uma parede, um carro ou uma esquina fecharem esse lado, a câmara passa para o ombro esquerdo e volta à direita quando o lado direito fica livre durante um instante. Num corredor fechado dos dois lados, fica onde está.
- **Direito** e **Esquerdo.** A câmara fica sempre sobre o ombro escolhido.

**N**, por defeito, troca de ombro a qualquer momento, também a meio de um combate e com a mira ativa. A troca dura **180 ms** (**50 ms** com movimento reduzido) e mantém-se até ao fim da partida sem alterar a escolha guardada. Ao mudar de ombro, a mira continua sobre os alvos distantes. Junto a uma parede, a vista não roda para o obstáculo. O servidor recebe o lado da câmara com cada disparo.

No carro, o condutor e os passageiros usam a vista exterior. Entrar cancela a mira, mesmo a meio da transição, e sair recupera a perspetiva escolhida a pé.

## Controlos no Unreal

A escolha de perspetiva aplica-se à Baía e à Zona de testes. **Z**, por defeito, alterna diretamente entre as duas vistas fixas e guarda a escolha. Podes reatribuir o atalho em **Teclas** e voltar a **Automática** em **Perspetiva**. **Trocar de ombro** também se reatribui em **Teclas**.

Se pedires a outra vista durante uma troca, a câmara inverte o percurso no ponto em que vai.

O percurso completo dura **150 ms para entrar** e **100 ms para voltar**. O rato continua ativo durante a troca. O movimento reduzido encurta o percurso e a transição, que dura **50 ms** em qualquer direção.

## Critérios de aceitação

1. Na Baía, manter a orientação do rato ao atravessar uma silhueta com o retículo, ao disparar e ao trocar de vista nos dois sentidos. A deslocação lateral da câmara produz paralaxe natural nos objetos próximos. Repetir junto a uma parede, sem atravessar a fachada nem ver o interior da personagem.
2. Na Baía ou na Zona de testes, verificar que o botão esquerdo sozinho dispara em terceira pessoa com o campo de visão normal. Confirmar a entrada pela mira ao premir o botão direito e o regresso à vista de jogo ao largá-lo nos sete modelos.
3. Experimentar **Alternar** com dois toques em **Automática**. Confirmar que **Primeira** conserva a vista ao terminar a mira e que **Terceira** continua sobre o ombro ao apontar. Alternar entre as duas com o atalho e recuperar **Automática** nas Definições.
4. Entrar no carro a partir de cada vista e a meio da troca. Verificar condutor e passageiros, incluindo a saída em andamento e a recuperação da vista a pé.
5. Encostar a personagem a uma parede do lado direito em **Ombro · Automático** e confirmar que a câmara passa para a esquerda sem atravessar a parede nem puxar a mira. Afastar e confirmar o regresso à direita. Trocar de ombro com **N** a pé, a correr e com a mira ativa.
6. Repetir com movimento reduzido e a 30, 60 e 120 FPS. Medir a duração nos dois sentidos e avaliar com o jogador se consegue recuperar a visão lateral sem perder a orientação.

## Ensaios no Unreal 5.9

O ensaio na Baía verificou a troca em movimento, o centro da vista, o recuo junto a uma parede, a inversão durante a mira, a saída do condutor em andamento e a vista do passageiro ao entrar e sair. As cadências da tabela são passos fixos de simulação. A medição vai do comando à primeira amostra da vista estabilizada.

| Simulação | Entrar em primeira | Voltar à terceira | Entrar com movimento reduzido |
| --- | ---: | ---: | ---: |
| 30 FPS | 200 ms | 133 ms | 100 ms |
| 60 FPS | 167 ms | 117 ms | 67 ms |
| 120 FPS | 158 ms | 108 ms | 58 ms |

Para repetir no projeto, usa `Tests/Walkthrough.ps1 -Scenario PerspectiveTest` na Baía. Os ensaios a 60 FPS passaram nos sete modelos, nas vistas fixas e na troca por **Z**. O ensaio `Tests/Walkthrough.ps1 -Scenario Settings` confirmou a seleção dos três modos e a gravação da preferência.
