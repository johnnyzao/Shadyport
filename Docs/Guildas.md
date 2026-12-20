# Guildas e esquadras do Shadyport

## Decisões aprovadas em 19 de dezembro de 2026

- **1B.** Civis, polícias e ladrões podem formar esquadras. Cada esquadra aceita um único perfil.
- **2B.** Um líder ou oficial pode convidar para a guilda qualquer jogador identificado, mesmo do lado oposto. As regras de perfil aplicam-se à esquadra.
- **3A.** Uma esquadra tem no máximo três pessoas. Podem existir várias esquadras da mesma guilda na mesma sala. Ser da mesma guilda não dá acesso às posições, às reanimações nem ao endereço de outra esquadra.
- Uma pessoa pertence a uma guilda, com até 50 membros. As novas guildas começam fechadas. As já existentes conservam a política anterior.

## Serviço partilhado

Usar Node 24, sem dependências externas. O serviço local usa o mesmo handler e esquema que o Worker. A publicação Cloudflare continua pendente de autorização.

```powershell
node Services/Guilds/local/server.mjs
node Services/Guilds/local/server.mjs --host 0.0.0.0
```

O primeiro comando serve apenas o PC local. O segundo permite que os testers usem um único serviço numa rede privada, como o Tailscale. Não abrir a porta 8787 na Internet. Para um serviço remoto usar HTTPS. Configurar o jogo com `-ShadyportGuild=http://<endereço-privado>:8787` ou através da página Guild. Reiniciar o processo Node após uma atualização. A abertura da base aplica as novas tabelas de forma aditiva.

O SQLite e a chave de assinatura local pertencem a `Saved/GuildService`. Preservar ambos nas cópias de segurança. A chave pública é obtida em `/v1/key` e guardada para esse serviço. A primeira ligação requer uma rede de confiança.

## Percurso no jogo

A página **Guild** permite criar e procurar guildas. Introduzir um nome de 3 a 20 caracteres e uma sigla única de três letras. Escolher forma, símbolo, acento, cor e política de entrada. O editor trabalha sobre uma cópia local do desenho até confirmar a criação ou a edição. O líder pode alterar o emblema e a política.

Na pesquisa, uma guilda aberta admite o jogador diretamente. Uma fechada recebe o pedido durante sete dias. Cada jogador pode ter cinco pedidos em espera. O líder e os oficiais podem decidir pedidos, convidar por `Nome#1234` ou escolher alguém encontrado recentemente. Um oficial pode remover membros. O líder pode ainda gerir oficiais, transferir a liderança ou dissolver a guilda. Se o líder sair, a sucessão privilegia o cargo e depois a antiguidade.

Na partida, manter premida a tecla do marcador (Tab por defeito) para ver jogadores identificados e convites. Usar as setas verticais para selecionar, Enter para aceitar ou convidar e Delete para recusar ou bloquear. A seta direita permite ao líder convidar um membro para a esquadra organizada. A interação de proximidade continua a formar esquadras locais e a dar prioridade à reanimação. Aceitar um convite social não força uma viagem nem substitui a equipa atual em combate.

Os convites de guilda duram 72 horas. Após uma recusa, a mesma guilda espera 24 horas. O limite é de dez convites por dez minutos por remetente. Os convites de esquadra duram dez minutos, com limite de seis por minuto. A lista local conserva até 50 pessoas verificadas durante sete dias. Os bloqueios persistem no serviço.

## Identidade, presença e privacidade

- A identidade própria do Shadyport é independente de Steam e Epic. Os pedidos autenticados usam o cabeçalho Authorization. No Windows, a credencial guardada em `Saved/Shadyport/Guild.json` é protegida por DPAPI. Gerar um código de recuperação e guardá-lo em privado antes de mudar de PC. A recuperação consome o código e substitui a credencial anterior.
- O número temporário de PlayerState identifica a ligação na sala. O identificador social opaco e o nome com discriminador só são publicados depois da verificação de uma prova individual assinada pelo serviço para o desafio dessa ligação. A prova traz a guilda e o emblema, mesmo para quem joga a solo. O bilhete coletivo continua a validar perfil, composição e validade da viagem. A admissão na esquadra aguarda a prova individual.
- A página aberta consulta `GET /v1/me` de cinco em cinco segundos. O subsistema envia `POST /v1/presence` aproximadamente a cada 15 segundos no menu e 20 em partida, e ao mudar de estado. O serviço expira a presença em 60 segundos. A ocupação comunicada pela sala é informativa. A autoridade da equipa em partida pertence ao Unreal.
- A presença nunca inclui a morada da sala. Apenas os membros da esquadra obtêm o destino através de `GET /v1/squads/{id}/ticket` quando confirmam a viagem. O alojamento direto exige que os participantes conheçam o endereço. O bilhete de viagem continua a fazer parte das opções de ligação do Unreal. Não publicar os registos de ligação em bruto.
- Quando o serviço falha, os pedidos são espaçados e a atividade aparece como desconhecida. A partida continua. A identidade verificada deixa de ser exibida após expirar a validação, sem dissolver uma equipa que esteja em combate.

## Verificação

```powershell
node --test Services/Guilds/test/guilds.test.mjs
python -B Tests/guild_social.py --service-only
python -B Tests/idiomas.py
.\Tools\Compilar.ps1
python Tools/Testar.py -n 3 -- Tests/guild_social.py
python Tools/Testar.py -n 2 -- Tests/guild_social.py --hud
```

O ensaio HTTP usa uma base temporária e cinco identidades. O ensaio Unreal percorre a criação e gestão no menu com renderização e depois usa três processos no Pátio da Foz para verificar a identidade, o perfil civil, a presença, os jogadores recentes e a interrupção do serviço. O modo `--hud` usa dois jogadores com renderização, um ladrão e um polícia, para enviar e aceitar um convite pelo marcador. As contas de teste e os registos ficam em pastas próprias de `output/`. As asserções de rede não substituem a revisão da interface em partida nem a medição de desempenho.
