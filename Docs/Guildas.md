# Guildas e esquadras

**Estado a 17 de dezembro de 2026: fatia mínima em teste local, a custo zero.** O jogador escolheu a opção A (Cloudflare Workers + D1) para mais tarde e, para já, um serviço local sem custos nem contas. Nada está alojado. O serviço passa nos testes e o jogo compila. A sala já valida o bilhete em `InitNewPlayer` e junta os três na mesma esquadra (`JoinGuildSquad`), e as traduções estão na tabela. Falta mostrar a sigla e o emblema do bilhete nas nametags (sessão das nametags) e testar tudo no jogo.

## Testar agora, sem custos

O serviço corre em Node 24, sem dependências, no PC de quem o aloja. Os dados e a chave de assinatura ficam em `Saved/GuildService` e não vão para o git.

    node Services/Guilds/local/server.mjs                      # só neste PC (127.0.0.1:8787)
    node Services/Guilds/local/server.mjs --host 0.0.0.0       # aceita os testers pelo Tailscale
    node --test Services/Guilds/test/*.test.mjs                # testes do serviço

1. Quem aloja arranca o serviço com `--host 0.0.0.0` e dá aos testers o seu endereço Tailscale, por exemplo `100.64.0.10:8787`. A porta 8787 não deve ser aberta no router.
2. Cada tester abre **Guild** no menu. O jogo tenta entrar sozinho com o nome do utilizador do Windows; se o serviço não responder, a página mostra **Address** e **Your name**: escreve esse endereço e escolhe **Try again**. Também se pode arrancar o jogo com `-ShadyportGuild=http://…:8787`. O jogo guarda a identidade em `Saved/Shadyport/Guild.json`.
3. A guilda só funciona enquanto o PC de quem aloja estiver ligado com o serviço a correr. O tráfego vai cifrado pelo Tailscale, mas o serviço local usa HTTP simples, por isso não o exponhas fora da rede privada.
4. Para ficar sempre ligado: criar a conta Cloudflare gratuita, a base D1 e o segredo `SIGNING_KEY`, e publicar `Services/Guilds` com o Wrangler (`wrangler.toml`). A publicação só avança com o sim do jogador. No jogo, muda só o endereço do serviço.

**Página Guild.** A entrada é automática, com o nome do Windows; **Address**, **Your name** e **Try again** só aparecem se falhar. Sem guilda, como nos clubes de outros jogos, a página abre numa escolha: **Create a guild** (nome, sigla de três letras e cartão com o emblema das Definições) ou **Find a guild** (lista logo as maiores, a pesquisa por nome ou sigla filtra e Enter numa guilda entra nela). Esc volta à escolha. Na guilda: convites recebidos (Enter aceita, Delete recusa), lado e **Create squad**, ou na esquadra: **Invite** (← → escolhe o membro livre), **Enter the Bay**, **Leave squad**, **Leave guild** (pede confirmação) e a lista de membros com presença. O líder que entra na Baía abre a sala listen neste PC (`HostAddress`, porta 7777) e os outros dois seguem com o bilhete.

**Ainda por fazer:** código de recuperação para mudar de PC, guildas fechadas com pedidos de entrada, promover, expulsar e transferir no menu (a API já tem), mensagens do serviço traduzidas (chegam em inglês) e o emblema da guilda na criação (a API já aceita o código `CLA1.`).

Pedido do jogador: no menu cria-se uma guilda e outros juntam-se a ela, até 50 membros. Para ir à Baía em grupo, a guilda forma esquadras de 3 por convite interno, com quem queremos ir fazer saque. Uma esquadra só tem jogadores do mesmo lado, Ladrão ou Polícia. A esquadra alimenta o knockdown e o reviver na partida (`ShadyportSquad`, outra sessão).

## O que existe hoje

- **Sem contas.** O jogador só tem o alias `?ShadyportName=` (até 10 carateres, letras, números, `_` e `-`), validado em `AShadyportGameMode::InitNewPlayer`. O cofre e a base são locais.
- **Salas peer-hosted.** Quem cria a sala é listen server (`?listen`, porta 7777). Os outros entram por IP, normalmente o `100.x` do Tailscale ([Equipa](Equipa.md)). Não há servidor central, lista de salas nem palavra-passe.
- **Lado na entrada.** O cliente viaja com `?Profile=0|1|2` (Ladrão, Polícia, Civil). O servidor define `PS->Profile` e `PS->bEast` (Polícia).

Uma guilda tem de existir quando o líder está desligado e tem de ser vista por 50 pessoas em casas diferentes. Por isso precisa de um sítio partilhado e sempre ligado. As salas de jogo continuam peer-hosted: o backend só guarda guildas, convites e esquadras, nunca corre a partida.

## Identidade do jogador

Sem e-mail nem palavra-passe nesta fase.

1. Na primeira visita à página **Guild**, o jogo gera um segredo aleatório de 32 bytes e regista-se (`POST /v1/players`) com o alias. O backend devolve um `playerId` curto e um *tag* de 4 dígitos (`Johnny#4821`) para distinguir nomes iguais.
2. O segredo fica em `Saved/Shadyport/Identity.ini`, fora das Definições partilhadas. O backend só guarda o SHA-256 do segredo.
3. Cada pedido leva `Authorization: Bearer <segredo>` por HTTPS. Nunca vai num URL nem num log.
4. **Mudar de PC:** a página mostra um código de recuperação (o segredo em Base32, em grupos). Colá-lo noutro PC recupera a identidade. Perder o código e o PC é perder a identidade; o líder pode voltar a convidar.

Fica preparado para trocar por login Epic, Steam ou Discord mais tarde: o `playerId` é nosso e uma conta externa passa a ser só outra forma de o provar.

## Modelo

| Entidade | Campos | Regras |
| --- | --- | --- |
| Jogador | `id`, `alias`, `tag`, `secretHash`, `guildId?`, `lastSeen` | Uma guilda de cada vez. |
| Guilda | `id`, `name` (3–20), `tag` (3 letras, única), `emblem` (código `CLA1.`), `open` | Até 50 membros, verificado na mesma instrução da entrada. Nome e sigla seguem `ShadyportGuildEmblem`. |
| Membro | `guildId`, `playerId`, `role` (líder, oficial, membro), `joinedAt` | O líder transfere a liderança antes de sair. Se sair o último, a guilda é apagada. |
| Pedido de entrada | `guildId`, `playerId`, `expiresAt` | Guilda aberta: entra logo. Fechada: um oficial aceita. Expira em 7 dias. |
| Esquadra | `id`, `guildId`, `leaderId`, `side` (Ladrão ou Polícia), `members[≤3]`, `launch?` | Só membros da guilda. Todos do mesmo lado. Dissolve-se ao fim de 2 h sem atividade. |
| Convite de esquadra | `squadId`, `playerId`, `expiresAt` | Expira em 10 min. Só aceita quem escolheu o mesmo lado. |

**Civil** não entra em esquadras nesta fase, porque o pedido só fala de Ladrão e Polícia (ver dúvidas).

## API · `https://<backend>/v1`

Todos os pedidos, exceto o registo, levam o segredo. Respostas em JSON, com `error` legível e já em inglês para o jogo traduzir.

| Método | Caminho | Faz |
| --- | --- | --- |
| `POST` | `/players` | Regista o jogador. Devolve `playerId`, `tag` e o segredo. |
| `PATCH` | `/players/me` | Muda o alias. |
| `GET` | `/me` | Estado completo para a página: guilda, membros com presença, pedidos, convites e esquadra. Um pedido por atualização. |
| `GET` | `/guilds?query=` | Procura guildas por nome ou tag (20 resultados). |
| `POST` | `/guilds` | Cria uma guilda. O criador fica líder. |
| `POST` | `/guilds/{id}/join` | Entra numa guilda aberta ou deixa um pedido. |
| `POST` | `/guilds/{id}/requests/{playerId}` | Oficial aceita ou recusa um pedido. |
| `POST` | `/guilds/{id}/leave` | Sai. |
| `POST` | `/guilds/{id}/members/{playerId}` | Promover, despromover, expulsar ou transferir a liderança. |
| `POST` | `/squads` | Cria uma esquadra com o lado escolhido. |
| `POST` | `/squads/{id}/invites` | Convida um membro da guilda. |
| `POST` | `/squads/{id}/accept` | Aceita, se o lado coincidir e houver lugar. |
| `POST` | `/squads/{id}/leave` | Sai. Se sair o líder, passa ao seguinte. |
| `POST` | `/squads/{id}/launch` | O líder indica o endereço da sala. Devolve o bilhete da esquadra. |
| `GET` | `/squads/{id}/ticket` | Cada membro obtém o bilhete e o endereço. |

**Presença e avisos:** o jogo consulta `GET /me` a cada 5 s enquanto a página da guilda ou da esquadra estiver aberta e a cada 30 s no resto do menu. Em partida não consulta nada. Se mais tarde fizer falta tempo real, passa a WebSocket sem mudar o modelo.

## Da esquadra à sala de jogo

1. O líder escolhe **Enter the Bay** na esquadra. Cria a sala ou indica o endereço de uma já aberta, como hoje no Alpha-Tester.
2. `POST /squads/{id}/launch` guarda o endereço durante 30 min e emite um **bilhete assinado** pelo backend: `squadId`, `side`, os três `playerId`, os aliases e a validade (30 min), assinado com Ed25519.
3. Os outros recebem o aviso no menu (ou já estão à espera na página) e entram com um clique. O líder entra primeiro quando é ele a criar a sala.
4. Cada cliente viaja com `Address?Profile=<lado>?ShadyportName=<alias>?Squad=<bilhete>?Player=<playerId>`.
5. O servidor de jogo verifica a assinatura com a chave pública compilada no jogo, sem chamar o backend. A sala pode estar numa rede Tailscale sem saída. Depois verifica a validade, que o `Player` está no bilhete e que o `Profile` corresponde ao lado. Se falhar, a entrada é recusada com motivo, como já acontece com o lado errado no Alpha-Tester.
6. Com o bilhete válido, o servidor põe o mesmo id de esquadra no `AShadyportPlayerState` dos três. A partir daí é `ShadyportSquad` que trata do knockdown e do reviver.

Sem bilhete, o jogador entra a solo como hoje. A esquadra é opcional e não muda as salas abertas.

**Limite conhecido da fase 1:** quem copiar o bilhete e o `playerId` de outro membro pode entrar no lugar dele. O bilhete só circula entre os três e expira em 30 min. Na fase 2 o servidor envia um desafio ao entrar e o cliente responde com a assinatura da chave do dispositivo.

### Alterações necessárias nos ficheiros da outra sessão

Não editei estes ficheiros. Para ligar a guilda à esquadra:

- `ShadyportGame.cpp`, em `InitNewPlayer`: ler `?Squad=` e `?Player=`, validar o bilhete com `ShadyportGuildTicket::Verify(Ticket, Player, Profile, ShadyportGuildTicket::TrustedKey(), agora, Out)` (`Source/Shadyport/Online/`) e chamar a API de `ShadyportSquad` para atribuir o id. Recusar se o lado não coincidir.
- `ShadyportSquad`: aceitar um id vindo de fora (`FString` ou hash de 32 bits do `squadId`) e o limite de 3.
- `ShadyportPortuguese.inl`: entradas dos textos novos (lista no fim).
- O menu já tem a linha **GUILD** (`ShadyportMenu.h`, `ShadyportGallery*`, `ShadyportGuildPage.cpp`).

## Segurança

- Só HTTPS. O segredo nunca entra num URL, no histórico, nos logs nem nas capturas.
- Autorização no servidor em cada pedido: papel na guilda, pertença à esquadra, lado e lotação. O cliente não decide nada.
- Limite de 50 membros e de 3 por esquadra garantido dentro de uma transação.
- Limites de ritmo por segredo e por IP: registos (5 por hora por IP), criação de guildas e convites.
- Validação de nomes: o mesmo alfabeto do alias, comprimentos fixos e lista curta de palavras proibidas.
- O endereço da sala só é visível aos membros da esquadra e é apagado ao fim de 30 min. Não guardamos IPs de jogadores além dos limites de ritmo.
- O jogo envia a versão em cada pedido. O backend recusa versões antigas com uma mensagem clara.
- Sem dados pessoais: não há e-mail, nome real nem pagamentos. Apagar o jogador apaga tudo o que é dele.

## Opções de backend

Os preços são os que conheço à data e têm de ser confirmados na página de cada serviço antes de criar a conta.

### A · Cloudflare Workers + D1 (recomendada)

Um Worker em TypeScript no repositório (`Services/Guilds/`), base de dados SQLite D1 e deploy com Wrangler.

- **Custo:** plano gratuito com 100 mil pedidos por dia, 5 GB de D1 e 5 milhões de leituras por dia. Com a consulta a cada 5 s, um jogador na página faz 720 pedidos por hora, o que dá cerca de 140 horas-jogador por dia de folga. O plano pago custa 5 USD por mês, com 10 milhões de pedidos.
- **A favor:** sem servidor para manter, nunca adormece, latência baixa na Europa, assinatura Ed25519 nativa, código nosso e portável. Durable Objects dão WebSocket quando for preciso.
- **Contra:** escrevemos e mantemos a API e as regras. Precisa de uma conta Cloudflare (gratuita) e de um domínio `workers.dev` ou próprio.

### B · Supabase (Postgres gerido)

Postgres com login anónimo, Row Level Security e tempo real incluído. O jogo fala com a API REST e funções.

- **Custo:** grátis até 500 MB e 50 mil utilizadores ativos por mês, mas o projeto gratuito pausa ao fim de uma semana sem uso. O Pro, sem pausa, custa 25 USD por mês.
- **A favor:** tempo real e consola de dados prontos. Menos código no servidor.
- **Contra:** as regras de lotação, lado e papel ficam em políticas SQL fáceis de errar. A pausa no plano grátis parte a guilda numa semana sem testes. Mais caro quando passa do grátis.

### C · Epic Online Services (EOS)

Serviços gratuitos da Epic com login por dispositivo, sem conta, e lobbies com convites e presença. Liga ao Unreal pelo plugin EOS.

- **Custo:** gratuito, sem limite publicado que nos afete.
- **A favor:** convites e presença nativos, bom caminho para Steam e Epic mais tarde.
- **Contra:** não há guildas persistentes. Os lobbies desaparecem quando ficam vazios, por isso a guilda de 50 continuaria a precisar de A ou B. Integração mais pesada (Online Services, credenciais no portal da Epic) e dependência das regras da Epic.

**Rejeitada:** guardar a guilda no PC do líder e sincronizar pelo Tailscale. Custa zero, mas a guilda deixa de funcionar quando o líder desliga e cada membro teria de partilhar a rede Tailscale do líder.

## Fatia mínima depois da aprovação

1. `Services/Guilds/`: Worker, esquema D1, testes da API com Vitest em local (`wrangler dev`). Deploy só depois do sim.
2. `Source/Shadyport/Online/ShadyportGuild.h/.cpp`: subsistema do cliente (identidade, `GET /me`, ações) com os módulos `HTTP` e `Json`.
3. `Source/Shadyport/Online/ShadyportGuildTicket.h/.cpp`: verificação do bilhete no servidor de jogo.
4. `Source/Shadyport/UI/ShadyportGuildPage.cpp`: página **Guild** com `ShadyportTambor` e `ShadyportSfx::Menu`. Sem guilda: **Create guild**, **Find guild**, **Back**. Com guilda: lista de membros com presença, **Squad**, **Leave guild**. Esquadra: lado, três lugares, **Invite**, **Enter the Bay**.
5. Textos em inglês com tradução em `ShadyportPortuguese.inl` (pela sessão dona do ficheiro) e `python Tests/idiomas.py`.
6. Teste: duas janelas em `Tools/Shadyport.ps1 Pair` contra o Worker local criam a guilda, formam a esquadra e entram na mesma sala com o mesmo id de esquadra.

## Dúvidas para o jogador

- Os **civis** ficam fora das esquadras, ou formam esquadras civis próprias?
- Guildas **abertas por defeito** (entra quem quiser) ou só com aprovação?
- Uma guilda pode ter membros dos **dois lados**, que depois formam esquadras separadas? O desenho assume que sim.
