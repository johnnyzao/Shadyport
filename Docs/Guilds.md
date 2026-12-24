# Shadyport guilds and squads

## Decisions approved on 19 December 2026

- **1B.** Civilians, police and thieves can form squads. Each squad accepts a single profile.
- **2B.** A leader or officer can invite any identified player to the guild, even from the opposite side. The profile rules apply to the squad.
- **3A.** A squad has at most three people. There can be several squads from the same guild in the same room. Being in the same guild gives no access to another squad's positions, revives or address.
- A person belongs to one guild, with up to 50 members. New guilds start closed. Existing ones keep their previous policy.

## Shared service

Use Node 24, with no external dependencies. The local service uses the same handler and schema as the Worker. The Cloudflare release is still pending authorisation.

```powershell
node Services/Guilds/local/server.mjs
node Services/Guilds/local/server.mjs --host 0.0.0.0
```

`Tools/Shadyport.ps1` starts the first command by itself, hidden, whenever it opens the game from the project and nothing answers on port 8787 (`Tools/GuildService.ps1`, log in `Saved/Logs/GuildService.log`). It stays running after the game closes. To use the second command, stop the running service first.

The first command serves only the local PC. The second lets the testers use a single service on a private network, such as Tailscale. Do not open port 8787 to the Internet. For a remote service use HTTPS. Configure the game with `-ShadyportGuild=http://<endereço-privado>:8787` or through the Guild page. Restart the Node process after an update. Opening the database applies the new tables additively.

The SQLite and the local signing key belong to `Saved/GuildService`. Preserve both in backups. The public key is obtained at `/v1/key` and stored for that service. The first connection requires a trusted network.

## Walkthrough in the game

The **Guild** page lets you create and search for guilds. Enter a name of 3 to 20 characters and a unique three-letter tag. Choose shape, symbol, accent, colour and entry policy. The editor works on a local copy of the design until creation or editing is confirmed. The leader can change the emblem and the policy.

In the search, an open guild admits the player directly. A closed one receives the request for seven days. Each player can have five pending requests. The leader and the officers can decide requests, invite by `Nome#1234` or choose someone met recently. An officer can remove members. The leader can also manage officers, transfer the leadership or dissolve the guild. If the leader leaves, the succession favours rank and then seniority.

In the match, hold the scoreboard key (Tab by default) to see identified players and invites. Use the vertical arrows to select, Enter to accept or invite and Delete to decline or block. The right arrow lets the leader invite a member to the organised squad. The proximity interaction still forms local squads and gives priority to reviving. Accepting a social invite does not force a trip or replace the current team in combat.

Guild invites last 72 hours. After a refusal, the same guild waits 24 hours. The limit is ten invites per ten minutes per sender. Squad invites last ten minutes, with a limit of six per minute. The local list keeps up to 50 verified people for seven days. Blocks persist in the service.

## Identity, presence and privacy

- Shadyport's own identity is independent of Steam and Epic. Authenticated requests use the Authorization header. On Windows, the credential stored in `Saved/Shadyport/Guild.json` is protected by DPAPI. Generate a recovery code and keep it private before changing PC. Recovery consumes the code and replaces the previous credential.
- The temporary PlayerState number identifies the connection in the room. The opaque social identifier and the name with discriminator are only published after checking an individual proof signed by the service for that connection's challenge. The proof carries the guild and the emblem, even for those who play solo. The collective ticket still validates profile, composition and validity of the trip. Admission to the squad waits for the individual proof.
- The open page queries `GET /v1/me` every five seconds. The subsystem sends `POST /v1/presence` approximately every 15 seconds in the menu and 20 in a match, and when the state changes. The service expires presence after 60 seconds. The occupancy reported by the room is informative. Authority over the team in a match belongs to Unreal.
- Presence never includes the room address. Only the squad members obtain the destination through `GET /v1/squads/{id}/ticket` when they confirm the trip. Direct hosting requires the participants to know the address. The travel ticket is still part of the Unreal connection options. Do not publish raw connection logs.
- When the service fails, the requests are spaced out and the activity appears as unknown. The match continues. The verified identity stops being shown after the validation expires, without dissolving a team that is in combat.

## Verification

```powershell
node --test Services/Guilds/test/guilds.test.mjs
python -B Tests/guild_social.py --service-only
python -B Tests/languages.py
.\Tools\Build.ps1
python Tools/RunTest.py -n 3 -- Tests/guild_social.py
python Tools/RunTest.py -n 2 -- Tests/guild_social.py --hud
```

The HTTP trial uses a temporary database and five identities. The Unreal trial goes through creation and management in the menu with rendering and then uses three processes in the TestZone to check the identity, the civilian profile, presence, recent players and the interruption of the service. The `--hud` mode uses two players with rendering, a thief and a police officer, to send and accept an invite through the scoreboard. The test accounts and the logs stay in their own folders in `output/`. The network assertions do not replace the review of the interface in a match or the performance measurement.
