# Lobby for up to 4 players (experimental)

Status: approved 21 Dec; step 1 built as 13.24 (not released, not run with real Steam). The owner's answers:
- the switch stays in the alpha builds (shown only on the alpha channel);
- Kick is in two-player games too;
- the Steam ID box of a joiner shows the host's ID and changes when the host is passed;
- when the host leaves, a joiner picked at random becomes the host and the game goes on (the host picks the next host at random and tells everyone in the roster, so all agree; after 30 s of silence);
- difficulty: the host's; a joiner is drawn in once in the main menu, and the host waits as now until both games are ready (script, not built yet).

## Why
The owner: a lobby and invite system for up to 4 players, as an experimental switch under "Give host", friendlier than pasting friend IDs, with a way for the host to kick a player. It must not break the two-player game.

**Goals:** 2 to 4 players in one game; inviting without typing IDs; the host can kick; with the switch off, everything runs exactly as today.

**Not part of this:** the DLCs with more than two; more than 4; a dedicated server.

## What is already there (read 21 Dec)
- `src/lobby.hpp` (12.116): every exe keeps the same record (epoch, host id), sent exe to exe. Its members are already a **list**: "so more than two players fit the same message later (the transport is still one peer)".
- Steam: "Pick a friend..." (`IDC_STEAM_PICK`), Steam's own game invite (`invite_to_game`, 12.120) and "Join Game" in the friends list (rich presence, 12.35). The presence line is taken away once one friend is connected ("two players is the limit").
- The exe's lobby box (`IDC_ST_REMOTE`, a list box at 110,394) with "Give host" to its right (504,394).
- **The limit is the transport and the bridge.** `ITransport` sends to one peer. `re7mp_in.json` carries one remote pose and `re7mp_msg_in.json` has no sender. The script has one stand-in (`re7mp_body`), about 120 `net_send` and 60 `net_on`, all written for "the other player".

## The shape (recommended): the host is the hub
Every joiner connects only to the host, the way they do today. The host's exe passes a joiner's pose and messages on to the other joiners. Nobody needs to reach anybody but the host, and the host already runs every enemy.
- **Steam:** `ISteamNetworkingMessages` addresses a peer by Steam ID, so one exe can talk to 3 peers without a connect step. `SteamTransport` gets a list of peers instead of one.
- **Direct (TCP):** the host's listener accepts up to 3 connections instead of 1.
- **Slots:** the host is slot 1, joiners 2 to 4 in the order they arrived. Slot 2 is "the other player" of today's code (see "Not breaking").

Rejected: everyone connected to everyone. It would need 6 links, each player reachable by each other, and settling 4 copies of the game state.

## What the players see
In the exe, under "Give host":

```
 Lobby:  [ Sam (host)                       ]  [ Give host to ...  ]
         [ Alex       42 ms   [Kick]         ]  [x] 4-player lobby (experimental)
         [ Robin      80 ms   [Kick]         ]  [ Invite friends... ]
         [ (empty slot)                      ]
```

- **The switch** "4-player lobby (experimental)", with a warning the first time it is ticked (as the balancing page does). Saved in `re7mp.ini`. Only the host's setting counts; a joiner whose exe has it off can still join a two-player game.
- **Invite friends...** opens the friend picker that is already there, with ticks for up to 3 friends. Each friend gets Steam's own game invite in their chat. "Join Game" stays in the friends list while a slot is free. No IDs to copy.
- **Kick** next to each joiner's name, only on the host's exe. The joiner's exe closes the link and shows "The host removed you from the game". The host refuses that Steam ID until the session ends. The joiner's game goes on alone (as when the link drops today).
- The Steam ID field and pasting stay for those who prefer them, and for direct connections.

## Not breaking the two-player game
1. **Switch off = today's code path.** No new message is sent, no second connection is taken, nothing new is installed in the script.
2. **The bridge keeps its files.** `re7mp_in.json` stays slot 2. Players 3 and 4 come in a new file, `re7mp_peers_in.json`. The messages get a sender field (`s`) that today's script does not read.
3. **The lobby record gets a version 2** (members and slots). An exe that only knows version 1 is answered in version 1 and stays two-player.
4. All of it is in new files where possible (`peers.hpp`, a `CFG.mp` table in the script). No new top-level `local` in `re7mp.lua`.

## Building it, in steps (each its own build, each pushed, none released without the owner's yes)
1. **Exe only.** Several peers in both transports, the hub relay, lobby record version 2, the switch, Invite friends, Kick. The script still sees only slot 2. Test: 3 exes on one PC over TCP (loopback), unit tests for the lobby record and the relay.
2. **See each other.** (Built as 13.26: poses relayed, blue stand-in figures with name tags. Enemies picking the nearest player moved to step 3: players 3 and 4 have no object in the host's game for enemies to hit.) The script reads `re7mp_peers_in.json` and gets one stand-in body per player, with name tag and health bar. Enemies pick the nearest player instead of "the other one" (the host's enemy target code, `A.*`).
3. **Live and die together.** Revive, bleed-out, spectate and the team wipe counted over everyone (today "both"). Ready checks (new game, scenes, doors, story events) wait for everyone.
4. **The rest of the messages.** Go through the `net_on` handlers one by one: which are for everyone (relay), which only for the host. Items, pickups, saves ("with Sam, Alex, Robin").

Step 1 can be done and tested without the game. Steps 2 to 4 need play tests with 3 or 4 people.

## Known problems and plan (sweep of 21 Dec, after the first real-game run of 13.28)
Proven in the real game with the private fake-player helper (alpha 20): the host waits for players 3 and 4 before a new game; their blue figures and tags; [45%], [downed], [dead]; a player who leaves disappears. Not run: real Steam with 4 PCs.

Fixed in 13.29:
- **Black screen after a cancelled ready check (two-player too, never reported).** The game's held New Game was dropped by the 120 s timeout and the panel's Cancel; the title menu had already faded out. Now a held New Game waits, says how to start alone, and starts alone with nobody connected for 30 s; Cancel becomes "Start alone". Seen in the game: started alone.
- Starting alone did not hide the others for the opening (figures over the video). P3/P4 figures now also hide while a game menu is open.

Open, in the order to do them:
1. **(13.30: step 4a built, see CFG.mp.ROUTES)** **Players 3 and 4 get none of the script's messages, and theirs are dropped by the host** (only enemy states, poses, names and team status reach them). So in their game: their shots do not hurt the host's enemies (joiner hits are `HIT.MSG` messages), enemies never hit them, doors, items, story flags and scenes are not shared, and chapter follow does not include them. Any scene where a joiner waits for the host's word can hold them for good. This is step 4; until then players 3 and 4 walk along but do not really play. Say so in the release notes and next to the switch.
2. **(13.34: built to the owner's rules of 21 Dec, see the CFG.mp block before THE BLEED-OUT and the 13.34 handoff entry)** **Deaths for players 3 and 4.** Their death code talks to the host by messages that are dropped: a player 3 who dies may spectate with no way back until the game is restarted. Decide: team wipe only when everyone is down or dead; who can revive whom; what a dead player 3 or 4 does.
3. **Players 3 and 4 are not drawn in from the title screen** (the 13.25 "new" word is a script message). They press New Game themselves; the host waits for them.
4. **(13.47: built, see CFG.aim.mp and the 13.47 handoff entry; not for chainsaw Jack, Mutated Jack and Marguerite on the tape)** **Enemies cannot pick players 3 or 4** in the host's game: there is no object for them to go for (step 2's moved item).
5. **(13.47: done)** Messages say "Both ready" in a lobby of 3 or 4 (cosmetic).
6. **(13.47: done, kind 64)** Chat and pings did not reach players 3 and 4.
7. **Still only between the host and the first joiner:** button presses (26), story step numbers (18, 40), item box (37), giving items (5, 6, 10), the "stuck" vote (44), menu and cutscene holds (35, 38, 39), weapon and moves of the stand-in (16, 17, 28, 51). Each needs a look at who the receiver thinks sent it before it goes into ROUTES.

## Difficulty
Today both players must pick the same difficulty in the Insert menu, or the new game waits ("They must match"), with a button "Use their difficulty". With 4 players: the host's difficulty is used, and the joiners follow it by themselves. Asking 4 people to match is a softlock in waiting.

## Risks and open questions
- **The frame rate on the host:** the enemy snapshot goes out 3 times. It is up to 3000 bytes a few times a second, so the network is fine; the cost is in the script's extra stand-ins.
- **Story scenes:** many hold "the other player" in place or move the stand-in. With 3 stand-ins each needs a rule. This is most of steps 3 and 4.
- **Bosses tuned for two:** the balancing page (13.23) is the place for a 3 or 4 player scale.
- **For the owner:** should Kick also show in a two-player game? Should the switch be visible to everyone, or only in alpha builds?
