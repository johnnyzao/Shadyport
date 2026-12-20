# Nametags e emblema da guilda

**Estado: implementado em código e compilado ficheiro a ficheiro a 17 de dezembro de 2026. Falta validar no Unreal.** O estudo aprovado é a [preview 02](../.runtime/previews/shadyport-nametags-02/index.html), com o estilo Stencil de rua e a revelação **Carimbo**.

## Regras em jogo

- **Sem mira em cima:** cada jogador visível mostra só um ponto, verde nos amigos e vermelho em qualquer inimigo, também na Baía. Os bots contam como inimigos.
- **Alcance:** o ponto aparece até 50 m.
  - Amigos e inimigos só aparecem quando estão visíveis. Uma parede, o fumo da Névoa ou o encandeamento de uma flash escondem logo o ponto e o nome, sem esbatimento (decidido a 17 de dezembro de 2026).
- **Com a mira em cima:** o ponto dá lugar ao emblema da guilda, à sigla e ao nome.
  - O alvo é o que o tiro acertaria (`ShadyportShot::Resolve`), desde que esteja visível: um tiro através do fumo ou de uma parede fina não revela o nome.
  - Aparece um nome de cada vez. Mirar outro jogador corta logo o anterior.
- **Carimbo:**
  - Entra em 0,16 s, a cair de 1,4× com um pequeno ressalto.
  - Fica mais 0,3 s depois de a mira sair.
  - Sai em 0,2 s, só a esbater.
- **Escala com a distância:** `clamp(1,15 − d·0,012, 0,6, 1,1)`, com `d` em metros.
- **Daltonismo:** troca as cores por um preset. O inimigo passa a triângulo e o amigo a anel.

## Definições → Geral

A página Geral tem agora três grupos (PgUp / PgDn), como o Vídeo:

- **Nametags:**
  - **Nomes ao apontar:** ligado por defeito.
  - **Daltonismo:** Desligado, Protanopia, Deuteranopia ou Tritanopia. Mudar de preset repõe as duas cores.
  - **Cor dos amigos:** Lima, Ciano, Azul ou Branco.
  - **Cor dos inimigos:** Vermelho, Laranja, Dourado, Âmbar, Rosa ou Rosa-choque.
  - Ao lado das linhas aparece uma amostra do ponto e do carimbo.
- **Emblema da guilda:**
  - **Guilda:** Desligado, uma das seis predefinidas ou Personalizado. **Enter** cola um código `CLA1.` copiado para a área de transferência.
  - **Forma**, **Símbolo**, **Acento** e **Cor do acento** editam o emblema. Qualquer alteração passa a Personalizado.
  - O emblema aparece em grande e a 16, 24 e 32 px.

As preferências ficam em `GameUserSettings.ini`, na secção `[Shadyport.Nametags]`, com as chaves `Vision`, `Friend`, `Enemy`, `Names`, `Guild`, `GuildCode` e `GuildCustom`.

## Guildas predefinidas

A sigla tem **exatamente 3 letras, de A a Z**.

| Guilda | Sigla | Forma | Símbolo | Acento | Cor |
| --- | --- | --- | --- | --- | --- |
| Faroleiros | FAR | Escudo | Farol | Barras | Ciano |
| Lota | LOT | Círculo | Peixe | Onda | Coral |
| Gaivotas | GVT | Losango | Gaivota | Pontos | Areia |
| Âncora | ANC | Hexágono | Âncora | — | Ciano |
| Foz | FOZ | Estandarte | Coroa | Estrela | Dourado |
| Raio | RAI | Quadrado | Raio | Corte | Violeta |

## Nome do jogador

- **Regra:** o nome tem de 3 a 10 letras, números, `_` ou `-`, a mesma regra do serviço de guildas (`validAlias`).
- **Onde se aplica:** o servidor aplica-a na entrada (`?ShadyportName=`) e em cada mudança de nome (`AShadyportGameMode::ChangeName`, incluindo `setname`).
- **Nome em falta ou inválido:** um nome vazio, curto demais ou com caracteres inválidos passa a `PlayerNNNN`, único por jogador. Um nome longo é cortado aos 10 caracteres.
- **Registo de eliminações:** a killfeed mostra o mesmo emblema, sigla e nome da nametag, também nos bots. O emblema monocromático, de 20 px e com sombra, vem primeiro e a sigla segue-se, mais pequena e um pouco esbatida. Na assistência fica `+ emblema SIGLA Nome`. O servidor fixa nome e sigla no momento da eliminação. Quem cai em knock entra no registo quando é eliminado, seja acabado a tiro, por sangrar ou por desistir, com o crédito de quem o derrubou ou acabou. Os bots de treino da sala Alpha-Tester também aparecem, sem contar para a pontuação. As cores continuam a indicar o papel (ladrão ou polícia).
- **Largura máxima:** a nametag inteira (emblema, sigla e nome) não passa de 9 vezes a altura do texto. Um nome largo, como `WWWWWWWWWW`, encolhe o carimbo todo em vez de crescer.

## Bots da TestZone

- Na TestZone, cada bot nasce com um nome de rua diferente, por exemplo Ruca, Tico ou Vasco.
- Cinco em cada seis bots têm guilda: metade usa uma das 6 predefinidas e a outra metade uma sigla e um emblema aleatórios. Os restantes não têm guilda, para se ver o caso só com o nome.
- O servidor escreve estes valores (`ShadyportNametags::DressBot`) e marca-os como assinados, por isso não mudam durante a partida.
- Os bots nunca são aliados, por isso aparecem sempre a vermelho.
- **Repetir a captura:** `-NametagBots -ShadyportNametagTest=<pasta em output/>` na TestZone, a solo. O log lista nome e guilda de cada bot e grava `bot-1..4.png` com a mira em cima.

## Código

- **`UI/ShadyportGuildEmblem.*`:** geometria dos emblemas na estrutura Bruma.
  - Grelha de 96, traço de 6,2 e um acento de cor.
  - Desenho no HUD (Canvas).
  - Validação da sigla e do nome.
  - Códigos `CLA1.`, iguais aos do estudo.
  - Forma compacta de 16 bits para a rede (`PackLook`).
- **`UI/ShadyportNametags.*`:** desenho no HUD, preferências e linhas das Definições.
  - Também tem `ServerGuild`, que valida a sigla e o emblema no servidor.
- **`AShadyportPlayerState`:** `GuildTag` e `GuildLook` são replicados.
  - O cliente envia a sua guilda com `ServerGuild`, até 1 vez a cada 2 s, quando muda.
- **Ligações:** `ShadyportHUD.cpp` chama a nametag logo a seguir ao canvas Bruma, por baixo do resto do HUD. `ShadyportSettings.cpp` e `ShadyportSettingsPanel.*` passam as linhas novas para o módulo.

## Limites e pendências

- **Validação no Unreal (17 dez 2026, DebugGame, TestZone, anfitrião + 1 cliente, 1280×720):**
  - A guilda chega aos dois lados: o anfitrião vê `Rival=FAR/530` e o cliente vê `Johnny=FAR/530`.
  - Sem apontar aparece só o ponto vermelho. Ao apontar entra o Carimbo `FAR RIVAL` com emblema e escorridos. Ao desviar a mira o nome fica 0,3 s e depois volta ao ponto. O mesmo acontece no cliente com `JOHNNY`.
  - Definições → Geral mostra os grupos Nametags (amostras de amigo e inimigo) e Guild emblem (150 px e 16/24/32 px).
  - O teste encontrou e corrigiu um assert no `Paint` do emblema, causado por um `TArray::Add` de um elemento do próprio array.
  - **Oclusão (17 de dezembro de 2026, TestZone a solo):** com a mira num bot a 8 m, o nome aparece; uma parede entre os dois esconde ponto e nome; o fumo da Névoa também; ao limpar, o nome volta. Resultado `PASS` nos quatro passos, com capturas em `output/nametag-occl-1217/run1/`. **Repetir:** `-ShadyportNametagTest=<pasta em output/> -NametagOcclusion` no mapa `TestZone`; cada passo regista `SHADYPORT_NAMETAG_OCCLUSION`.
  - **Por testar:** modo daltónico em jogo, mais de dois jogadores e a Baía com bilhete de esquadra.
  - **Repetir:** lança o anfitrião e o cliente com `-ShadyportNametagTest=<pasta em output/>`, como em `Tests/ShadyportNametagTest.cpp`. Cada janela grava `aim`, `linger` e `dot`, e o anfitrião grava também `settings-nametags` e `settings-emblem`.
- **Inclinação do Stencil:** o texto do Canvas não inclina. Fica o traço Archivo em maiúsculas com sombra, halo escuro e escorridos de tinta, sem a inclinação de −9° da preview.
- **Origem da sigla e do emblema ([Guildas](Guildas.md)):**
  - O `SyncGuild` usa a guilda do serviço (`UShadyportGuild::State`) quando existe, com o emblema em `CLA1.`. Se a guilda não tiver emblema, usa o desenho local.
  - Sem guilda no serviço, usa a guilda das Definições.
  - Na Baía com esquadra, o servidor escreve a sigla e o emblema a partir do bilhete assinado (`JoinGuildSquad`, `bGuildSigned`). A partir daí, o `ServerGuild` ignora o cliente.
  - Sem bilhete, o servidor aceita o valor do cliente, depois de validar a sigla e o emblema.
