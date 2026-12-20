# Shadyport · Câmara de terceira pessoa

**Identidade aprovada · 13 de dezembro de 2026 · primeira pessoa retirada a 18 de dezembro de 2026**

A pé e nos veículos, o Shadyport joga-se só em terceira pessoa. A vista sobre o ombro dá visão periférica para acompanhar a rua e os colegas. Apontar com o botão direito aproxima a câmara sobre o ombro. A primeira pessoa, com as definições, a tecla e os braços próprios, foi retirada a 18 de dezembro de 2026 para simplificar o desenho das armas e dos modelos. As decisões ficaram arquivadas em [Futuro · Primeira pessoa](../Futuro/PrimeiraPessoa/README.md).

## Câmara no carro

Na Baía, move o rato sem carregar em nenhum botão para olhar em redor do carro. Podes rodar a vista 360° e ajustar a altura sem mudar a direção do veículo. A câmara usa a sensibilidade do rato definida nos controlos.

Desde 19 de dezembro de 2026, a vista começa atrás do carro. Só o rato altera a orientação e a inclinação, mesmo em curvas e derrapagens. A regra vale para o condutor e os passageiros.

Ao saíres do carro, a personagem vira-se para onde estavas a olhar e a vista mantém a inclinação, mesmo durante uma derrapagem.

## Como se joga

Em **Modo de mira**, **Segurar** mantém a mira ativa enquanto carregas no botão direito. É o modo predefinido. Com **Alternar**, um toque ativa a mira e o seguinte desativa-a. O botão esquerdo, sozinho, dispara com a vista e o campo de visão atuais.

Em **Ombro**, escolhes de que lado fica a câmara de terceira pessoa:

- **Direito (predefinido).** A câmara fica fixa sobre o ombro direito.
- **Esquerdo.** A câmara fica fixa sobre o ombro esquerdo.

A câmara não muda de ombro automaticamente junto a paredes ou esquinas. **N**, por defeito (reatribuível em **Teclas**), troca de ombro a qualquer momento, também a meio de um combate e com a mira ativa. A troca dura **180 ms** e mantém-se até ao fim da partida sem alterar a escolha guardada. Ao mudar de ombro, a mira continua sobre os alvos distantes. Junto a uma parede, a vista não roda para o obstáculo. O servidor recebe o lado da câmara com cada disparo.

Em terceira pessoa, a personagem segura a arma do lado da câmara. Sobre o ombro direito, dispara com a mão direita. Sobre o ombro esquerdo, todo o corpo passa para a pose espelhada e a arma vai para a mão esquerda, com a coronha no ombro esquerdo e o cano junto da mira. As armas não se invertem: o modelo é o mesmo, empunhado por um canhoto. A passagem acompanha os 180 ms da câmara. Os deslizes e o andar lateral continuam a ler-se para o lado certo. Os consumíveis e a mala mantêm as poses da mão direita. Os outros jogadores veem o mesmo lado.

No carro, o condutor e os passageiros usam a vista exterior. Entrar cancela a mira, mesmo a meio da aproximação, e sair devolve a vista sobre o ombro.

**Desde 17 de dezembro de 2026**, a câmara oficial de terceira pessoa segue o enquadramento de rua aberta escolhido no estudo 2b e aprovado pelo jogador. Sem mira, fica 195 cm atrás dos olhos, 62 cm para o lado do ombro e 12 cm acima, e o boneco aparece da cabeça às canelas no terço do lado da câmara. A apontar sobre o ombro, a câmara fica 90 cm atrás, 64 cm para o lado e 4 cm acima. A experiência com 32 cm foi rejeitada em 20 de dezembro de 2026. Numa esquina lateral, o cenário determina a linha de tiro antes de se verificarem os impactos nas personagens. A trajetória parte de uma zona atingível do corpo, com passagem livre até ao ombro. A primeira colisão interrompe o tiro. Se o adversário sair da frente, o tiro segue a mesma reta até ao próximo obstáculo ou ao limite do alcance. Nas paredes laterais a cruz vermelha indica a posição horizontal do bloqueio à altura da mira. A bolinha mantém-se visível. O rasto visual parte do cano e termina no impacto. Se a cobertura tapar o cano, o rasto procura uma ligação livre à trajetória antes da esquina. Esta ligação não intervém no cálculo de dano. Agachado atrás de um carro ou de um muro baixo, o tiro sai do topo da cabeça exposta, no máximo à altura da câmara agachada, e a cruz vermelha marca o impacto real. A cobertura mais alta do que a cabeça continua a bloquear. No Pátio, `Shadyport.TestLowShot` compara a trajetória com e sem adversário, com e sem painel ao fundo, e mede o dano nos dois sentidos. Junto a paredes, a câmara continua a encurtar como antes. O campo de visão é oficial e igual para todos: 94° sem mira e 85° a apontar sobre o ombro. Não há opção nas Definições nem tecla para o mudar, e o valor guardado por versões antigas é ignorado. As capturas do estudo estão em `output/` (local, 17 December 2026, version 3) e repetem-se com `Tests/Walkthrough.ps1 -Scenario CameraStudy -DebugGame -Render -CaptureDirectory <pasta>`.

**Desde 16 de dezembro de 2026.** Ao agachar em terceira pessoa, a câmara desce de 172 para 151 cm do chão, com uma transição de cerca de 150 ms. A apontar sobre o ombro, desce de 164 para 143 cm. São os mesmos 21 cm que a arma desce, para a vista manter a altura sobre ela. Assim, quem se abriga atrás de um carro vê e dispara menos por cima dele. O tiro acompanha a altura da câmara.

## Luneta da Crag

**Desde 19 de dezembro de 2026**, a pedido do jogador, a Crag é a única exceção à vista sobre o ombro. Ao apontar, a câmara aproxima-se primeiro sobre o ombro e, a 90% da aproximação, passa para a cabeça da personagem e mostra a luneta. A lente acompanha a altura da arma, por isso, de pé ou agachado, o tracer sai do cano, por baixo da lente. A luneta abre a 30°. A roda do rato aproxima a imagem por etapas até 18° e 10° e afasta-a até 30°. A transição é suave. Nos dois limites, a roda continua reservada à luneta. Sair da luneta ou mudar de arma repõe os 30°. O rato abranda na mesma proporção e multiplica-se por **Sensibilidade da luneta**, em **Definições → Controlos**. Vai de 0,10 a 3,00 e começa em 1,00. A sensibilidade normal do rato não muda. O modo de mira (**Segurar** ou **Alternar**) é o mesmo das outras armas. Largar a mira, recarregar ou trocar de arma devolve a vista sobre o ombro. Não há braços nem arma em primeira pessoa.

Com a luneta, o servidor calcula o tiro a partir da mesma lente, o ponto de onde o jogador vê. A regra está em `ShadyportPerspective::Scoped` e vale para a câmara e para o tiro. `Tests/Walkthrough.ps1 -Scenario ViewTest -Render` confirma a posição, a ampliação e a saída, e guarda `CragScope.png` e `CragScopeShot.png`.

## Controlos no Unreal

As escolhas aplicam-se à Baía e à Zona de testes. **Trocar de ombro** (N) e a mira (botão direito) reatribuem-se em **Teclas**. O rato continua ativo durante a aproximação da mira e a troca de ombro.

## Critérios de aceitação

1. Na Baía, manter a orientação do rato ao atravessar uma silhueta com o retículo, ao disparar e ao entrar e sair da mira. A deslocação lateral da câmara produz paralaxe natural nos objetos próximos. Repetir junto a uma parede, sem atravessar a fachada nem ver o interior da personagem.
2. Na Baía ou na Zona de testes, verificar que o botão esquerdo sozinho dispara com o campo de visão normal e que o botão direito aproxima a câmara sobre o ombro (85°) e a devolve ao largar.
3. Experimentar **Alternar** com dois toques e **Segurar** com o botão premido.
4. Entrar no carro sem mira e a meio da aproximação. Verificar condutor e passageiros, incluindo a saída em andamento e o regresso à vista sobre o ombro. Confirmar que a vista mantém a orientação e a inclinação com o rato parado, em repouso e em andamento, até voltar a mexer o rato.
5. Confirmar que a câmara arranca sobre o ombro direito e se mantém desse lado junto a uma parede, sem trocar automaticamente. Trocar de ombro com **N** a pé, a correr e com a mira ativa, e confirmar que **Direito** e **Esquerdo** em **Definições** fixam o lado escolhido. Confirmar que a arma muda para a mão do lado da câmara, parado, a andar, a correr e a deslizar, e que outro cliente vê a mesma mão.

## Ensaios no Unreal 5.9

`Tests/Walkthrough.ps1 -Scenario ShoulderTest` verifica, na Baía, a descida ao agachar, o recuo junto a uma parede, o disparo sem zoom, a aproximação da mira sobre os dois ombros com o ponto visado mantido, a mão da arma em cada ombro, o condutor e o passageiro, a saída em andamento e o modo **Alternar**. Corre-o com `-Render`: sem renderização, a pose da personagem não é calculada. Com `-CarCamera` testa só a câmara do carro. O ensaio de pose de mira (`-ShadyportAimPoseTest`) aceita `-AimLeft` para repetir as verificações sobre o ombro esquerdo. O ensaio `Tests/Walkthrough.ps1 -Scenario Settings` confirma a escolha do ombro, o modo de mira, a gravação das preferências e a reatribuição da tecla de troca de ombro.

## Ajuste da passada de 20 de dezembro de 2026

A aprovação no Pátio abrange o comportamento descrito acima. A janela aberta às 18h07 ainda não continha o ajuste seguinte. Na versão compilada às 18h20, o ponto de saída acompanha a descida do limite atingível do ombro, com 1 mm de margem. Mantêm-se o teste de retorno e as colisões. No teste de A/D junto ao pilar, as 175 amostras mantiveram o ponto atingível, incluindo 19 com correção de altura. A validação automática não substitui a aprovação deste ajuste pelo jogador.
