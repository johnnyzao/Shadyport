# FUGA · Duas perspetivas a pé

**Decisão de identidade · 12 de dezembro de 2026 · Por implementar**

A pé, podes jogar em primeira ou em terceira pessoa e mudar a qualquer momento. A terceira dá-te visão periférica para acompanhar a rua e os colegas. A primeira deixa-te olhar pela mira sem perderes de vista o ponto que escolheste. Dentro de um veículo, todos os lugares usam exclusivamente a terceira pessoa.

## Como se joga

Imagina que atravessas o mercado em terceira pessoa. Manténs o botão direito e a câmara aproxima-se até veres pela mira. Disparas, largas o botão esquerdo e continuas a olhar pela mira enquanto segurares o direito. Assim que o soltas, voltas a ver a rua à tua volta. Se disparares sem apontar primeiro, o próprio disparo inicia a passagem para primeira pessoa.

- **A pé.** Uma tecla alterna a vista que usas normalmente. Se escolheres primeira pessoa, continuas nela quando acabares de disparar. Podes voltar à terceira com um toque, sem abrir o menu.
- **Troca automática.** Por defeito, tanto apontar como disparar ativam a primeira pessoa. A câmara mantém-se lá enquanto qualquer dos dois comandos estiver premido. Só regressa à vista anterior quando largares ambos. Vários disparos seguidos não devem fazer a câmara oscilar.
- **Miras.** O botão direito enquadra a mira do modelo escolhido, mesmo que já estejas em primeira pessoa. Disparar por si só muda a perspetiva sem forçar a ampliação. A mira serve para distinguir melhor um objeto ao longe, à custa de alguma visão lateral.
- **No carro.** Ao entrar, cancela-se qualquer aproximação, mesmo a meio da transição. O condutor e os passageiros ficam com vista exterior. A tecla de troca não altera a preferência guardada. Ao sair, recuperas a vista que escolheste a pé.

## Proposta para experimentar no Unreal

Em **Definições → Controlos**, propor **Z** como tecla reatribuível para **Alternar perspetiva**. Em **Definições → Câmara**, propor **Primeira pessoa ao apontar ou disparar** ligada por defeito. Se a desligares, podes jogar e disparar em terceira pessoa. Nesse caso, o botão direito aproxima a vista sobre o ombro e a tecla continua a permitir a troca imediata.

Dar prioridade à escolha manual. Se pedires terceira pessoa durante a troca automática, a câmara inverte o percurso no ponto em que vai. Só volta a entrar automaticamente em primeira pessoa depois de largares ambos os botões e iniciares uma nova ação.

Experimentar **150 ms para entrar** e **100 ms para voltar**. Suavizar o início e o fim do movimento sem atrasar os comandos. Preservar o ponto no centro do ecrã e aceitar movimento do rato em todo o percurso. Com movimento reduzido, encurtar o percurso e eliminar o balanço. A tecla e os tempos ficam sujeitos a teste.

## Critérios de aceitação

1. Na Baía, manter uma janela ao centro enquanto se corre e se troca de vista nos dois sentidos. Repetir junto a uma parede, sem atravessar a fachada nem ver o interior da personagem.
2. Na Doca 07, comparar disparo direto, mira mantida e vários toques rápidos. Confirmar que o primeiro comando tem efeito imediato, que a vista não oscila e que a mira fica centrada nos sete modelos.
3. Inverter a transição a meio com a tecla. Repetir com a troca automática desligada e confirmar que é possível ficar em terceira pessoa durante toda a ação.
4. Entrar no carro a partir de cada vista e a meio da troca. Verificar condutor e passageiros, incluindo a saída em andamento e a recuperação da vista a pé.
5. Repetir com movimento reduzido e a 30, 60 e 120 FPS. Medir a duração nos dois sentidos e avaliar com o jogador se consegue recuperar a visão lateral sem perder a orientação.
