# Shadyport · Mira

**Predefinição escolhida pelo jogador · 15 de dezembro de 2026**

O Shadyport arranca com a bolinha original: 8 px a 1920 × 1080, com contorno até 13 px, em `#F8FAFF` com contorno `#162237` a 85% de opacidade. Acompanha o tamanho da janela e mantém-se ao apontar sobre o ombro. Cada jogador pode trocá-la por uma sua em **Definições → Mira**, e **Repor original** devolve-a.

O ponto pequeno de 4 px ao apontar pela mira da arma saiu com a primeira pessoa a 18 de dezembro de 2026 ([arquivo](../Futuro/PrimeiraPessoa/README.md)). Os códigos guardam ainda esses campos, para os códigos já partilhados continuarem válidos, mas o jogo ignora-os. Novas funcionalidades não mudam esta predefinição nem a escolha guardada pelo jogador.

Na luneta da Crag, o retículo próprio (linhas finas, marcas e ponto vermelho) substitui a mira do jogador enquanto ele aponta. O aviso de aliado continua a aparecer, se estiver ligado. A escolha guardada não muda.

## O que se pode mudar

A aba segue a lógica do editor que o Counter-Strike 2 recebeu no outono de 2026: medidas em píxeis inteiros que escalam com a resolução, formas estáticas ou dinâmicas, cor própria para o contorno e o ponto da mira incluído no código.

- **Forma.** Ponto, Cruz, Quadrante, Círculo ou Quadrado.
- **Movimento.** **Estática** nunca mexe. **Ao disparar** abre com cada tiro. **Dinâmica** abre também com a dispersão de movimento que o servidor aplica à arma equipada, projetada com o campo de visão atual. Parado ou a apontar, essa dispersão é zero. A abertura do disparo é só visual: no Shadyport, disparar parado não desvia o tiro.
- **Medidas.** Comprimento ou raio até 40 px, espessura até 12 px e abertura. A cruz aceita abertura negativa. O ponto mede-se em percentagem da bolinha original.
- **Pormenores.** Ponto central, forma em T e contorno completo, só em cima e à esquerda (**Meio**) ou nenhum.
- **Aviso de aliado.** Desligado de origem. Troca a mira por um X laranja quando o tiro acertaria num aliado. Usa as alianças das marcas no mapa, por isso na Baía só se aplica entre polícias.
- **Cor.** Duas cores com opacidade: mira e contorno. O seletor tem plano de saturação e brilho, matiz, opacidade, doze amostras e código hexadecimal escrito no teclado.

A pré-visualização mostra a mira ao tamanho real, com quatro fundos, ampliação de 3× e uma volta contínua de corrida, paragem e rajada. Um clique nela dispara.

## Guardar e partilhar

Há seis miras predefinidas e seis espaços do jogador. Clicar num espaço vazio guarda a mira atual e clicar num ocupado usa-a. **Delete** liberta o espaço selecionado.

**Copiar código** põe na área de transferência um código de 40 caracteres começado por `Shadyport`. Quem o recebe copia-o, ou copia a mensagem inteira, e escolhe **Colar código**. O código inclui tudo o que a aba define e tem um controlo de erros, por isso um código cortado ou trocado é recusado sem alterar a mira. **Anular** repõe a mira anterior a uma importação, a uma predefinida ou a **Repor original**. Os códigos do Counter-Strike não servem no Shadyport.

A escolha fica no perfil local, em `GameUserSettings.ini`, e não passa pela rede.

## Onde está

- [ShadyportCrosshair](../../Source/Shadyport/Core/ShadyportCrosshair.h): modelo, código, gravação e geometria comum ao jogo e à pré-visualização.
- [ShadyportCrosshairPage](../../Source/Shadyport/UI/ShadyportCrosshairPage.h): a aba, o seletor de cor, o rato e o teclado.
- [ShadyportHUD](../../Source/Shadyport/UI/ShadyportHUD.cpp): desenho na partida, dispersão e aviso de aliado.

Para acrescentar um parâmetro ao código, aumenta `CodeVersion` e continua a ler a versão anterior, para não invalidar as miras já partilhadas.

## Repetir os ensaios

O ensaio da aba corre no menu com `-ShadyportCrosshairProbe=<caminho>` e uma `-UserDir` própria. Verifica 500 códigos aleatórios, a predefinição, o rato, o teclado, o seletor de cor, os espaços e a gravação, e regista `SHADYPORT_CROSSHAIR … PASS`. Não mexe na área de transferência. Na partida, `Tests/HUD.ps1` abre a aba com o rato. O comando de ensaio `crosshair <código ou número da predefinida>` muda a mira, `sight on/off` aponta e `run on/off` corre.
