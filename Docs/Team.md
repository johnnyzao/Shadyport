# Shadyport · Networked play

## Match chat

Use **Enter** to write and send, **Tab** to change channel and **Esc** to close without losing the draft. Each channel keeps its own draft. The up and down arrows and **Page Up / Page Down** scroll through the history. With the chat closed, **Tab** keeps its scoreboard function.

**Global** reaches everyone in the room. **[E] Equipa** (in English, **[S] Squad**) reaches only the same play group. **[G] Guild** reaches the members of the same guild in the match, even in different teams. The server recognises the guild by the identifier in the signed pass presented on entry. Entering without a pass gives no access to that channel. The visible tag and the police profile do not grant access to private messages.

The colour of the name shows the relationship with the reader at the moment of sending. The team appears in lime green, the guild in lilac and opponents in coral. The player's own name and the remaining names appear in white. The team takes priority when there are two relationships. The message stays white in every channel.

The local history keeps the last 100 messages received during the session. The limit is 180 characters per message and the server accepts one send every 600 ms.

To check the isolation, use `python -B Tests/chat.py --render` with ShadyportEditor DebugGame compiled. The test opens three processes in the TestZone and assigns test groups on the host. It checks access, deliveries, colours and drafts. The cryptographic validation of the passes belongs to the [guild](Guilds.md) tests.

## Bay · Windows 0.4.0

Keep the `Windows` folder complete. Open `Shadyport.exe`, choose **Play** and select Thief, Police or Civilian in your base. You can enter solo or give the address and port of a Bay that is already running. On this PC, the development server receives connections on `127.0.0.1:7777`. This address only works on the server machine.

**Home** returns to the base. The vault is local and keeps the completed rewards. Loot you have not delivered yet stays in the city. For the controls, open **Esc → Controls**. In the repository, see `Docs/OpenBay.md` for the description of the profiles and how to start the server.

## TESTZONE

Pick a combat kit to start solo practice. Inside a room the team list opens on arrival, with Team 1 to Team 4 and Solo. Each row shows the names of the players in it, and a name appears for everyone as soon as that player joins. Solo always gives you a team of your own. Use the arrow keys and Enter or click a row, then choose Continue and pick a kit. You are protected while you choose. Players on the same team cannot hurt each other. Escape from the kit list returns to the team list. Solo practice keeps its original entrance and draws a car after the kit. F4 opens room controls and carries your kit into the room. After each elimination you can change team and kit before returning.

The TestZone room takes up to four players. Teams start and respawn in three six-position rings facing the delivery spots: Team 1 and Team 2 at the ends, 13 metres apart, and Team 3 and Team 4 between them. Solo players are spread over the same rings. The server skips occupied positions. Each life in the room starts with 10 seconds of protection, which ends if you shoot or throw a grenade. The vault and the base stay out of the match.

**Practice in the room** (default keys)

- **Sell loot** on foot inside one of the three white squares marked **SELL**. Look for the junction near the warehouse, the street behind the gun shop and the eastern stretch of the same road. Stay inside for two seconds. Leaving cancels the sale. Only valuables in your backpack are sold. Your kit and secure pouch stay with you. Practice credits belong to you for this session and never reach your vault. The same points work in solo practice.
- Run the combined room check with `python Tools/RunTest.py -n 2 -- powershell -File Tests/AlphaNet.ps1 -Sales -Cars -LagMs 60`. The guest collects a watch at each stop. The first attempt is interrupted before the three successful sales. Check both logs for 950, 1900 and 2850 credits.

- Confirming a combat kit in solo TestZone starts a random car draw. The reel stops on the model you drive. Only four-wheeled garage vehicles participate. The game places you in the driver’s seat at a free delivery spot. The solo draw repeats when you confirm a new kit after death. Opening a room keeps the selected kit and uses the normal team entries.
- When the room opens, the twelve bots come in by stages and the two bots on the run-over track stay at their posts. You do not need to get close to activate them. Every team can hit the bots without scoring in the duel.
- In the admin panel, **Clear cars** removes only your empty cars. **Restart practice** restarts your practice and restores your equipment. The other players keep their positions and their cars.

**How to join**

1. Both of you install the game with `Shadyport-Setup.exe` and open it from the shortcut, which keeps it up to date. The versions have to match. Enter **TESTZONE** and press **F4** to see the version and the room options. You can change the key in **Settings → Keys**.
2. Whoever creates the room chooses **Create room**. The practice restarts in multiplayer mode. The address appears in the top left corner while they are alone. The first time, allow the game through the Windows firewall, on private networks.
3. Guests enter **TESTZONE**, press **F4**, type or paste the address and choose **Join room**. The game remembers the address for next time.
4. **Home** leaves the room. When the person who created it leaves, the room closes for everyone.

In different houses, both of you install a private network, such as Tailscale, and use the `100.x.x.x` address of whoever creates the room. If there is one, that is the address the game shows. There is no need to open ports on the router. The room has no password, so do not expose UDP port 7777 to the Internet.

From the command line, use `Tools/Shadyport.ps1 Host -Alpha`, `Join -Alpha -Address 100.64.0.10` or `Pair -Alpha` to open two windows on this PC. In the `Windows` folder of the package, the script is `Shadyport.ps1`. The automatic trial with two processes is `Tests/AlphaNet.ps1`.

Limits: whoever creates the room plays without delay and has that advantage. Shots do not compensate for the other player's latency. There are no rounds, scoreboard or room list.
