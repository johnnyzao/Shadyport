# Shadyport · Jogo em rede

## Chat da partida

Usa **Enter** para escrever e enviar, **Tab** para mudar de canal e **Esc** para fechar sem perder o rascunho. Cada canal guarda o seu próprio rascunho. As setas para cima e para baixo e **Page Up / Page Down** percorrem o histórico. Com o chat fechado, **Tab** mantém a função de classificação.

O **Global** chega aos participantes da sala. **[E] Equipa** (em inglês, **[S] Squad**) chega apenas ao mesmo grupo de jogo. **[G] Guilda** chega aos membros da mesma guilda na partida, mesmo em equipas diferentes. O servidor reconhece a guilda pelo identificador do passe assinado apresentado à entrada. Entrar sem passe não dá acesso a esse canal. A sigla visível e o perfil de polícia não concedem acesso a mensagens privadas.

A cor do nome mostra a relação com quem lê no momento do envio. A equipa aparece a verde-lima, a guilda a lilás e os adversários a coral. O próprio jogador e os restantes nomes aparecem a branco. A equipa tem prioridade quando há duas relações. A mensagem mantém-se branca em todos os canais.

O histórico local guarda as últimas 100 mensagens recebidas durante a sessão. O limite é de 180 caracteres por mensagem e o servidor aceita um envio a cada 600 ms.

Para verificar o isolamento, usa `python -B Tests/chat.py --render` com o ShadyportEditor DebugGame compilado. O teste abre três processos na TestZone e atribui grupos de teste no anfitrião. Verifica o acesso, as entregas, as cores e os rascunhos. A validação criptográfica dos passes pertence aos testes de [guildas](Guildas.md).

## Baía · Windows 0.4.0

Mantém a pasta `Windows` completa. Abre `Shadyport.exe`, escolhe **Jogar** e seleciona Ladrão, Polícia ou Civil na tua base. Podes entrar a solo ou indicar o endereço e a porta de uma Baía já em execução. Neste PC, o servidor de desenvolvimento recebe ligações em `127.0.0.1:7777`. Este endereço só funciona na máquina do servidor.

**Home** volta à base. O cofre é local e guarda as recompensas concluídas. O saque que ainda não entregaste fica na cidade. Para os controlos, abre **Esc → Controlos**. No repositório, consulta `Docs/BaiaAberta.md` para a descrição dos perfis e o arranque do servidor.

## TESTZONE

A sala da TestZone aceita até quatro jogadores. Os dois primeiros são adversários. Todos nascem e regressam dentro do mesmo círculo, entre os balcões de carros e de equipamento e virados para os lugares de entrega. Cada vida começa com 10 segundos de proteção, que acaba se disparares ou lançares uma granada. **F5** também conta como uma vida nova. Recebes o mesmo kit da TestZone: duas armas equipadas, duas na mochila, colete cheio, 5 placas, 3 kits médicos, 3 kits de reparação, 10 doses de cocaína e 1 seringa. Na sala, a espingarda (MK4-A) e a pistola (PX9-S) equipadas são lendárias. O kit é reposto a cada regresso. O cofre e a base ficam fora da partida.

**Treino na sala** (teclas predefinidas)

- **F2** abre a loja de carros e **F3** abre a de equipamento. Podes continuar a jogar enquanto o primeiro exemplar de um modelo fica pronto.
- **F7** leva-te aos doze alvos. Quando a sala abre, os doze bots entram por fases e os dois bots da pista de atropelamento ficam nos seus postos. Não precisas de te aproximar para os ativar. Ambas as equipas podem atingir os bots sem pontuar no duelo.
- **F6** retira apenas os carros vazios que pediste. **F5** reinicia a tua prática e repõe o teu equipamento. Os restantes jogadores mantêm as suas posições e os seus carros.

**Como entrar**

1. Os dois instalam o jogo com o `Shadyport-Setup.exe` e abrem-no pelo atalho, que o mantém atualizado. As versões têm de ser iguais. Entra em **TESTZONE** e carrega em **F4** para veres a versão e as opções da sala.
2. Quem cria a sala escolhe **Criar sala**. O treino reinicia em modo multijogador. O endereço aparece no canto superior esquerdo enquanto estiver sozinho. Na primeira vez, permite o jogo na firewall do Windows, em redes privadas.
3. Os convidados entram em **TESTZONE**, carregam em **F4**, escrevem ou colam o endereço e escolhem **Entrar na sala**. O jogo guarda o endereço para a vez seguinte.
4. **Home** sai da sala. Quando sai quem a criou, a sala fecha para todos.

Em casas diferentes, instalem os dois uma rede privada, como o Tailscale, e usem o endereço `100.x.x.x` de quem cria a sala. Se existir, é esse que o jogo mostra. Não é preciso abrir portas no router. A sala não tem palavra-passe, por isso não exponhas a porta UDP 7777 à Internet.

Pela linha de comandos, usa `Tools/Shadyport.ps1 Host -Alpha`, `Join -Alpha -Address 100.64.0.10` ou `Pair -Alpha` para abrir duas janelas neste PC. Na pasta `Windows` do pacote, o script é `Shadyport.ps1`. O ensaio automático com dois processos é `Tests/AlphaNet.ps1`.

Limites: quem cria a sala joga sem atraso e tem essa vantagem. Os disparos não compensam a latência do outro jogador. Não há rondas, marcador nem lista de salas.
