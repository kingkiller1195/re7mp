Updated by the senior with every release. The newest entry is first. Treat these as leads with evidence, not orders. If a file shows otherwise, say so in your report.

## 2 Jan 2027, Claude J: 13.213, a second look at 13.211 and 13.212. NOT released, NOT RUN IN A GAME
The owner: "Do anything you think needs doing ... you can't use the PC yet". Tests: `tools/lua_13213.py`, `tools/lua_13212.py`. Found by reading, none of it seen in a game:
- **The cop at the window:** his second script (`600_Event_Dave_NearWaitByWindow_FFS`) asks first whether the first one is at its end in its own game; if not it ends for good, and the talk with it. Mine is begun only once my first is at StateEnd (row's `busy`, now also asked for `trig` rows); not within 120 s: left to my own player.
- **Lucas's second TV:** the story's flag could put mine past the step that gives the controls back. The flag waits while I watch (`r.i_watch`), and `CFG.tvask.let_go` frees me by hand if it is over and I still can not move. Count `let_go` above 0 in a report = the net was needed.
- **Crawling:** helped up while still being laid down, or after 14 tries to stand, I would have stayed on the floor. Done is now 3 s of standing; asked as long as I am low; a leg cut by the story is left to it. Report: `crawl_down`, `slow_up`.
- **A skipped scene:** speed 1 is set first, before the voices are stopped (an error there would have left the game at 8 times its speed).
- **Shared code:** new `tools/research/shared.py TYPE.METHOD`: says when re7.exe uses one piece of code for several methods, so a hook on one goes off for all. Of our named hooks only `GameManager.set_gameDifficulty` is one (= `InventoryContextMenu.set_Result`, the bag's small menu): it was kept as "the game", its answer as the difficulty. Only the real one counts now. Whether that ever did harm is not known.
- **Read and NOT changed:** the `..._SlowOpen_...` / `..._DefaultOpen_...` door scripts only change how fast a door swings, they open nothing. "Key doors open without a key": still in no report (1 Jan: several saves loaded in a row, and the early one has the door locked). The cop's kick runs in the other game in all four reports of 30 Dec to 1 Jan: look at it in the game before changing it.
- **Old tests work again:** `lua_13167`, `lua_13176`, `lua_13178_scenes`, `lua_1399996_voices` (their stand-ins were out of date).
- **Not read again:** enemy memory (`A.threat`) and the level voices, except by their tests.

## 2 Jan 2027, Claude J: 13.212, the bigger features of the list, AS GUESSES. NOT released, NOTHING OF IT RUN IN A GAME
The owner: "Start on the bigger features, just make guesses for now since we won't release yet, then when the PC is free I will tell you and you can test it out later, so nothing is done until it's tested". Tests: `tools/lua_13212_21.py` (two games at made-up tables), `tools/lua_13212.py`.
- **21 together against Hoffman** (`CFG.team21`, kind 107; story and Survival of the tape, not "21 Versus"): both tables get the same cards (the game's own shuffle put in an order both find from the host's number; cards the story fixes stay), the host's Hoffman decides for both, both get the host's trump cards. Hit, stay and a trump card are votes: the same = done at both; different = after 12 s the more votes, or a coin; one alone = counts after 20 s. The vote stands on the screen. Different cards (one came late) = everybody plays their own until the next deal. **Guesses, look here first:** that `PLDrawPhase_Test` can be put back to `Select` after a press without the table noticing; that `shuffle`'s four numbers are the story's fixed cards; that a card used by the other leaves my bag (`T.tidy`); the intro and tutorial of the story. Report: `together_21` (log, `together`, counts `agreed` / `coins` / `alone` / `apart`).
- **21 Versus, the other's trump card slides to him** (`V.slide`, "v|i|" on the duel's kind): `CardGameMaster.requestDealItem(1, ...)`, the game's own call for the other side. Guess: it lies face down. Count `slid`.
- **I crawl while I am down** (`CFG.crawl`): the game's own state without the cut leg (`PlayerOrder.setReserveProne`, `PlayerMovement.setReserveStand`), and I may move in it. If the wish alone does nothing after 4 tries, "is the leg cut?" is answered yes while down. Given up after 14: pinned as before. **Look at:** standing up after a revive, the hands and HUD while the leg's answer is on, a revive beside a wall. Report: `crawl_down`.
- **Enemies, first step: who they go for** (`A.threat`): what each player takes off an enemy is remembered and fades; who clearly did more (4 % of its health) draws it, 3 s after its last change at the soonest. All special rules (finish, arm's length, Jack, Marguerite, downed) come after it. Molded with an unreadable health keep the old rules. Marguerite's ambush keeps its pick 4 s (SEEN changing 4 times in 16 s, 31 Dec 04:12). Report: `enemy_aim.threat`. **The animations half of "Enemy overhaul" is not begun**: it needs eyes on a game.
- **The body's clips:** walk into run goes on at the same step, up and down takes 18 frames (`POSTURE_BLEND`).

## 2 Jan 2027, Claude J: 13.211, the owner's reworded bug list, from the files alone. NOT released, NOTHING OF IT RUN IN A GAME
The owner: "go through the whole buglist and do everything you can ... do not use re7 on this pc till I ask you to". Test: `tools/lua_13211.py`; step names of all rows by `tools/research/check_states.py` (mended: it crashed on a row whose `set` is a table). Reports read: the owner's 12 zips and the testers'.
- **"Should force but not teleport":** READ (new `pakread/evmap.py`: which script of a level starts which scene; `trigs.py`: which of them stand behind a trigger box). Such a script begins in both games now (rows of 13.211 in `GS.RUN_ON`), nobody is moved (`SCENE_RULES` "play" / "own"): Mia's entrance before the gate (c03e31_01), Marguerite in the pit, with the lantern, fleeing (c03e65, c03e66; the 29 Dec report has the two moves: 3 m and 5 m), Zoe and Mia waiting in the boat house (their endless scenes began on the stairs), the rope in Daughters (c07e44). **Brought over as before, because a player has a part in it:** untying Mia, Zoe's first talk; these two start by themselves now and need no look at her.
- **The cop at the window:** his two lead-up scripts (`600_Event_Dave_Far..`, `Near..`) begin in both. Not the play by name that got two players stuck on 27 Dec (13.999993).
- **Lines only one heard:** whoever speaks without a body is a sound object `snd_.._lvd_dialogue_..` (Lucas's loudspeakers, Marguerite, Jack; some 30). Its lines, and its sounds without text, go to the other game (`CFG.speech`, `V.level`, kind 49). The same one within 25 s is not said twice; 45 m.
- **Chainsaw Jack:** the 30 Dec report has the joiner hurt twice in 144 s of scissors. Cause NOT FOUND. Net: the blades' own points going fast through the joiner with nothing done by the game for 0.6 s = one hit of 250, 2.5 s apart (`J.tips`; the owner had the clip-based strikes removed for double damage: these are measured, and dropped when the game hurt). His link to the scissors is made again as often as needed. Their engine is stopped when the fight is over (`J.quiet`).
- **The saw thrown down after the bar:** a weapon more than 1 m from the hand was told as "not held" and jumped back into it. 4 m during a scripted move (`P.read`).
- **Birthday room:** the sink's handle (`sm0134_WashStand01A_InteractTxt`; its text comes with it), the lights at the door (tape), the sprinkler stays on until the lights have gone out here (`P.game_on`), TV 2: yes really watches now (only "beside it" before).
- **Ship:** Eveline's hand at the wheel's monitor for both within 20 m, and done for both; found Ethan (c04e77, c04e12).
- **Daughters:** the box Lucas's computer opens, the iron sheet before the gap. **21 Versus:** the menu keeps its words until the load.
- **Splitscreen:** player 1 loads an older save: the others load theirs of the same moment (within 10 minutes) through their own Continue, or come in at player 1's place; before, they took their newest. The launcher writes each copy's save times (`write_local_labels`).
- **Launcher:** the microphone signs are 18 wide, were 30.
- **SEEN IN REPORTS as working:** the lid and the box in Mia's tape (30 Dec: both done in both games). The body of a downed player crawls since 12.71; the downed player's own view does not.
- **LEFT, needs the game on this PC:** Marguerite's window grab (the aim goes over, 31 Dec; who is taken is not proven), crawling oneself while down, saw sparks, the cop's kick, red mist, ragdolls, the painting behind the ox, the sharper shared picture (would mean resizing a window in a scene), key doors open without their key (no report has it), the blur, most of Nightmare and Bedroom (changed in 13.158 and 13.179, not reported on since), bomb in the hand.
- **LEFT, a feature of its own:** voting in the story's 21, trump cards seen sliding, enemy overhaul, smoother transitions.
- **The list and an older word of the owner differ:** phone calls at the same volume everywhere (31 Dec: leave them as they are). Left.
- **Older, stale test:** `lua_13178_scenes.py` stops in `want_teleport`, before this build too.

## 2 Jan 2027, Claude J: 13.210, VR: the torch is back on the head. NOT released, NOT RUN IN A GAME OR WITH A HEADSET
The owner: "the vr arm torch is a bad idea and we should revert it". Out again: 13.192's torch in the left hand (and along the gun), the beam a flat player saw from a VR player's hand, its box, its crumb `vrlight`. The mod no longer looks for, turns or copies the game's light at all.
- **Stays:** the wrist display of the same build, and `P.turned` / `unit` / `arc`, which the hands at walls use. A word "l|..." from an older build is ignored.
- **Before 13.192 nothing showed a VR player's torch to the other player; so it is again.** Not asked for.
- **Tested:** `tools/lua_13189_vr_hands.py` (the torch stays put, nothing is told, nothing is made) and the other three VR tests. The launcher's text is changed, the launcher was not built again.

## 2 Jan 2027, Claude J: 13.209, the rest of the voice delay. = v0.13 alpha 123 (with 13.207 and 13.208)
The owner heard 13.208: "a little delayed but better" (no number given; nothing said about the direction). The long delay's cause is thereby confirmed; what was left was waiting by design.
- **A friend's voice:** 30 ms of breath instead of 40, caught up when more than 10 ms too much waits (was 20). Still grows by 20 ms, up to 120, on a line that is late; less again after 60 s instead of 20.
- **"Try it":** the microphone's sound is played as it comes (10 ms) instead of in whole pieces, with 10 ms of breath (`VoiceMixer::set_least`). So the test is now faster than a friend will hear you: for them add roughly 40 ms and the internet.
- **Left alone on purpose:** the 25 ms given to the loudspeaker ahead; less could crackle while the game runs. If the number on the page is small but it still sounds late, look at Bluetooth headphones first.
- **Tested:** RE7MP_ONLY_VOICE=1. NOT tried: a microphone, two PCs.

## 2 Jan 2027, Claude J: 13.208, voice chat: the delay, directional sound, microphone signs in the lobby. NOT released. The owner heard 13.207; nobody has heard 13.208
The owner after "Hear yourself" in 13.207: "my voice is delayed when I speak into it by about a second, we should make it directional audio supported too and we should have a mic icon on the lobby over someone who is speaking and muted".
- **The delay, likely cause (from the code, not measured with a microphone):** Steam's recording gives its sound late and in heaps; the mixer kept up to 0.4 s of a heap until the speaker paused; waveOut had 0.12 s more. **Now:** WASAPI directly (`Stream` in `voice_win.cpp`, woken by Windows, no sleep), 20 ms pieces, own packing (IMA ADPCM, 12 KB/s, `voice_pack`), 40 ms of breath (up to 120 on a line that keeps being late), and the mixer plays 8 % faster while too much waits. Loudspeaker part measured here with silence: 25 ms. The page shows the whole sum while "Try it" runs; about 100 is expected. Bluetooth headphones add their own, which the sum does not know.
- **Steam's voice calls are gone** from `steam_dyn`. So: voice chat works by IP address too, and the microphone is Windows' or the one chosen on the page (ini `voice_mic`), no longer Steam's.
- **Directional** (`voice_ear`, `VoiceWay`, ini `voice_way`): headphones = the far ear later (up to 0.66 ms), quieter and duller, behind = duller in both; loudspeakers = louder on one side; none. Height only weakens the side. Left and right are RIGHT by the code: the pose is the camera's, looking along -z (`CFG.FORWARD`), its right is +x. "Hear yourself walking around you": in front, right, behind, left, 8 s a round.
- **Lobby signs** (`draw_mic_sign`, `voice_signs`, `g_slot_mic`): green = speaks, red crossed = muted (by themself or by me), grey = quiet, grey crossed = no voice chat on over there. Only shown while my own voice chat is on. A click on a sign mutes that player, on mine my microphone. Everyone with voice chat on says so once a second (`kVoiceState`).
- **The microphone with the key** stays open for 10 s after the last word (nothing is sent), or the next word would lose its beginning.
- **SEEN:** the page and the four signs in the preview, silence through the real loudspeaker. Groups VOICE, LOBBY, TCP pass (the heap, the late line, packing, sides, the gate). **NOT tried:** a microphone, the click on a sign, two PCs, the zig build, whether Windows turns the game down while the microphone is open (then: Windows' sound settings, Communications).
- 13.207 and 13.208 do not understand each other's voices (13.207 was never released).

## 2 Jan 2027, Claude J: 13.207, proximity voice chat, first version. NOT released. Tested with engines over a pretended Steam; NO MICROPHONE WAS OPENED, nobody has heard it
The owner: "What about adding proximity voice chat to the game?", then "Release, then voice chat", as an alpha of its own. Tests: `RE7MP_ONLY_VOICE=1 re7mp_tests` (`tests/voice_tests.hpp`), `tools/lua_13207.py`.
- **Who does it:** the launcher, not the script. `src/voice_chat.hpp` (packet, loudness, mixer; no Windows), `src/voice_win.cpp` (one thread: microphone, loudspeaker by waveOut, key), `src/gui_voice.inl` (page "Voice chat", ids 2000 to 2027), Steam's ISteamUser voice calls in `steam_dyn_win.cpp`. winmm is linked (CMake and the zig script).
- **The way:** Steam records and packs (it leaves out silence and uses the microphone chosen in Steam), `PacketType::Voice` = 14, `ITransport::send_fast`: unreliable over Steam, over TCP only while under 16 KB wait. The host passes voices on and writes the speaker itself; a joiner only takes speakers it knows. Older launchers ignore the packet.
- **How it sounds (rules, not heard):** full up to 2.5 m, silent at 12 / 25 / 50 m or the same everywhere; left and right by the camera's turn (+x is its right: the convention of the poses, NOT checked in a game: if left and right are swapped, turn the sign in `voice_ear`). No place known (menu, load): the plain voice.
- **The microphone** is opened only while it is wanted: key held (default T, only with RE7 or the launcher in front), "Always", or "Hear yourself". Off by default (`voice=0`). Not in splitscreen, not with Ethan's friend.
- **In the game:** `re7mp_voice.json` says who talks, drawn at the left edge (`CFG.vchat`).
- **SEEN:** the page in the preview; Steam's library answers all the calls as it should without recording (its own rate is 24000 too). Groups LOBBY, TCP, IP, LABEL, REC, WATCH, INSTALLER pass; run them one after the other, two at once fight over ports.
- **NOT tried:** a microphone, two PCs, headphones unplugged, the zig build (only GitHub does it), by IP address without Steam running (no voice then), two game parts whose coordinates overlap (somebody could be heard who is not there).
- **Ideas the owner heard of, for later:** walls, a radio, enemies that hear you.

## 2 Jan 2027, Claude J: 13.206, the characters' voices: Lucas, my own hurt sound, players 3 and 4. = v0.13 alpha 122 (the owner said to release it). Seen playing in two linked games, NOT HEARD (the test games have no sound)
The owner: "Lucas's voice, your own hurt sound, then players 3 and 4; main house waits". Test: `tools/lua_13206.py` (two and four games). `tools/lua_1399996_voices.py` has been stale since 13.201 (its stand-in has no `CFG.ask.words`).
- **Lucas:** the game has no grunts of him, only sentences (SND_MSG_.._EM3250_..); the subtitles of the same name (msg entries 2545, 7174, 9151, 9599, 10833 of the main pak) say which is what. Short ones of the tape "21" (`snd_eventlist_DLC1_sm1468_v_dialogue`, Banned Footage 2), one by chance, 4 to 10 s apart (`gap`). Without that DLC only two lines for a kill, from the main game. Also for lucas_before and lucas_nah. SEEN: all his numbers are known to the files, hurt, healing and a kill played in the friend's game and in his own, no exception.
- **The mutated Lucas:** real sounds, `snd_eventlist_chp8_em4500_v` and `_v_2` (Not a Hero). READ only: the rig has no Not a Hero. "2 of 2 voice files loaded" is said for missing files too: `exists` decides.
- **My own hurt sound:** I heard Ethan as anybody. His 7 pain sounds on my player's sound object are stopped for 0.5 s (`V.hush`), mine is played. Not when the story has me be that character (`V.not_the_games`). SEEN: that object knows all 7, the calls go through. Whether a breath of Ethan's is still heard before the stop: ask.
- **Players 3 and 4:** in a lobby of 3 or 4 a voice goes as kind 64, "v|name|character|event" (older builds ignore it), and is played where that name stands; somebody in another part of the game: silence. Only in the test, no lobby of four was run.
- **A voice heard before its files are ready** waits up to 2.5 s (`V.late`); the first one was lost before.
- **Left:** Grandma Eveline, Pete and Andre have no list; the Molded have (`em4000_v`, `em4200_v`: DMG_S, DMG_L, THREAT, DEATH), the swamp man and others were not looked at. A kill is still a guess (13.178).

## 2 Jan 2027, Claude J: 13.205, the lift's door waits in Mia's tape too, a whole ride SEEN; a skipped scene's voices are stopped. = v0.13 alpha 121, with 13.202 to 13.204 (the owner said to release it)
Test: `tools/lua_13205.py`.
- **The lift (the owner, 2 Jan: the doors stay open for both, shut when both are inside, both ride), SEEN in two games in Mia's tape:** the rule that keeps the other one's door open (`X.cage_tick`) ran in chapter 6 only; also in 12 now (`X.CAGE_CH`). Rule off: the door shuts on the one outside after about 4 s; on: open again, and it stays. Then a ride from 2F to 1F with one outside: put in (`X.ride`), both doors shut, both cages within 0.2 m, both arrive and open together. Not tried: the mine's lift, the ship itself (chapter 6), the switches outside.
- **Skipped scenes that go on sounding, cause READ, the cure NOT HEARD (the rig is silent):** the sound was only muted (WwiseManager) and given back 1.5 s after the scene, a long line still running. `C.hush` stops the sound objects of the people in it (Pl.., Em.., cNN..). OPEN: what the level's own box plays (`snd_container_*`); stopping that could end a loop of the level. READ: "its voices are stopped: ...". Ask the owner which scene still sounds.
- **Rig:** `successInteract` alone only counts a lift button; a real press also runs `FsmExecute()` (13.45). The rig's launcher asks when the script is newer than it: answered No by `go.sh`.

## 2 Jan 2027, Claude J: 13.204, the branch `claude/funny-darwin-mgrf8q` merged (its 13.198 and 13.199, the two entries below). NOT released
- **Numbers:** `alpha` has other builds 13.198 and 13.199. In the script the branch's comments say 13.204 now; its two tests keep their names (`lua_13198_gone.py`, `lua_13199_box.py`), both pass with the merged script, and so do the tests of 13.198 to 13.203.
- **Conflicts:** only the build label and the notes. Both sides had changed `trigger_at`: both changes stay.
- **The sound errors had TWO causes, READ in the registers:** the joiner's 19 (2 Jan): the place was 0 = 13.203's fix; the host's 14: a place was there, the sound object was gone = `S.alive`.
- **SEEN in two games:** the merged script loads a save in both; `player_search`: found at once, a quick look 1 ms, the old walk up to 98 ms. The launcher builds on Windows. **NOT tried:** the orange boxes, one item for two hands, the lockpick for both.
- **`BUG_PLAN.md`** is brought up to date; the owner's Google Doc comes first.

## 2 Jan 2027, Claude K: 13.199 of its own branch = part of 13.204 on alpha, the small orange boxes (lid and contents), one item for two hands. NOT released, NOT RUN IN A GAME
The owner: "One player gets it, the orange lockpick box state and items inside should sync"; the box is the small unlocked one on the shelves with "typically a herb or lockpick" (`sm1793_KeyPickBox02A_NoLock`, its lid is an `app.InteractDrawer`). Test: `tools/lua_13199_box.py`.
- **Different contents, cause READ:** at its first opening a drawer picks from its own game's table. 13.15 made crates tell what was in them and left drawers ("NOT done"). Now every lid that rolls (drawers, lockers, small boxes) tells item and number in its message, and the other game writes it into `SetItemID` before it opens its own. Only where its own table is still there: what the level puts in itself is never touched. That `setFirstItem` takes such an id as it is, is a reading, not seen: **`box_contents.same` / `.differ` say it.**
- **Lids open in one save only** (names with KeyPickBox) are told once per meeting, as crates are; without contents.
- **The lockpick (`CylinderKey`) is one for both now**, it was a "key item", so both could take one. That this id is the lockpick comes from our own older notes and must show in a report. Undo: one line in `items.SHARE_NAMES`.
- **Both take one item in the same moment:** both kept it. Now the host keeps it, else the lower number; the other one's goes back (`reduceItem`) with "... was faster and has it". Ammo, heals, materials, lockpicks only; a weapon or a story key stays with both. Also when theirs was told before the thing lay here at all. Report: `item_sync.both_took_one`.
- **"The axe kill":** her health is set by `setHealth` now; before it was written into a copy (13.159's finding) and did nothing.
- **Looked at and left:** the last fallback of `HIT.apply` has the same fault, but it runs only where the game refused the damage: making it work could hurt a boss in a phase where nothing should. The net for the stuck pose of carrying Zoe: what is told is what he really plays, so a time limit would cut real holds; the log line of 13.196 first. The bursts of "InvalidOperationException": LIKELY the enemy list, up to 1 s old after a level goes away (caught, harmless). `N.force`: not touched.
- **Not covered:** both open the same lid within a quarter of a second. **Fuel:** in a drawer the opener's item counts now, so a player with the Burner gets fuel there only when the opener's table gave it; crates as before.
- **Try first:** one opens an orange box with the other in the room, then with the other far away; both reach for the same herb.

## 2 Jan 2027, Claude K: 13.198 of its own branch = part of 13.204 on alpha, after a code review: sounds on objects that are gone, the search for the player, the log. NOT released, NOT RUN IN A GAME
The plan for all open bugs: `docs/BUG_PLAN.md`. Test: `tools/lua_13198_gone.py`. Basis: a tester's files of alpha 118 (End of Zoe).
- **PROVEN: sounds were played on objects the game had taken away.** 14 access violations in `via.wwise.WwiseContainer.trigger`, caught by REFramework, the registers hold our "remote bomb set". Only the folder was compared, the voices alone asked `get_Valid`. Now `S.alive` for weapons, bombs, flame, voices and the body a sound is played on; a dead one is made again, at most every 3 s. Report: `weapon_sound.counts.gone`, `body_gone`. POSSIBLE, not shown: the open crash +0x24B17C4 is a heap broken by this.
- **The player after a load or a death** was looked for through the whole scene (30 to 40 ms, 5 of the 12 slowest frames). `mgr.player_quick` asks the engine for `app.Inventory` first. Not where the camera is = the walk as before; none at all = the walk after 5 s. Report: `who.player_search` (`found_quickly`, `walk_only`). If a mode finds its player late: look here.
- **"small actions" lines** are logged once each (3,258 in one evening); `lines_in_all` counts.
- **Measured from now on:** `bridge_reads.message_file_writes` (ms, kinds), `perf.lua_gc.used_kb_a_frame`, and the launcher adds `reframework_memory_settings.txt`. Why: REFramework runs Lua's collector itself after each frame, outside our timers; in its "Incremental" mode it takes up to its budget, 1 ms, of EVERY frame. The tester's 20 finished collections a second fit that in a simulation, but the script saw "generational": NOT KNOWN which.
- **Reviewed without a find:** the launcher's readers of network data (22 million damaged inputs with the memory checker), its tests with the memory and thread checkers, the script with luacheck. Not every line was read.
- **The Windows launcher was not built here** (one small change in `game_report_files`).

## 2 Jan 2027, Claude J: 13.203, the red dog's head is the finder's alone; the three-heads door takes its first head; the other player's voices in End of Zoe. NOT released. SEEN in two linked games, no play session
Tests: `tools/lua_13203.py` (two games joined through the real receiver), `lua_13159_ch2.py`.
- **The red head (the owner, twice: "only one person should have that"), SEEN both ways:** each game's own script gives it after Jack's kick. Whoever pressed at the body is the finder (`C.red_count`), tells "r|P", then "r|H" while it really is in the bag (kind 102); only on "r|H" the other one's goes. Both at once or an old save: nobody loses one. The bag was filled by script, the scene itself was not played.
- **The door, a fault since 13.159, FOUND and SEEN fixed:** ItemReactionABC rests in Default until the first head is in; `C.put` only took StateCheck_Reaction, so the net (finder gone) and "the doors agree" said "busy" for a FIRST head. SEEN: put in 5 s after standing there, the finder's absence pretended.
- **End of Zoe playtest of 2 Jan, BOTH halves (13.190, so before the fixes of alpha 119; the joiner's clock = the host's to 0.1 s):** the black screen after the cure confirmed from both sides (played by name 00:28:35.386, its script set 35.414: that game went black; the one who used the medicine did not). NEW: 20 voices heard of, none played: `trigger_at` handed the game a Lua table as the place, every one threw in WwiseContainer.trigger (19 + 14 exceptions). SEEN in the rig: table = exception, Vector3f = played. Hits every sound of the other player's with no body of ours there. The start of the episode is in neither file: the stuck carrying pose stays open.
- **Rig:** after putting back an older autosave Steam's list still holds the size of the newer one: "Loadable saved data could not be found" on the first start, gone on the next.

## 2 Jan 2027, Claude J: 13.202, the bug list from chapter 1 on: the cupboard's chain, a bar under held answers, the shutter's noise, Daughters' buttons, points the owner decided. NOT released. Partly SEEN in two linked games, no play session
Tests: `tools/lua_13202.py`, `lua_13159_ch1.py`, `_ch2.py`, `_ch3.py` (Mia at the gate is switched on in it only).
- **Fuse cupboard's chain, FIXED and SEEN:** it was hidden at the snap. Its own machine (a MotionFsm, step Interact_ChainCut) plays only the chain's clip and moves no player; it goes with the cutters of the body (4 frames apart) and lies on the floor (0.84 m to 0.01 m). `I.chain_fall`. Old news: hidden as before. READ: "the cupboard's chain falls here".
- **The call after the D-series arm, SEEN with the step pretended:** the press stays with whoever answers (`X.own_call`, step 1300 of c03_3_Main on, by the room's name). Only its flag is needed by the other game (READ) and is shared. The forced call itself was NOT reproduced: with the old rule the other player stayed free as well, the phone not ringing.
- **The garage shutter's noise, cause READ in re7.exe, NOT HEARD:** the check 13.200 holds back (b__14_1) also plays SND_FSM_SM9011_SE_SHUTTER_OPEN_END, which ends the loop. Played by hand now (`H.shutter_quiet`). SEEN: it still rises 630 of 630. The rig has no sound.
- **Progress bar under every held question** (`CFG.ask.bar`, drawn in `tapejoin.mid_text`): test only.
- **Mia at the gate is each player's own again** (`CFG.story.MIA.SHARED = false`); the two texts on the body ("sweet stench", "rigor mortis") stay with the one who presses: READ, they touch nothing but their own button (the note of 13.82 about the sign was wrong). NOT RUN.
- **Daughters, READ, NOT RUN:** the computer's password (Clear), the trophy (its press was shared because of "switch" in its name and opened both bags), the shutter's button (Push): three rows in `GS.RUN_ON`.
- **Open, the owner's list differs from before:** "Red dog's head should only be given to player who picked it up": head C comes to each game from its own script after the freezer scene (`CFG.crest`). Needs care: a lost head stops the story.
- **Rig:** a jump into the guest house leaves the opening film's black picture over one game (known since 30 Dec, no bug); Daughters by `chap.go(32)` hangs in IsSceneLoading in the splitscreen copies, with and without newGameInitParam: go in by the menu. The rig's own autosaves went into local1 and local2: put back.

## 1 Jan 2027, Claude J: 13.201, the bug list tried in two linked games: props, shadow puzzle doors, yes / no keys, VR hands at walls. = v0.13 alpha 120, with 13.198 to 13.200. SEEN in two games on one PC and with a simulated headset, no play session
Tests: `tools/lua_13201.py`, `lua_13189_vr_hands.py` (its stand-in for REFramework was wrong and is corrected).
- **Props ("General prop movement sync"), cause PROVEN, FIXED and SEEN:** a loose thing is drawn from a place the physics remembers (put there at LockScene, taken back at UnlockScene). Our glide ran in the script's frame: that memory then kept the OLD place for good, so the thing lay at the new place for the game and was drawn at the old one ("let go at 33.42, 1.0 s later at 34.02: put back"). Now in the game's own turn (`P.in_turn`); one that sticks is freed (`P.free_drawn`). SEEN: 4 of 4 moves stayed, 0 put back; before, all came back. The "shot" was pretended and the can slid by script; an enemy running into a thing (`by_enemy`) was not tried.
- **Shadow puzzle doors, FIXED and SEEN at the hall's puzzle:** Open_PauseEnd is only the finished picture. Open swings the door (6 s), then Open_PauseEnd, which frees the way (13.40). `P.reveal`; only for fresh news and within 30 m. Not tried: the old house's wall, the attic's toy house, a piece really placed and turned.
- **Yes and no:** the game's own Confirm (F) and Cancel (right click) from the controls menu, held 0.6 s (`CFG.ask.keys`, `words`); right click does not count while aiming. Y and N still work. SEEN with pretended keys: a tap is no answer, a hold is. Not pressed by a hand.
- **VR, PROVEN and FIXED:** `re8vr` never looks at functions put into the table `RE8VR`, so hands at walls (13.195) and the heal over the shoulder (13.193) never ran in any release, though both said "wrapped". The hook sits in the object's metatable now (`X.wrap`). SEEN: palms flat, 4 to 5 cm in front of the wall (before: 9 cm inside). The heal's hook is called; the healing itself was not tried. Every VR part ran without an error; pointing, holsters, reloading, wrist and passing were NOT tried.
- **SEEN working:** a map found by one is there for both after 2 s (13.198); a character and own hands for each splitscreen player; the shared cutscene picture in the top/bottom split; the body is there after a load.
- **Mia's tape, step 200:** both games take the steps together, but Eveline herself was not there in the rig. OPEN.
- **The cop at the window:** not played for the other player within 12 s after a load ("a load ended 4 s ago"). By design, could look like the bug on the list.
- **Rig:** the splitscreen copies get their script from `private-tests/local/RE7`; `again.ps1` puts the newest one there.

## 1 Jan 2027, Claude J: 13.200, one picture for a cutscene in splitscreen; the shutter, the VHS picture, Eveline and the fridge tried for real. NOT released. SEEN in two linked games on one PC, no play session
The owner's PC may be used for RE7 again. Tests: `tools/lua_13200.py`, `lua_13199.py`, `lua_13159_ch2.py` (shutter), `RE7MP_ONLY_LOCAL=1`, `RE7MP_ONLY_LABEL=1`.
- **One picture for cutscenes (splitscreen):** when every player is in the same scene, the launcher lays the 16:9 middle of one game over the whole screen (a Windows thumbnail, click-through, gone 1.2 s after the last call). The game shown is the one that began the scene first (`re7mp_local_scene.json`, `re7mp_local_show.json`); only that one is heard. Switch "One picture for cutscenes" (on). Report: `shared_picture`. SEEN, 2 players side by side: begins and ends 0.3 s after the scene, true proportions, the skip question is inside it, not shown when one of them is not in the scene, makes way for another window; 57 to 59 fps, one frame of 0.12 s at each switch. NOT SEEN: top/bottom, 3 or 4 players, films, subtitles in it.
- **VHS picture in a tall window, FIXED and SEEN (13.199's fix was wrong, taken out):** the dark round frame is neither a camera filter nor the camcorder's interface but an effect on the camera (`effect_envm_chapter1_27`, mark `app.EPVStandard.HideEffectForVR`), as wide as 16:9. It can not be scaled; it is hung nearer (`L.tape_plane`). Seen in the first tape only. Report: `tape_picture.moved`.
- **The garage shutter, FIXED and SEEN (13.199's fix did NOT work: it still jumped, in 0.1 s):** OpenState has no movement in it. GimmickOpen starts the real clip, and a turn later `app.Shutter.<processOpen>b__14_1` lets it fall because nobody pushes here. That check is held back for this shutter until the clip is over. SEEN: 2.7 s from shut to open, then GimmickOpen_End. READ: "it rose for x s (GimmickOpen, 630 of 630)". The press was made by setting the switch's step SwitchOnCheck, not by a player at the switch.
- **Eveline at the pillar (13.199), SEEN both ways round:** one player goes round, the other stands still: speech, warp to the door and her run come in both games within 0.2 to 0.6 s, and the door is free in both.
- **Guest house fridge (13.199), SEEN:** open, shut, open again, pressed by either: the other follows within about 0.7 s and waits for the right press.
- **Not tried:** 13.199's characters per splitscreen player, props from afar, Pete's and Eveline's lines; all of 13.198.
- **Save set-up window:** it comes again when the splitscreen folders are there without `re7mp_ready.txt` (Steam's cloud can bring them so on a second PC). Continue with nothing ticked goes on and overwrites nothing.
- **Rig:** a chapter started without `newGameInitParam` first hangs in the load (IsSceneLoading): the rig's own fault, no player does that.

## 1 Jan 2027, Claude J: 13.199, the garage shutter rises, a character for each splitscreen player, props moved from afar, the guest house fridge and lines, Eveline in the cargo hold. NOT released, NOT RUN IN A GAME
From the level files, re7.exe and the old reports only (the owner's PC is not to be used for RE7). Tests: `tools/lua_13199.py`, `lua_13159_ch2.py` (shutter), `RE7MP_ONLY_LOCAL=1`. Stale before this build too: lua_1319, 1351, 1365_puzzle, 1397_ship, 1397_house.
- **Eveline at the door, ship tape (the owner, pressing), FOUND by reading:** our row for `475_Runaway` looked only at the newest of their steps. "Shuts the door" was allowed only after TriggerTest, so with mine still waiting for its own speech (the trigger behind the pillar) "runs" was lost, and she stood where `475_Em3500_Warp` had put her. Now: put at the door, run, door, in that order (`GS.runaway_*`). READ: "475_Runaway: ... had Eveline run away", "the door is shut here too".
- **The shutter:** the other player's was put straight into its raised picture (GimmickOpen_End). Its step OpenState plays the whole rise and asks for nobody at the switch; at the shutter's own speed, then GimmickOpen_End. READ: "it rose for x s".
- **Local co-op, characters:** one `re7mp_char.json` was copied to every copy. Each player has their own now (Character page, a list "Player 1, 2 ..."; ini `local_char2` to 4; `sync_local_character`). SEEN in the preview.
- **Local co-op, VHS picture:** the camcorder layer (`app.VideoCameraUI`) is fitted evenly to 16:9; told to stretch in a window of another shape (`L.stretch_tape`). If `local_coop.tape_picture` names nothing, the lines come from the film timeline RetroFilm.tml instead.
- **Local co-op, left:** own hands only for player 2: LIKELY the model that never got ready, fixed in 13.187. Echo: one voice since 13.128. End, load and Continue: 13.179 and 13.185. A shared screen for scenes: not built, ask the owner.
- **Props:** only one within 2.5 m of a player was ever told. Also told now: one I shoot (near the line I look along), and, by the host, one an enemy runs into. Counts `by_shot`, `by_enemy`. Seen in the reports: what is told does arrive and comes to rest right.
- **Guest house fridge, PROVEN by its own machine:** the step it waits in begins with the door's picture at rest and overwrote our swing. Shut by its own step Interact_Close; open: the waiting step comes when the swing is over (`P.swing_settle`).
- **Lines:** Pete at the ladder and Eveline's three sentences at the corroded door hang on triggers of each game's own: shared (`trig` rows). What Pete and Andre say to the JOINER was never told to the host: both ways now (`V.NPC`).
- **Not touched:** the tape's end at the same time, bolt cutters in the basement (the cut is told as it begins; LIKELY the lag fixed in 13.188), Mia frozen, Mia's crawl (`c01e04_00` is shared), the blur. Files of both players are needed.

## 1 Jan 2027, Claude J: 13.198, the bug list from the files alone: maps, three things of Daughters, the burnt body at the 21 table. NOT released, NOT RUN IN A GAME
The owner needs the PC: **no RE7 and no test copies on it until they say so.** Test: `tools/lua_13198.py`. No report is newer than 1 Jan 00:54 (13.179), and all of them were read before.
- **"Map Pickup Sync":** SEEN in a report: "you picked up Chapter3_2Map: map, so it is not shared". READ: a map is one bit in `app.MapManager.MapFlags`, no bag asks for it. The bits are told on kind 73 (`f|chapter|bits`; older builds ignore it) and added, within one chapter, 8 s after it began (`CFG.mapmark.found_tick`). The map in the other world stays lying there.
- **Daughters, "Small component", "Rope pickup", "Red dog relief":** READ, the episode's own item list (pak 530610, entry 8215). The relief is `3CrestKeyBch74`, not the main story's `3CrestKeyB`, so no rule met it. All three go into both bags now by the car key's way (`items.COPY_NAMES`). That the small component is `TrophySwitch` is LIKELY, not certain.
- **21, "charred body should reset at round 4":** READ: the burns are put back by `CardGameObjectElectricMachine.initEffectBurned`, which nothing in re7.exe calls. Called for both as the electricity ends (`V.unburn`).
- **Looked at, left alone:** the taped (orange) box: in the 1 Jan pair the press did arrive in the other game; what is missing there is not known. Key doors open without a key: the one unlock without a key in the logs is Bedroom's own script. The ox painting: no such object found by name.
- **Read next:** `map_marker.counts.maps` and its log ("the other player found a map"), "your own one is in your inventory too" for the three things, "burns taken off" in the 21 lines. WANTED: both files of Daughters, and of any taped box.

## 2 Jan 2027, Claude K: 13.197, old copies of the debug file, and whole logs in a report = v0.13 alpha 119 (with 13.196; the owner said yes). NOT RUN IN A GAME
The owner: "debug logs should keep an old copy of the previous debug log the same way reframework does". Two things had cost the start of the End of Zoe run:
- **debug.json was written over at every start** (the report had a later solo session's). `CFG.dbgf.keep`, once before the first write: `debug.prev.json` and `debug.older.json`. A "Reset scripts" is the same session (`debug_session.txt`). Both are in the bug report (`game_report_files`).
- **REFramework's log was cut to its last 960 KB**, half of it "small actions: I play ...". A log over 4 MB loses those lines first (`without_chatter`), then its middle. The launcher's own older copy is stored whole: it was cut twice, which hid how much was gone.
- **Zipped (the owner: "they should be zipped and then sent"):** `deflate.hpp` (our own writer; the reader was there), `make_zip`, `unpack_bug_zip` (limits: 64 files, 32 MB each, 128 MB). The tester's files: 2.3 MB to 238 KB, about 2 s across instead of 18. The report zip itself is compressed as well. "[zip] " at the start of the note says the asking launcher can read one; with an older launcher on either side the files go one by one as before.
- **Needs the new launcher too**: script alone keeps the files, the launcher puts them into the report. An older launcher sends neither.
- **Tests:** `lua_13197_debug_kept.py` (5, real files), new checks in `core_tests.cpp` (`RE7MP_ONLY_INSTALLER`), the three checks. The Windows launcher itself was not built here.
- **Read next time:** the log line "the debug file before this one: ..."; "lines ... left out by the launcher" at a log's end; the launcher's "zipped for sending, x KB to y KB".

## 2 Jan 2027, Claude K: 13.196, End of Zoe: a tester's seven bugs. Released in alpha 119. NOT RUN IN A GAME
Only the HOST's files came (13.190 in both games); the log of the first part of the episode (opening, Zoe to the boat) is cut off.
- **7, the second player black for good after the cure (c09e43_00). Cause PROVEN.** The scene was played by name AND `700_Em6800UseMedicineEvent` was put to the step that asks for it (00:28:35); in the run before, by name only (00:18:46). The results belong to the script. Now `CFG.story.zoe_first` / `zoe_script`: every c09 scene with a row in `BY_SCRIPT` goes through the level's script, read live; by name only when that script is not in the level. `GS.serve_run` does not put a script into a scene that plays by name (`forced_by`).
- **6, the swamp man kills the joiner in his own death scene.** `CFG.aioff.swamp_over`: from c09e42_00 on (180 s, or a load) nothing hurts or grabs the player, his copy gets no AI back. WHY he was still alive there is not proven.
- **5, the boards. Likely cause:** only the `..._BreakBarricade.._Break` pieces broke; what blocks and asks for the punch is an `app.CH9BreakGimmick` beside them. `P.boards_finish`: strength to 0, solid / drawn / asking parts off. Object layout unknown: `world_sync.zoe_boards` says what was found.
- **2, gauntlets on the hands. Cause found:** layers `pl90x0_Gauntlet_*` of Joe's hand models were always on. Now only with a gauntlet in hand (`CFG.wpn.glove`); then on both hands (which one is not told).
- **4, hands gone. Cause found** for the restarted session: once the game had been seen to use pl9011/21/30/40 only those were asked for, none loaded, nothing took their place (`CFG.pack.parts_of`, `drop`). That this began at the Zoe scene is a guess that fits. **The stuck carrying pose is NOT fixed:** nothing in the files says what played; now in the log as "small actions: heard from them".
- **3 and 1, the boat and the black screen after the opening: GUESSES** from 7's fault. c09e0x / c09e1x are started by each player's own level only (`level_only`); the other player is still brought there. F4 warns when there is no floor at their place here (`CFG.tp.no_floor`; a second press goes anyway).
- **Logging:** "level script ..." lines for the episode's numbered scripts (60 at most).
- **Tests:** `lua_13196_zoe.py` (15), the three checks. `lua_1319.py`, `lua_1351.py`, `lua_1365_puzzle.py` fail the same way on 13.195: stale.
- **Read next time, BOTH files:** "started here by my own ...", "played by its name", `world_sync.zoe_boards`, "level script" lines round the boat, "heard from them" after Zoe is put down.

## 1 Jan 2027, Claude K: 13.195, VR: hands stop at walls with the palm flat, buttons give way = v0.13 alpha 118 (with 13.191 to 13.194; the owner said yes). NOT RUN IN A GAME OR WITH A HEADSET
The owner: "when you are touching a wall hold Ethan's palm out and keep it like that ... the arm shouldnt extend any further than the wall, same when pushing a button, it should depress and go back up as you press it".
- **Walls** (`X.walls`, `X.surface`, `X.arms`): the game's sight ray (`CFG.aim.eye.blocked`) from the eyes finds the surface and how it is turned, ten times a second. `RE8VR.update_hand_ik` is wrapped: after REFramework's own arms the hand at a wall is solved once more with its goal in front of it. The palm's way is read from the knuckles. Empty open hand: flat; closed, pointing or full hand, gun hand: only stopped. Both hands on the gun: untouched (the aim). His files are untouched.
- **Buttons** (`X.press_in`, `X.part`, `X.sink_draw`): the joint with button / btn / push in its name (or the only one besides the root) follows the hand in, 12 mm at most, and back. All the way in = "use", also when pressed slowly.
- **The other game** sees it: it is sent the hand joints. The hand-place measuring (`V.moments`) pauses while a hand is held back.
- **Guesses:** that the wrap is what REFramework calls (`arm_calls` above 0 = yes) and its calc can run twice; that the sight ray stops at all a hand should (glass, gratings: perhaps not); the 4.5 cm of the palm; that buttons have a joint of their own. A gun's barrel still goes through walls.
- **Tests:** `lua_13189_vr_hands.py` (113), the older VR tests, the three checks. **Read next time:** `vr_addon.play`: `hands_at_walls`, `counts.arm_calls / held_back / walls / buttons_sunk`, the "button ...: no moving piece found (joint names)" lines.

## 1 Jan 2027, Claude K: 13.194, VR: the hand with the gun uses things too. NOT released, NOT RUN IN A GAME OR WITH A HEADSET
The owner: "instead of an empty hand it can be an offhand or with a gun in it". The off hand could already. `X.hands_on`, `ARMED_*`: with a weapon in it a hand pushes doors and buttons (quicker, the muzzle counts) and takes with the grip from 16 cm (that grip is the aim too); nothing for 0.6 s after a shot.
- The owner: "the health bottle should come from where praydogs had it": `X.behind`, his own measure, with the LEFT hand over either shoulder (his was the right one); then tipped over the right arm as in 13.193. The chest only gives.
- **Guess:** the distances; a knife swung at a door one looks at may open it. **Tests:** `lua_13189_vr_hands.py` (100), the three checks. **Read next time:** the "used by hand" lines.

## 1 Jan 2027, Claude K: 13.193, VR by hand: using things, healing, feeling, ducking. NOT released, NOT RUN IN A GAME OR WITH A HEADSET
The owner (the only VR player: VR + VR matters little now): "The bottle heal is over the right shoulder and left shoulder and then trigger to use so we can change that to yours, yes all of them are great, button pushes in vr would be great too".
- **Using things** (`X.hands_on`, `X.watch_target`): the thing whose button help the game shows (`InteractObjectBase.isDispTargetKeyHelp` answers yes) with my hand at it: the game's own "use" is pressed. Grip for all; doors and `SendFsm` things also by a push. So one still looks at it. Nothing of the co-op sync changes. A door is NOT swung by the hand.
- **Healing** (`X.heal`, `X.own_heal`): bottle from the chest (the last one and alone too), left hand over the right arm 0.5 s, the game's heal button. REFramework's gesture is kept from finding a bottle by a wrap round `RE8VR.update_player_gestures`; his files are untouched. Box off = his is back.
- **Feeling** (`X.feel`): kick by the gun, blows, a heart under 30 %, on top of REFramework's rumble.
- **Ducking** (`X.duck`): 0.4 m down presses crouch; the button is found by trying two and reading `PlayerMovement.IsCrouch`.
- **NOT built:** darker edges, calmer grabs, hiding the game's ammunition display. Their names are not known; `vr_addon.play.names` (`displays_on`, `dark_edges`) lists them in the next report.
- **Guesses:** that the help check is asked for the looked-at thing only; every distance; that the wrap is what REFramework calls (`counts.his_gestures` above 0 = yes); that the heal button picks a bottle; the view's height while ducked.
- **Tests:** `lua_13189_vr_hands.py` (96), the older VR tests, the three checks. **Read next time:** `vr_addon.play`: `counts.help_asked / help_yes / used / found_by_hand / healed / his_gestures / ducked / kicks / blows`, `last_target`, `duck`, `duck_button`, `names`.

## 1 Jan 2027, Claude K: 13.192, the torch in the left hand and a wrist display in VR. NOT released, NOT RUN IN A GAME OR WITH A HEADSET
The owner: "Wrist and torch are a great idea, let's have that too".
- **Torch** (`X.torch`, `X.torch_place`; `CFG.vrplay.find_lamp / steer / lamp_back`): nobody had written down which object the player's light is, so it is looked for: a `via.render...Light` under the camera or the player, or near the eyes, that is on and shines where the camera looks. It is turned to the left hand's fingers, along the gun when both hands hold it, back to the head when the hand hangs down. Its place in its parent is put back before each look.
- **The other game** (`l|`, `make_light`, `their_light`): it showed no torch of the other player at all until now. One light is made with the numbers of that player's OWN torch (so theirs must have been on once), without shadows: frame rate first, so it shines through thin walls. Crumb `vrlight`: off for a session after a crash there. Only for a VR player's torch.
- **Wrist** (`X.wrist`): the floating name's words, two lines. Loaded rounds from `getWeaponGunSaveData()` as the item box reads them, twice a second while looked at.
- **Guesses:** that the light is found; that the picture uses the turn given just before PrepareRendering; the size of the words.
- **Tests:** `lua_13189_vr_hands.py`, the older VR tests, the three checks. **Read next time:** `vr_play.torch` (`found`, `light`, `errors`), `vr_addon.play.counts.wrist`, `switched_off`.

## 1 Jan 2027, Claude K: 13.191, throwing a magazine or an item in VR. NOT released, NOT RUN IN A GAME OR WITH A HEADSET
The owner: "vr players could throw mags to the other player, the mag could drop to the ground for the other player as ammo on the ground wherever it lands".
- **Changed:** `X.swing / speed / landing / throw` (add-on): the grip opens while the hand moves at 1.8 m/s or more, away from me and not at the other player (there it is a gift). `give.throw` (re7mp.lua): out of the bag in the game's own turn, counted before and after, then `give.pending_drop` with a place (`spot`), which is the discard's own way to both games. `CFG.vrplay` `a|`: the same arc drawn in both.
- **Stays in the bag:** the last of a kind, no floor within 2 m below or 1.3 m above my feet, no answer from the ray. If it cannot be put down after all it goes back onto the stack.
- **Guess:** the speed limit and the gain 1.2; that the ray (`EffectCheckVision`, sight) stops at all that stops a magazine: through a window or a grating it may land on the other side.
- **Not handled:** a load while it flies.
- **Tests:** `lua_13189_vr_hands.py` (60), the older VR tests, the three checks. **Read next time:** `vr_addon.play.counts.thrown / not_thrown` and its lines ("thrown: ... m/s"), the `throw:` lines of the trail.

## 1 Jan 2027, Claude K: 13.190, holding a magazine or item out to be taken; finger poses in VR = v0.13 alpha 117 (the owner said yes). NOT RUN IN A GAME OR WITH A HEADSET
The owner: "when you reach out with it to gesture a pass then it should offer the mag to the other player on flat screen and in vr the other player can take it from your hand"; "fingers and hand poses ... thumbs up and index supports".
- **Held out** (`X.offer`, `X.reaching`; `CFG.vrplay.hold_out / take / take_step`; kind 106, `o|` and `g|`): left hand 0.35 m nearer to them than my head, them within 1.8 m, 0.25 s. They answer with F / A held 0.4 s (bar from `padkeys.step`) or a grip within 0.24 m of that hand. The gift itself is `give.item`, unchanged (3 m, last one stays). A magazine stands for up to 10 of that gun's ammunition in the INVENTORY, not for what is loaded.
- **Fingers** (`X.fingers`, `X.shape`; `CFG.vrplay.pose`, `f|`): from grip, trigger and thumb buttons. A hand with a weapon keeps the game's grip. Written just before PrepareRendering, on my body and the stand-in.
- **Guess:** fingers bend about their joint's Z. Which way closes is learned from the right hand round a gun (`P.learn`), the thumb's shape too; before that + on the left is assumed. A box turns it round.
- **READ:** REFramework gives scripts buttons only. Real Index finger tracking (and a resting thumb) would need a small native plugin asking SteamVR for the hand skeleton; not made, the owner was asked. The message has five numbers a hand for it already.
- **Also:** pointing needs the trigger let go (a thumbs up with the arm out was a ping). An add-on newer than re7mp.lua no longer throws every frame.
- **Tests:** `lua_13189_vr_hands.py` (47), 1336, 1355_vr, 1360_vr, 13160, 13164, the three checks.
- **Read next time:** `vr_play.fingers` (`learned`, `way`), `held_out`, `offered_to_me`; counts `held_out`, `asked`; `vr_addon.play` counts `taken`, `took`.

## 1 Jan 2027, Claude K: 13.189, VR co-op with the hands (praydog's VR, our own add-on). = v0.13 alpha 116 (the owner said to release it, to test it). NOT RUN IN A GAME OR WITH A HEADSET
The owner: no permission from VR Reloaded's author, so our own on top of praydog's VR; any headset, and two VR players. Test sheet: top of `VR_TEST.md`. The launcher puts it in with the VR support box, as before; its message names the gestures.
- **Changed:** `addons/vr.lua` (`V.x`): name and health in the world, high five / fist bump, pointing, passing an item, holsters, reloading by hand; a switch for each. `re7mp.lua`: `CFG.vrplay` (kind 106, both sides: what is in the left hand, touches, points), because a flat partner has no `vr.lua`; `give.item`; crumbs `vrtag`, `vrprop`.
- **READ in VR.cpp (REFramework master, maybe not the installed revision):** `on_pre_gui_draw_element` moves only GUIs whose ViewType is Screen. So a GUI of our own set to World should stand in the world in the headset. That is the guess the name tag rests on.
- **Name tag:** the file of the game's subtitle panel; which line, and its parents' play states, are read from the real panel while a subtitle of ours is up (`X.tag.study`). Size is a guess (slider).
- **Holsters and reloading press the game's buttons** (`app.Pad.update`, weapon cross, `RLeft`): no weapon or ammunition is touched. That RLeft is reload with the game's default layout is assumed.
- **Models:** the game's ammunition (`wp1011` ...) and herb; names from a public file list. They may look like a box, not a magazine.
- **Origin:** nothing from VR Reloaded's files. Said openly: one older line of these notes about it (that it blocks the game's reload call) came up in a search; not used, ours presses the button. With it installed (a global `__vr_...`) holsters and reloading stay off.
- **Limits:** host and first joiner only. Somebody on a flat screen can be high-fived, their hands are the animation's. The last one of a kind is not offered unless the "last one" box is ticked.
- **Tests:** `tools/lua_13189_vr_hands.py` (new, two VR players included), 1336, 1355_vr, 1360_vr, 13160, 13164, the three checks.
- **NOT tried:** everything in a real game. **Read next time:** `vr_addon.play`, `vr_play`.

## 1 Jan 2027, Claude J: 13.188, the link fell behind and never caught up; 21 to game 4; the badge's points, nine ranks, RE8's achievements. = v0.13 alpha 115 (the owner said to release it if nothing is wrong)
Two linked copies on one PC. "SEEN" = there. Everything from 13.181 on is in this alpha; none of it had a play session.
- **THE LINK, PROVEN, the most important one:** `Engine` read ONE packet a pass, and a pass looks after all files: about 60 a second. A PC busy for a moment fell behind, its confirmations waited in the same queue, everything was sent again and filled it further. MEASURED at the table after a compile: 243 s late, and growing. Now all that waits is read in one pass (128 packets or 10 ms). Same bad connection, 60 messages a second, one stall of 3 s: half of them after 10.6 s before, 0.15 s now; 1413 delivered twice before, 0 now. It is the same loop over Steam, so any "late" report from an older build may be this. Compare the clocks of both files first.
- **At the 21 table** the place of a sitting player was told 25 times a second; once a second now.
- **21, the camera shook:** the trembling after a lost saw round (`c07e25_36`, Card_Fear_Loop) is a loop nobody ends; `V.keep_seat` ends it after 4 s. MEASURED 1.4 degrees before, 0.05 after. SEEN ending by itself (the scene was called by hand).
- **21, the saw's counter** flipped for ever: `setPlayerFlipStop` / `setBankerFlipStop` are the story script's, called now (`V.flips_stop`). SEEN.
- **21, game 4, SEEN on both screens:** fingers and claws whole at its start, cut off again; every result mirrored; a table that was four minutes apart found itself again when the link was new.
- **21, the pain after the cut, MEASURED:** blood and finger in one frame, the pain scene 0.06 s later; the 0.7 s before the hand jerks is the game's own animation. Left.
- **Not a Hero's record, SEEN:** both of them, difficulty from the host, an easier host counts for both, an end is written with rank, difficulty and seconds. The end was called by hand, not played.
- **Badges:** each says its points (bronze 1, silver 2, gold 4). Nine ranks; the last one asks for every point there is, so the ceiling rises with each new badge; a rank once reached is kept (`best_rank`). Another launcher is told the fifth rank at most (`kRanksTold`; an older one throws a card with a higher rank away) and works the real one out from the badges.
- **Achievements on Steam:** RE8's too (keys `a1` to `a64`, tab "Steam", "Show RE8's"); all that are done are read from Steam's own `UserGameStats_<account>_<app>.bin`, the library page's file names 12 of a kind at most. No points.
- **Tests:** CARD, LABEL, TCP, IP, LOBBY, REC, BOT, INSTALLER, LOCAL, SAVES, WATCH pass, one after another (two runs at once share ports: BOT failed once for that). TCP failed 5 of 7 times on "both active after the host came back", 1 of 6 with the old reading: its pretend game stopped 0.1 s after the joiner was back. It plays on now: 8 of 8.
- **NOT tried:** the link over real Steam, a real end of Not a Hero, anything with a real second player.

## 1 Jan 2027, Claude J: 13.187, fifteen new characters and what unlocks them; 21: the chair, fingers, own hands, the mouse, a hit at once. NOT released, no play session
Two linked copies on one PC. "SEEN" = there. Who earns what: `UNLOCKS.md`. Read first in a report: `my_own_body` (why, errors), `hair`, the 21 block (`opponent`), `this_episode_counts_as`.
- **Characters:** all fifteen of the sheet, SEEN as the other player's body and as my own hands. Ten are locked, and the three Molded of 28 Dec can be earned now too (badges `two`, `nig`, `mad`). On the sheet 12 and 13 had each other's name: Em4400 (12) is the fat white Molded, Em4600 (13) the slim one; the owner's unlocks went by the numbers.
- **Own body, PROVEN:** a model's first object never gets ready by itself, and the mod waited 12 s for it (twice for some): "only mias first person model loaded". A new one is made every 3 s now: on after 5 s the first time, 0.7 s later on. And a body with too few joints switched everybody's own body off for the session.
- **In my own view** the fat white Molded and the mutated Lucas have the slim white one's arms; both soldiers' helmets are off (materials). **Mutated Lucas** is 55 % (his hip stands at 1.82 m).
- **21, the chair** (`CFG.foe21`), READ and SEEN: characters from the game's files had no head there, Molded were refused, Mia showed both faces. **Fingers:** `Em9800Control.cutFinger` hides a part of his mesh, 1 = pinky; the character loses the same one, a Molded the claw (`Rw_04 02 01 03 05`), and has it back when his is back.
- **21, my own hands** are my character's (`table21` in `CFG.myself.want`), my cut fingers by the machine's `FingerCutEndBit`. A Molded's places are copied without its head (`F.follow_me`).
- **21, the mouse:** pointing at "Play 21 Versus" chooses it, a click sits down (`V.mouse`). SEEN at 1264 x 711 only.
- **21 at the table:** claws lie along the fingers they stand for (`F.lay`), blade arms stay off (`F.BLADES`: one stood through the table like a horn), the mutated Lucas keeps his own proportions (`F.pose`).
- **21, two hangs, SEEN:** the joiner sat down first and his first deal was forgotten when the host's deck came (`V.new_match`); the table's master machine was still off when the others were found, and was never looked for again (`V.find`).
- **21, a hit** was told 1.2 s after the press (MEASURED), now at it (`V.told_early`). My first version stopped my own card (the guard "outside my turn"): found by the owner, now in `tools/lua_13156_real21.py`.
- **Marguerite's hair** is cloth (`GpuCloth`, `em3170_sim.gpuc`, `em3870_sim.gpuc`): made by `CFG.hair`, `cloth_runs` true.
- **Title cassettes:** kept when the list of players is another one for a moment, and when the file is read while it is written.
- **RE7's achievements on Steam are worn like badges** (the owner): tab "Steam" on the rank card, keys `s1` to `s64` among the three worn ones, a round medal on every cassette; no points; an older launcher leaves them out. Steam is asked again every 5 s until it has answered (`trophies_known`). SEEN in the preview.
- **The chair, second round, all SEEN:** the walking body stood there too (hidden now: "they sit opposite"); the mutated Lucas leaves his spikes and tentacles off and lays his hand in the trap (`F.BARE`, `F.ARM`); at a new game the man in the chair is another one, 20 errors in that moment had switched the pose and the fingers off for good (now a short rest, then everything anew); the finger machine keeps its mark through the electricity and the saw (my cut fingers count in a game of fingers only).
- **The matches:** game 1 whole with an earlier build of today (won by A, electricity begun), and three rounds with the last one, every result mirrored; then both windows were closed from outside (no dump, no Windows error, the link programs too).
- **NOT tried:** fingers given back in game 4 by a real game (only by switching the parts by hand, SEEN), the saw with the new characters, the last form of the two hang fixes from a fresh start, the small Lucas walking with a gun, a real ending of Not a Hero or End of Zoe with the new record (`CFG.badges.follow`), any unlock in a real session, players 3 and 4 as the new characters, VR, other shapes of the screen with the mouse, voices of the new ones (Jack, Marguerite, Mia and Zoe borrow their own).

## 1 Jan 2027, Claude J: 13.186, Mia had the evil Mia's eyes; her new picture. NOT released, no play session
- **Cause, PROVEN:** her eyes are ONE layer for both Mias (`em2050_Eye_Blend`), mixed by its `BlendIntensity`. The game's `Em2000FaceModeController.getTargetBlendRate` gives 1 for the friendly Mia and 0 for the evil one; the file's own value is 0, and we only switched the skin.
- **Changed:** `CFG.body.face.eyes` writes 1 wherever her skin layers are set (the other player's body, players 3 and 4). The enemy Mia keeps hers. SEEN on the other player's body: dark, pale and right eyes side by side, then set by the mod itself.
- **Hair:** the six settings tried on the live chain (restart, presets, blend) make it no better, a lower `BlendRate` makes it stand out again: left as in 13.185. The loose strands over the face belong to the mesh.
- **The launcher's picture of Mia** is new (trailer, real hair, right eyes).
- **NOT tried:** her eyes on players 3 and 4. READ in a report: the face's `layers`, `eyes_now` (1 = friendly), `eyes_ok`.

## 1 Jan 2027, Claude J: 13.185, the owner's list of 1 Jan: joining without a save, couch, pads, Steam achievements, badges, bodies, hair, Molded hands, title tapes. NOT released, no play session
Two linked copies on one PC, side by side. "SEEN" = there. Read first: `late_join`, `couch`, `controller_keys`, `body_bones`, `hair` in the report.
- **Join a running game without a save** (`CFG.latejoin`, kind 105): New Game on the title while the host is in the story: the host's difficulty, counters and flags, then the jump to the chapter and to the host. SEEN: about 30 s, same step (600), 71 flags, beside the host; a save chapters behind goes the same way. An end mark says the flags are whole (without it 4 of 71 were taken). Scenes are not told while it runs: the newcomer's loading scene had pulled the host 44 m.
- **Couch** (`CFG.couch`): player 1's Continue or Load takes the other copies along; one without that save joins as above after 45 s. SEEN.
- **Keys** (`CFG.padkeys`): hold F, or A on a controller, to help up; LB + LT for 1 s = go to them. The words follow what was used last. SEEN with a simulated pad.
- **RE7's Steam achievements** on the profile (names and pictures) and their number on the card: `steam_trophies.hpp` reads Steam's own files, launcher message 65015. SEEN in the preview.
- **Badges:** Nightmare and Night Terror with a friend (`nma`, `nte`), never earned in a real win. NEVER call `SaveDataManager.isHardModeSubTape`: it takes an item. **21:** the win is told when the opponent loses the last life, not after the scene.
- **Mia and Zoe** (`CFG.fit`), MEASURED: their playable bodies have Ethan's skeleton (shoulder 16.3 cm, a real woman's 12.9). The woman's bones are written before each picture. SEEN before and after.
- **Mia's hair** (`CFG.hair`): `em2070` with the game's own `via.motion.Chain`. It sets itself up only on an object without a Motion, in the order Motion, Chain, asset, enabled. SEEN hanging and running. **Joe's necklace:** hung by `S.strings`. SEEN at rest.
- **Molded in first person** (`few`, `mine`, `S.JAW`): 31 joints are enough, the limit of 60 stands for everybody else. A joint's size is not handed down, so the jaw and teeth are shrunk one by one and the mouth's material is off. The fat one has the plain one's arms in its own view (its neck is one piece with the belly). SEEN: empty hands, block, handgun.
- **Title tapes:** the launcher's cassette in coloured rectangles (`title_tape.hpp`), up to 4. They stayed plain when the file was gone or not painted yet: painted again now, and RE7 waits for them (60 s at most). SEEN from the first picture on. **Not tried with the real launcher**, only with its preview.
- **BioRand lists:** `driverslicense` and `clothes` (shared since 31 Dec) are in `STAY`; not looked up in BioRand itself.
- **Tests:** LABEL fails when it runs beside SAVES (one temp folder): run the launcher's tests one after another.
- **NOT tried:** a real player 3 or 4 joining late, real Steam friends, a real controller, the new bodies in VR, the blade arm and long guns in Molded hands, Mia's hair while running.
- **Waits for the owner:** which of 15 more characters to add and which are to be unlocked; `VR_BIORAND_IDEAS.md`.

## 1 Jan 2027, Claude J: 13.184, the launcher's save windows looked at (delete, 15 saves). NOT released
- Looked at in the design preview (`demo=1`), at 100 and 150 %. "Co-op saves..." there now opens the real windows with made-up saves (`demo_coop_saves`): first time, list, question, full, more ticked than fit. It reads and writes no file and does not ask Steam.
- **SEEN right:** Delete without a selection, the question (No is preselected), 15 of 15 = nothing more copied, 4 ticked with room for 2 = told, and the ticks are still there.
- **Changed:** with a full list the last save was hidden and a scroll bar lay at the bottom; the last line of the first-time text was cut off. The text now gets the height it needs (local co-op's window too, not looked at), the list all 16 rows. Two texts said "delete one in the game": the launcher can do it.
- **NOT tried:** deleting a real save, with Steam (`--delete-save=`), and a real copy. The script did not change, only its build number.

## 1 Jan 2027, Claude J: 13.183, 13.182 tried in two linked copies, one gap closed. NOT released, no play session
- **SEEN: an autosave of one is one of both.** Save of the house, both moved to a new place, the host alone saved (asked by a level object, `em3000_MoveDave_PL`), host's pause menu Retry: both started again at that very place, "story points agree". **Control** with `CFG.saveboth.on = false`: host at 21.6 / 13.5, joiner at 25.0 / 3.0, the fault of the report. The joiner's save 3 s after the host's.
- **Gap, changed:** a second save asked for by the SAME object was "had it" and not made. Kind 104 now says how often that object has saved (`n`, last field; 13.182 does not say it = 1). SEEN: two saves of one object, both made, both games at the second place. By the level files nearly every autosave has an object of its own (ship: `600_Autosave_in_EV_Repeat` repeats).
- **SEEN: the hatch.** Step 300, flags clear, host 13.5 m away, the joiner's 300_JackCutLeg CheckEnemy and 0.1 s later StateEnd: "the other player set the scene off", no order left on the host's Jack, 4 s later the scene in the joiner's game, the host's Jack a picture of it. `LV.rescue` was not needed, so not seen.
- **SEEN: the joiner's hits on Mia.** Host 2000 of 2000, copy 1 of 700: taken over (`mia_up` 1), hits of 150 / 200 / 150 = 2000, 1904, 1776, 1680 in both games. Given by the game's damage call, not with a gun; no phase change was played.
- **SEEN: rank cards** on the title screen, bottom left, two made-up players. Not seen: a card file written by a real launcher.
- **NOT tried:** the parked spare bodies, the wall that waits, down in a scene, arms after the car ride, the launcher's "Delete..." and 15-saves windows (their tests pass; the windows were not opened, Steam's deletion not tried).
- **Trap for the rig:** `OtherRestartControl.requestRestart` belongs to the DLC episodes; in the main story it loads for ever, in both games. Retry there = the pause menu (`retry.sh`).
- **Open, small:** after a chapter jump the joiner's log had "via.GameObject.get_Name ... InvalidOperationException" once a second (something asks an object that is gone); caller not found, may be a test helper. Look for it in real reports.

## 1 Jan 2027, Claude I: 13.182, the owner's report of 1 Jan 00:54 (both on 13.179), deleting co-op saves, rank cards on the title screen. NOT released, NOT RUN IN A GAME
Joiner's clock = host's + 20 s. Tests: `tools/lua_13182.py`, `test_delete_save` (`RE7MP_ONLY_SAVES=1`). `lua_1334.py` is stale (fails on 13.181 too).
- **"Completely behind after a retry", PROVEN:** autosaves are triggers of each game's own player. The host saved twice between the garage and the hall, the joiner not at all: the shared Retry gave 1100 and 800, and the matching left it for 7 min. Now `CFG.saveboth` (kind 104): a save of one makes the other game ask for the same one (`saveFileAutoRequest`, the same two objects), after the story steps and in a quiet moment. And `F.behind_after_retry`: who fell further is pulled up after 5 s.
- **Jack frozen at the hatch, same line for ever, PROVEN:** the joiner's 300_JackCutLeg came as "CheckEnemy", 0.1 s later "StateEnd"; `LV.heard` only knew the second, the host's script ran on and ordered his Jack onto the host, 11 m away. CheckEnemy counts now; `LV.rescue` takes such an order back after 6 s. The line: started again every frame, 14145 told; `V.every_frame`.
- **The joiner's hits on Mia did nothing, PROVEN:** 56 hits, none sent: her copy stood at 1 of 700 (host 2000 of 2000) and a hit is what the copy loses. `P.mia_up` takes over the host's health and maximum after 2 s. Watch for a phase change that goes wrong.
- **The wall with Jack in sight, PROVEN:** the joiner walked backwards past it. `K.seen`: it waits until they look away.
- **Jack 32 s at the corner before he noticed (host 4179 to 4211):** he stands with his side to the corridor and noticed the joiner at 3.4 m. Whether the game alone does the same is NOT KNOWN: left.
- **A nest and a light at 0 / 0 / 0 in the main hall, LIKELY:** our spare bodies (`CFG.spare`) came in there, awake, for up to 12 s. Put 150 m under the floor now. The ball of light in the picture is not explained.
- **Arms and weapon lower after the ride, NOT KNOWN:** the stuck guard switched the controls on in the seat (PROVEN, off now), the camera gets its local place back (a guess). READ: "before the ride" / "after the ride" in the log.
- **Down in a scene:** waits for its end, 20 s at most (`H.down_waits`).
- **Launcher:** "Delete..." in "Co-op saves": asks, keeps a copy in re7mp_deleted_saves, lets Steam delete its own (`--delete-save=`), or the cloud brings it back. Cards: `title_cards.hpp` writes re7mp_cards.json, `CFG.titlecards` draws them bottom left on RE7's title screen. Neither was looked at on a screen; Steam's deletion was not tried.
- **Open from the list:** shadow puzzle doors snap open (both games went SelectSuccess_End -> StateCheck_Open_PauseEnd, no cause), orange box, lock picks, Jack's table, the wall looking broken after a retry, controller for consent and revive, Mia's eyes; the white, too bright cut hand in the owner's first picture.

## 1 Jan 2027, Claude I: 13.181, the launcher: at most 15 saves in the co-op folder. NOT released. Windows NOT looked at
- The owner: "make sure that only 15 saves can be put in the co op saves folder". RE7's Load screen shows `kMaxSlot` = 15 (and the autosave, which does not count). What was open: the FIRST setup copied every ticked save, also ones numbered above 15; the copy one by one looked for a free number but did not count; files put in by hand were handed to Steam.
- Now: `manual_saves`, `room_for_saves`, `saves_past_limit` (`coop_folder.cpp`). More ticked than fit: nothing is copied, the window says how many to untick and comes back with the ticks as they were (`save_window_limited`). The same for local co-op's folders and the strayed saves. A save numbered above 15 gets a free number.
- Files above 15 put in by hand: said once, left alone, not handed to Steam. **Nothing is ever deleted or replaced to make room.** The saves the other player sends were limited already (`pick_slot_ex`).
- Tests: `test_coop_limit` (`RE7MP_ONLY_SAVES=1 re7mp_tests`). Not tried: the windows themselves, with real folders.

## 31 Dec, Claude I: 13.180, a crash of the watch, the green figure for 30 s, Bedroom from its first real session on alpha 113. = v0.13 alpha 114 (the owner said to release it). NOT RUN IN A GAME
Read: the pair of 23:26 (both 13.179, Bedroom to her first punishment; joiner's clock = host + 5 h 0.7 s), the owner's running log and the crash dump of 23:34. Test `tools/lua_13180.py`; `lua_13179_tapes.py` has the lantern and the light box.
- **CRASH, PROVEN:** `setMaterialTexture` on the watch of the other player 0.25 s after the part was put on: access violation there (caught), 6 ms later the picture thread died at re7.exe+0x2FF5413. A part must now be whole for 3 s without a break (`W.settled`), also for the blood pictures. Not the open crash +0x24B17C4.
- **Green figure for 31 s after a load, PROVEN:** the body was begun in the moment the load ended and its mesh never came; a new object with the same files was whole at once. Made again after 2.5, 5 and 10 s (`R.KICK_S`).
- **Lying in the bed counted as a cutscene, PROVEN** (scene c07e19_01, `G.BED`): the lantern was hung up 2.5 min late, the thing in the hand not looked at. Nobody is pulled out of the bed; both in bed = the other one is not drawn (same spot).
- **The bed's pose, READ:** it is a motion tree (0 frames); the plain clip `pl0000_Bed_Loop` of the same list plays (`J.TWIN`). My `layer_check` of 13.178 began the tree again 217 times: a clip that never binds is left alone now.
- **Lantern on the hooks and in the light box:** in and out by their machines (`hookA`, `hookB`, `lightbox`); `guest`: out is only followed for a lantern THEY put there. The light box opens when the tape is cut, not when the knife is put to it.
- **Her door** is each game's own in Bedroom (`CFG.door.HERS`): LIKELY why she stood behind it.
- **CONFIRMED by the session:** 26 changes of Bedroom's things went over, none failed (paintings, clock, plate hand, rack, dial, tape).
- **Not explained:** the shackle that pushes out of bed (nobody was moved by this script; every step of the bed is in `bedroom.lines` now, "my bed: ..."); the lantern's arm pose (sent 120 times with set 410, never played: `game_motion.set_seen`); the last scene: the joiner was executed in c07e16_00 while the host was put back to bed, each game decides by its own check.
- **No evidence yet, the session ended before them:** fork cabinet, corkscrew, snake statuette, solid fuel, stove, second shadow.

## 31 Dec, Claude I: 13.179, the whole bug list (seven subagents, every diff read and merged by the lead) and the owner's answers to 13.178. = v0.13 alpha 113 (the owner said to release it). No play session yet
SEEN = seen in two linked copies this night. PROVEN is a cause, never a fix. Everything else is only simulated. Tests `tools/lua_13179_*.py` (body, car, ask, rooms, ch12, ch34, ch56, tapes, dlc). Details stand at each place in `re7mp.lua` (search 13.179).
- **Found on the way, SEEN, in every release since alpha 86 (13.106):** a partner who plays a character this game cannot load (Zoe without Banned Footage) was taken down and made again every 15 s, about 7 s of it nobody or the green figure. `CFG.who.STANDS`.
- **Garage car, SEEN:** "X starts the car. Get in too?"; no answer = on foot; yes = a seat beside the driver (`CFG.carride`); out by Space or B, out by itself when Jack pulls the driver out. Not seen: hijack, wreck, a Retry while seated, the joiner driving. The rider first looks where they looked before (one `warp` with a turn does not move the view).
- **Quit and load, SEEN:** `CFG.leave`, kind 101. Quit: asked, no answer = plays on, yes = title. Load: the main story's pause menu has NO Load (steps 0 8 2 3 4 1 7), so a yes goes to the title and opens the main menu's own Load list. Not seen: leaving to the desktop, 3 or 4 players.
- **Random teleport, SEEN gone** after a Retry from the real pause menu ("both games started again from the same checkpoint") and for a signal gone for 1 s.
- **"Not responding", stairs, crouch, SEEN:** the text only for the one who presses; with the fuse the stairs come down for both; crouched feet on the floor.
- **Stop video, SEEN** for the tape started from the guest house: both back at the television. From a MAIN HOUSE save the game's own Stop did nothing in the copies: it asks for `Chapter3_THTV`, which is not in its table of 35 jumps. Is it so for everybody? A real session must show it.
- **Jack in the hallway, SEEN fixed:** set off by the joiner he runs from the step Move, comes out at the corner and walks on (`GS.corner`).
- **The joiner's rooms (`CFG.rooms.story`) are OFF:** SEEN that an active room does not hold the Molded, and that it is not needed: the joiner's game takes it over at once (`CFG.spawns`, two of them fought the joiner with the host 60 m away).
- **Chapters 1 and 2:** table animation, the scripts pulled back by `GS.branch_follow`, straight to the axe (`H.kill_jump`, a guess; off: `CFG.house.THROW.no_jump = true`), the game over's blur, fridge.
- **Chapters 3 and 4:** enemies that notice somebody at 0,0,0 (`A.unplaced`), birthday room's item box after a Retry (`X.book`, word "x|"), flags that came on while the host's list was under way (`FG.snap_end`).
- **Chapters 5 and 6:** the ship's lift (five faults, three PROVEN; `X.ride`), Eveline behind triggers (`GS.trig_look`, `trig_run`), Mia in the visions, her saw, the Albert-01 picked up by both (`V.albert_*`).
- **Bedroom:** 26 machines on the things follow each other (`CFG.bedroom.M`, word "m|thing|phase" in kind 80); eating and the straps are each player's own. **Daughters:** the end is each game's own (endless loading, LIKELY), Jack and Marguerite in scenes, lighter. **Nightmare:** scrap is no longer taken away at once.
- **DLCs, local co-op, VR:** Not a Hero's trams share their place (`CFG.tram`), Joe's gauntlets one each, splitscreen answers only with one's own buttons, "engine memory" in the log every 5 min for the open crash.
- **Bedroom, SEEN:** all 26 machines found in both games, 15 of 16 changes made in one were made in the other at once, both ways; the bed waits while the other player lies in it. The steps were set by script, not played by hand; her visits and the end were not seen.
- **Ship's lift, half SEEN:** the spot in the cage is within 10 cm of its floor for all five buttons. The ride itself (power on) was not seen.
- **Slip:** f941f87 on alpha had conflict marks and did not compile, put right in 90bb3ce minutes later. Use a gate before each push: no conflict marks, `lua_defaults`, `find_lost_*`, the tests.
- **Try next:** a birthday room with full bags, a ride in the ship's lift, a second Molded while one holds the joiner, the trams, slanted walk by eye, Bedroom played to its end.
- **Open:** Mia's and Zoe's posture, bed animations, hand machinery at the 21 table, crash +0x24B17C4, turning the rider's view, a lamp for the lighter.

## 31 Dec, Claude I: 13.178, the bug list's section General (four subagents, diffs read and merged by the lead). In v0.13 alpha 113. NOT RUN IN A GAME
Tests `tools/lua_13178_scenes.py`, `_doors.py`, `_anims.py`, `_enemies.py`. Details and what is a guess stand at each place in `re7mp.lua` (search 13.178). PROVEN is a cause, never a fix.
- **Scenes and loads.** Random teleport: 8 joiner moves were the load check's "load catch-up", 3 PROVEN after a shared Retry; not after a restart or load of both now (`CFG.loadcheck.no_move`), a line with F4 instead. My Retry no longer comes back as "Continue". Hint text and the title's menu are no open menu; a scene waits up to 12 s for my menu (`story.menu_tick`). Stopping a tape stops both (`tapejoin.on_stop`, kind 30 "stop"). A skip ends the spoken lines. All moves are logged (`teleport.moves`, `jumps`).
- **Doors, items, texts.** Key doors: old unlocks after a load are asked about first (kind 13 "ask"); the owner's case is NOT PROVEN. "Locked from the other side" and "not responding" (stairs button without fuse, `P.NO_POWER`) only for the one who presses. Remote bomb beeps. Crates and lockpick boxes were SEEN working on 29 and 30 Dec, unchanged.
- **The other player's body.** Old crouch clip at interactions, watch lifted once, crouched legs by the game's clips so the arms are free, slanted walk (`CFG.gmot.DIAG.on`), softer changes, kill voice. T-pose at the switch: a guess (`layer_check`). Mia's and Zoe's posture: OPEN, only measured (`posture`).
- **Enemies and props.** One Molded hold at a time (`A.rg.no_hold`), the partner can shoot the holder dead (`last_blow`); a living crawler no longer loses its head for the joiner (PROVEN, 9 of 36 messages); 1 health ended at once; standing dead copies fall; props that fall through the floor are not told on.
- **Try first, in two copies:** crouching in every direction with something in the hand; stairs button before AND after the fuse (stairs must come down for both); second Molded while the joiner is held, then the host shot free; tape stop; shared Retry with the joiner 5 to 10 m away; a scorpion door after loading an older save.
- **Read next time:** `load_check` tp_not_needed, `doors.counts` old_world / by_itself / no_answer, `game_motion.counts` layer_lost / diag_* / own_low, `real_grabs.counts` strike_hooks (3) / one_at_a_time / shot_free, `limb_sync` head_not_told, `last_point`.
- **Questions to the owner, open:** both load the same save: is the F4 line enough; phone calls at full volume anywhere; autosave of one also saves the other; ask the other on a manual Load; what "end sync" means; car consent (yes = the real ride, softlock risk); may the host keep the joiner's rooms loaded in the story (LIKELY the root of vanishing Molded, costs frame rate); a screenshot of Mia's and Zoe's posture.

## 31 Dec, Claude H: 13.177, 21: the saw's noise after a reset. In v0.13 alpha 113. NOT RUN IN A GAME
- **"the saw noise is still going for both people when the table reset"** (alpha 109, game 3 to 4). READ: the motor loops until it is told to stop, which the game does in `CardGameObjectSawMachine.endGame` or `setSawRotateStop`; `V.next_game` only put the arm back and hid the machine. `V.saw_quiet`: `endGame` at 0, 1, 3 and 6 s after the next trap is laid (the scene that takes a man holds the saw at first), then `stopAll` on the sounds of saw and counter, before the machine is switched off at 8 s. Test `tools/lua_13177.py`.
- The match of 109 went once round all three traps and into game 4, 8 verdicts the same in both.
- **Read next time:** "the saw is off, its sounds stopped", `counts.saw_quiet`.

## 31 Dec, Claude H: 13.176, 21: the saw's counter. = v0.13 alpha 112. NOT RUN IN A GAME
- **"saw counter didnt spawn in for me"** (the joiner, alpha 109; the host had it). READ: `CardGameObjectSawMachine.doLateUpdate` carries the counter along only when its field `sawGauge` holds it. SEEN in the log: "sawGauge shown" before "sawMachine shown", in the order of `pairs()`, another one in each game. LIKELY the counter woke before the saw and was never tied to it; its state at the table was not recorded. Now: the saw first, the link looked at every half second and made when missing, its mesh switched on when off. Test `tools/lua_13176.py`.
- The match of 109 went through all three traps in the default order (fingers, electricity, saw), 6 rounds with the same verdict in both, 1 : 1.
- **Read next time:** `real_21.saw_counter` (from_the_saw_m: some 0.x m is right, several m is wrong), `counts.counter_linked`, `counter_mesh_on`.

## 31 Dec, Claude H: 13.175, 21: trump cards that do not arrive, the opponent's character. = v0.13 alpha 111. NOT RUN IN A GAME
From the joiner's running match on alpha 109 (06:50 to 06:57). Test `tools/lua_13175.py`.
- **CONFIRMED on 109:** two whole rounds with many trump cards, `same_verdicts` 2, a cut finger and a game won, on to game 2 (electricity), 10 shuffles in step; no freeze.
- **The opponent's character never sat down** PROVEN, my fault in 13.171: `CFG.body.shared_joints` answers with two numbers and `tonumber` took the second for a base ("bad argument #1 to 'tonumber'"). Twice, then the files counted as bad. The test's stand-in answered with one; now with two, and the old code fails it.
- **"trump cards show but dont appear in dabombs inventory"** (the host). READ: the game puts a dealt card into the player's inventory only when a slot is free, else it is dealt to the eye and thrown away; a second card that comes while one waits (an explanation is open) takes its place. LIKELY the first, his file is missing. `V.follow_cards`: a card that did not arrive is kept (8 at the most) and given again when a slot is free; it is said on the screen.
- **Read next time, in the HOST's file:** `real_21.free_slots`, `cards_waiting`, `counts.cards_in` / `cards_lost`, the lines "did not arrive (t.., free slots n)". Free slots above 0 there = another cause.

## 31 Dec, Claude H: 13.174, the other player's Retry while I am in a menu. In v0.13 alpha 110. NOT RUN IN A GAME
- **"when dabomb retries while im in the banned footage menu then it will put me into an infinite loading scene"** PROVEN (joiner's log, alpha 108): table left at 06:45:28, the friend's Retry at 06:45:35.7, `requestRestart` called in the menu, "a load has lasted 40 s (held by IsSceneLoading)". The shared retry never asked whether there is a game to restart. `R.no_game()`: title, or no player object for 3 s (looked again, so a scene without a player for a moment still restarts). For Retry, the story's Retry and Continue, also when the message was kept over a load. Test `tools/lua_13174.py`.
- **Read next time:** health retry `in_no_game`, "I am in no game just now".

## 31 Dec, Claude H: 13.173, 21: no scene of the other table. In v0.13 alpha 110. NOT RUN IN A GAME
- **"I lost and didnt get shocked, it got rejected because of positional cutscenes not syncing"** (still on alpha 108, 06:42): NOT the scenes. PROVEN: "a stay outside my turn (over to move): stopped, not told" at 1237.1, after I d, he d, I t15 s, he t12 x4 t51 t12 s. The fault of 13.167 that 13.169 (alpha 109) takes away: the owner was asked once more, the stay was stopped, so there was no verdict and no shock; the host's table went on to game 3 alone. The line "a positional scene each game starts by itself" is no refusal: each table plays its own.
- Found beside it: `c07e25_01` of the other table waited to be played here (05:48). At the table no scene of the other game is taken any more (`CFG.story.receive`).

## 31 Dec, Claude H: 13.172, 21: the deck is shuffled before every hit. In v0.13 alpha 109. NOT RUN IN A GAME
The owner: "before someone hits it should shuffle the deck so that removes arent just an inconvenience". READ: `takeCard` takes the last card of the stock, and a card put back was sorted in where it came from, so it was often drawn again. `V.mix()` right before a hit of mine or theirs: the numbers left, sorted, then shuffled by seed, round and number of moves, so both games get the same order without a message. Trump cards that ask for a number are not touched. Test `tools/lua_13172.py`. **Read next time:** `counts.shuffles` (the same in both files), the hands after a Remove or Return.

## 31 Dec, Claude H: 13.171, 21: a retry is a new match, the other player's character sits opposite. In v0.13 alpha 109. NOT RUN IN A GAME
Script test `tools/lua_13171.py`. From the joiner's running game on alpha 108 (06:27 to 06:34).
- **"when we retry it doesnt restart the match correctly"** PROVEN: both games restarted (06:32:17, the shared Retry), the cards were dealt 10 s later and nothing followed; "at the table" never came again. The retry makes the level anew, the script held the old machines (a dead one answers "?" and throws nothing), and the old match and deck went on. `V.again()`: when both games restart, or when the table's object is gone: machines looked for again, 0 : 0, game 1, a new deck from the host; the deck of before is refused (`last_seed`).
- **"replace the opponent with the other player model of that players choice"** `CFG.foe21`. READ: em9800.mesh has 152 of 152 joints of the players' skeleton. The character the other player is shown as everywhere else hangs on the man's joints (as `CFG.myself` does on mine); only his meshes are off. Without a choice of theirs that is Clancy, whom both play in this tape. Only in the versus game. Not shown on it: cut fingers, moving eyes and mouth.
- **Read next time:** `real_21.opponent` (why, joints, counts, left_out), "opponent: ... sits there now", "a new match: ...", `counts.restarts`.

## 31 Dec, Claude H: 13.170, 21: the verdict is the end of a round. In v0.13 alpha 109. NOT RUN IN A GAME
The owner: "when the verdict is drawn and either one person is hurt or left to a draw is the end of a round". From the game's `setResult` on the watcher keeps off, the punishment runs, the next round begins with the next deal when both are there (as since 13.167). New: each table tells its last verdict (`1001:h`, `j` or `d`) in the round's message, and the two are compared. When they differ it stands on the screen and in `real_21.lines` ("THE VERDICTS DIFFER"); nothing is changed at the table, whose wounds are then not the same. Test: end of `tools/lua_13167.py`.
- **Read next time:** `counts.same_verdicts`, `counts.other_verdicts`, `verdict`.

## 31 Dec, Claude H: 13.169, 21: the round is over when the game says so. In v0.13 alpha 109. NOT RUN IN A GAME
From the first match on alpha 108, 31 Dec 06:25, files of BOTH. Test: the replay in `tools/lua_13167.py`.
- **CONFIRMED by these files:** all 11 moves and both hands were the same in both games, no trump card played twice, no flag crossed over (13.167 and 13.168 work); both began the round together.
- **"dabomb said ill stay and it says im waiting on him and its frozen for him"** PROVEN, a fault of 13.167: `V.whose()` said "over" after two stays. He stayed, the owner played t12 t51 t12 and stayed, and the game asked him once more: his buttons were stopped as "not my turn", and the owner's watcher sent that table on to the result alone (168.0), which then waited at round 1002 for a table that stood at 1001. Also seen on 105: after a trump card the other man is asked again.
- Now the turn simply goes back and forth; "over" is a hint for the words on the screen and ends or stops nothing.

## 31 Dec, Claude H: 13.168, 21: draws and stays crossed over as story flags. = v0.13 alpha 108 (alpha 107 does NOT have it). NOT RUN IN A GAME
Script test `tools/lua_13168.py`. From the joiner's running game (alpha 105, 31 Dec 05:44 to 05:53).
- **"the other player makes decisions for the other one"** PROVEN: the table's buttons are flags of the story's hub, and `CFG.sflags` shared them: `CMD_NoTakeCard` switched on at 05:52:44.856, in the same moment "I: s" out of turn (477.4); `CMD_TakeCard` at 05:47:34, 05:48:06, 05:48:54, 05:53:16; `PL_IsFirst` (who begins) 05:53:03; `IsElectricBetGame` (the trap) 05:47:34. In chapter 30 and while the versus table is on, no flag is told, taken or switched (`FG.own_table`); `CMD_*` and `PL_IsFirst` are never taken anywhere, for an older build that still tells them.
- **The last guard:** a draw or a stay outside my turn is stopped before it happens and not told (`real_21.counts.not_my_turn`).
- Not touched: the saved timelines (`vfx_light_on_pl` and the like) are still told at the table; seen only as "played here too, not set again".
- 34 older script tests fail or stop, each with the same count as before this change.
- **Read next time:** "at the 21 table: no flags are shared" in the log, `counts.not_my_turn`, `counts.put_right`, both files.

## 31 Dec, Claude H: 13.167, 21 Versus: whose turn it is, trump cards played twice. = v0.13 alpha 107. NOT RUN IN A GAME
Script test `tools/lua_13167.py`. From the joiner's running game (alpha 105, 31 Dec 05:36 to 05:40: debug.json and REFramework's previous log); the host's file of that session was not there.
- **Trump cards played a second time** PROVEN: the item-use sync (`CFG.iuse`) took "CardItems_ItemSelectReaction" for a thing an item is used on ("stay -> BetUp_2p ... for the other player's sake", 05:38:03, :10, :28) and played the card out of the OTHER player's own hand as well. What follows from it: a Draw card's number is gone before its owner's draw (the owner: "pulled for the other player and then didnt pull their actual cards"); the copy was told back as a card of theirs (302.5 "he: t12", "I: t12", again at 309.2); at its end the cards' machine opens that player's turn. **It also explains the 2.0 s between the four cards of 02:43: that is `CFG.iuse.GAP_S`.** Now never told, never taken; a card that goes off outside my turn is not told as mine (`not_mine`).
- **Whose turn it is** (the owner: "add a watcher and decider for the beginning of the new round"). DECIDER: after each deal both tables stop until both stand at the same one (`v|r|...`), the host's word says who begins. WATCHER: `V.whose()` works out from who began and the moves who is to move; when the table asks the wrong one, both or nobody, it is put right by the machines' own steps, 12 times a round at the most, never between the result and the next deal. The turn stands at the top of the picture.
- **NOT KNOWN:** why the host was at deal 4 while the joiner stood at deal 3 (its file is missing); LIKELY the turns opened by the copies. Different punishments in the two games are not compared.
- **A contradiction left:** in the level's file (pak 530610, 1911) his cards have `Type=2` like mine, in the running game they counted as his. The two-copy test of 13.156 saw the right side.
- Both need this build; with an older one the round does not wait.
- **Read next time:** `real_21.lines` ("round 1003: both", "the round waits", "WATCHER: ..."), `counts.put_right`, `counts.not_mine`, `whose_turn` in BOTH files.

## 31 Dec, Claude H: 13.166, the other Mia's watch in the ship's tape, my own character in Mia's parts. In v0.13 alpha 106. NOT RUN IN A GAME
Script test `tools/lua_13166.py`.
- **"Mia should have her watch in her VHS with the tracking number"** (the owner: the ship's tape, the OTHER player's Mia, their own number). READ: Pl2000 wears `pl2023`, the same watch and screen material as Ethan's `pl0023`. Without the model pack her body had none (parts called "codex" are left out); with it the screen shows one picture for the whole game, so MY number. Now the one who plays her tells `_DispRadarDist` and the tracker's four panels (`wr|...` on kind 63; "?" while the game shows random numbers), and the other game shows them on a second display, as with Ethan's health since 13.50. The number is told twice a second.
- **"custom character models for vr dont load in first person on any of mias models or parts off the story"** READ: `S.want` said "not Ethan right now" for everybody else, a caution of 13.997. Mia (ship, tapes, opening) and Clancy's tape in the main story are in now, flat screen and headset. The DLC episodes are as before.
- **Read next time:** `ethan_watch.tracker` (told, heard, on_her_arm), `ethan_watch.log` ("Mia's, with the tracker"), `my_own_body.why` / `shown` / `in_a_headset` during Mia's parts.
- **NOT KNOWN:** how a big character (Jack) sits on Mia's smaller skeleton; whether the watch lies right on her arm without the pack.

## 31 Dec, Claude H: 13.165, what was new on the bug list: Main House, Old House, Testing Area, General. In v0.13 alpha 106. NOT RUN IN A GAME
Script test `tools/lua_13165.py`. Read in the level files, re7.exe and the reports of 30 and 31 Dec.
- **"Flames on cabinets and doors don't sync"** PROVEN: the patches of insects go in both games (31 Dec: 10 told, 10 cut), their fire was never told (`CFG.burn.bodies` has Molded, small insects, Marguerite). Doors and cabinets have a fire of their own (`epve_partsdamage_fire_em5540` / `_em5552`), switched on by the same `onSlipFireStart`. Told by place on kind 53 (`f1`, `f0`; older builds ignore them), lit by `CFG.burn.light`. Which patch the flames sit on in the other game is NOT KNOWN.
- **"D-series head syncs but shouldn't grab for both players"** READ (scene 5504): the box opens on the stand-in, then a second machine (`Fsm_InteractGet`) runs `InteractStart` on the head, and that knows only its own game's player. That object is stopped for the one who did not press (`Z.box_stop`); it runs again after 60 s when nobody took the head and somebody stands at it. The arm is as it was: both take it (the owner's wish of 12.154).
- **"Picking up clock pendulum needs to be synced"**: `PendulumClock` was each player's own. One for both now, with a row in `CFG.sharedkey` (kept over a load). Its use was shared already (30 Dec, both files).
- **"Teleport force on the snake key"**: in the last report both stood beside it and the force worked. FOUND by reading: the height was not looked at, so somebody in the hall above the basement counted as "at it". Fixed for all presses both do. NOT PROVEN that this was the case the owner means.
- **"Invisible molded dead at 1HP"**: SEEN in the host's recording of 30 Dec 23:48: `Em4000_c3c91c58477d` walked about for 21 s with a fraction of one health. `CFG.last_point`: the host ends a Molded that stands with 1.5 health or less for 1.5 s through the game's own damage (not in a grab, a scene, a load). LIKELY the owner's case; no report has both halves of it.
- **"Mia should have her watch in her VHS with the tracking number"** not done here, see 13.166. READ: the game gives her the watch (`Pl2000GenomeCodex`) in the opening and in the ship's tape (FF050, the only one with the tracker); no such object was found for the Old House tape. No report of either tape since 13.x has the watch in it. ASK which tape, and whether it is one's own arm or the other player's. Known: the other player's Mia has the watch only with the model pack, and its screen shows MY number (one picture for the whole game).
- **Read next time:** `door_insects.counts` (fires_told, fires_lit), `zoe_items` (`head_box`, counts box_stopped / box_again), `last_point.lines`, "my player is taken there" for the snake key.

## 31 Dec, Claude H: 13.164, VR: the hand's menu with A and B, where they are, gun and watch over the hands; the crash's memory. In v0.13 alpha 106. NOT RUN IN A GAME
Script test `tools/lua_13164.py`. From the owner's report of 31 Dec 04:12 (joiner in VR, both games on 13.162, the crash is the joiner's).
- **THE CRASH, cause NOT found:** `re7.exe+0x24B17C4`, reads 0x14 of a null, the one open since 30 Dec. READ: the engine's small-block allocator wants a new page for 176 bytes, gets none, uses the answer. A worker thread copying a short list; nothing of ours is on the stack, nothing of ours in the log's last seconds stands out. A heap that is full, or broken earlier. New in the report: `engine_memory` (first, last, highest and size of each engine heap, every 10 s): one that climbs to its size = full. 13.162 still wrote subtitles beside the game's drawing (fixed in 13.163): POSSIBLE, not shown.
- **"teleport / show other player don't work" in VR** PROVEN: the hand's menu was opened 8 times, the left trigger never came (calls_done 0, finder "Not used yet"); F4 on the keyboard worked. Why it does not come is not known (`menu_inputs` counts what comes). Now with the hand up and grip: right hand A = go to them (and the answer is said), B = where they are, in words every 3 s (the marker is drawn, so never seen there). The game does not get A and B meanwhile (`V.keep_buttons`). F2's question: hold A / B in a headset.
- **"pistol and watch stand out" over custom models** READ: both are in the first-person layer (IgnoreDepth), many characters are not. For those, and for all in a headset, hands, gun, watch are drawn by distance now (`S.layer`). On a flat screen a gun held into a wall goes into it with those characters.
- **Confirmed by this report, from alpha 105:** the own body in VR sits on the hands (5477 looks, 0 cm off, no copying); once a turn (161064 of 322098); crumbs (motion bank over 8 ms: 4, was 5230); boss words 10; a VR player's heal splashed for the host (3 played).
- **What was left of the hitches:** the once-a-second walk over the level (over 8 ms in 1909 of 2117 s). With a headset it is spread over pictures (`enemy.walk`).
- **Read next time:** `engine_memory`, `vr_addon.menu_inputs`, `counts.calls_done`, `my_own_body.taken_from_the_first_person_layer`, `enemy_walk`, `perf.frames_over`.

## 31 Dec, Claude H: 13.163, VR subtitles, 21's trump cards and its table with VR controllers. In v0.13 alpha 106. NOT RUN IN A GAME
Script tests `tools/lua_13163.py`, `tools/lua_1360_vr.py` (its words' part is new). From the owner's running game (still 13.160: debug.json and REFramework's log at 03:30, no report file).
- **"the vr subtitles dont disappear and they overlap"** PROVEN: 57 lines shown, 55 taken down, 2 errors; `app.MessageLabelGUI.endedDisp` threw a null at 03:11:04. The line was forgotten before it was taken down, so it stood for good and the next lay over it. And all of it was called in the frame callback, beside the game's drawing (as 13.160's crash): LIKELY why it threw. Now in the game's own turn, found by its text in the panel that is there, taken down by the call AND by hand, checked, tried again; nothing new while an old one stands; ours waits for the game's own speech and gives way to it; parts of 90 letters. **Alpha 105 has the fault still, and says more lines (boss, questions).**
- **21, trump cards that go by themselves:** READ in the machines of re_dlc_stm_530610.pak (10793 `CardItems_Action`, 3644 `PLDrawPhase_Test`): the end of a trump card sets my turn's machine to `Select`, wherever it stands. A card that begins as I stay opens my turn again in his. Now `CardGameUseItem.start` (Type 2) is skipped when my turn is over or his move is waited for; the card stays in the hand. The rhythm of exactly 2.0 s is NOT explained.
- **21 with VR controllers:** taking a card and staying are `via.fsm.gamepad.ConditionPadRRightTrigger` / `RLeftTrigger`: the engine's own pad, which REFramework's buttons (put on `app.Pad`) do not reach (that they do not is read, not seen). `CFG.table21vr`: the right hand's A -> `BanTakeCardCheck`, B -> `NoDraw`, in versus and in the tape. Trump cards open with the menu's own button (left hand B by REFramework's mapping): not checked.
- **Reading the 21 pak:** its 445 machines are small (35 MB for all small entries, 1.5 s); fsm.py shows them when they are put into `fsm.D`.
- **Read next time:** `vr_addon.words` (shown against ended, stuck, again, gave_way, still_to_take_down), `real_21.counts.kept_back`, `real_21.lines`, `table_21_vr`.

## 31 Dec, Claude H: 13.162 = v0.13 alpha 105, with 13.161 (the owner said to release it and playtests it): first person models and frame cost in VR. NOT RUN IN A GAME
Script test `tools/lua_13162.py`. From the same report (31 Dec 02:43, joiner in VR through OpenXR).
- **First person models in VR:** `CFG.myself` brought Ethan back for a headset ("why": "a headset"), only because nobody had tried it. On now. REFramework puts my player's arms on the controllers just before the picture; whether the body that hangs on his joints is worked out before or after that is not known, so it is measured after PrepareRendering (`S.vr`): over 0.6 cm = its arm joints are written over from mine, still over 4 cm = Ethan again, and said.
- **Once a turn in VR** PROVEN: 859275 frame callbacks against 407556 game turns, all work done for each. `CFG.turn`: with a headset the script works once a turn, only the drawing is done for every picture.
- **Crash crumbs** went through `json.dump_file` (2.73 ms to open a file, measured in 13.996; 0.03 to write into an open one), several a second, 374 places. Now `FILES.bwrite`, kept open. LIKELY the cause of the 15893 pictures over 8 ms (5230 in "my model: motion bank", which mostly writes crumbs), not measured: `perf.parts` has "crash crumbs" now.
- **Read next time:** `my_own_body.in_a_headset` (hands_off_cm, arms_put_by_hand, given_up), `once_a_turn`, `perf.frames_over` and `perf.parts` ("crash crumbs", over_8ms of the motion bank) against the numbers above.
- **NOT done:** the 21 table's own controls in VR; the game's own picture cost in a headset.

## 31 Dec, Claude H: 13.161, garage, 21 and VR from the owner's report of 02:43 (joiner, both on 13.160, the joiner in VR). In v0.13 alpha 105. NOT RUN IN A GAME
Script test `tools/lua_13161.py`; the first check fails on 13.160 (the car stays at 0.00 m).
- **"the car state is synced fine but the position is not"** PROVEN, a fault of 13.159: the new shove was kept in `S.push`, the name of the function that stores the other car's places. 5611 places heard, none stored, no "the puppet starts ... m" line, 4.09 m apart at the crash. The same for the host's Jack while the joiner drives. Now `S.shove`.
- **"it forced me in the car", "couldn't get out", "borked my camera"** PROVEN: the stand-in was dead from 5077.2 (its GameObject threw 4 times a second to the end), but the check after a load asks its Transform, which still answers. READ in re7.exe (`GameEventAction.updateTarget`): a dead target = the player is taken. `A.there()` asks the object before every pointing and in `A.keep`. This can have been behind other "I was forced" reports late in an evening. What takes it down is NOT known (the car stopped answering in the same second). Net: my player in the car's scene while they drive is put out (`S.put_out`, step `PlayerGetOut`).
- **"jack froze"** the chain is PROVEN from the joiner's file, his standing still is inferred: joiner in and out again (5043 to 5049), ride over as "left" (5062), the host's car stayed in `WaitEnemyGetPlayerOut` (no way out of it, fsm 4726), the host's game claimed it with nobody inside (5073), Jack's time limit sent him to a car that was never free (5146). `S.free_car` (`ActivateGetInto`), no claim for an empty car, a car object that is gone is replaced in the middle of a claim (`S.lost_car`), out by oneself ends the ride after 3 s, a new get-in is heard at once.
- **Shutter** PROVEN by the code: `app.Shutter` lets it down again in `GimmickOpen` while my own player does not push. `GimmickOpen_End` now (`H.shutter_open`), unless the cop's scene has begun.
- **21, pushed out of the seat** PROVEN: `unstick` ended the sitting every 120 s (371.7, 493.1 ... 1342.9; "stood up" 0.2 s after each). Not at the table any more. **Random trump cards:** he is given none now (`addBankerHandItem`). But at 1214.5 to 1220.7 four of the JOINER's cards went off 2.0 s apart right after their stay, and the other game plays them at its next turn: OPEN, each card now tells where the table stood (`real_21.lines`, "my card [pl .. ts ..]"). **Hand machinery disappears:** no cause found; may be the standing up; showing and hiding is told now.
- **Questions with A / B** (`CFG.ask`, held 0.6 s; a tap is the game's "use"): tapes, Lucas's TV, skipping films and scenes; in VR the right hand's A / B.
- **VR:** every question is said once as a subtitle, the boss's health in words every 10 % (`V.boss_words`); the small bars can not be shown there. A VR player's heal splashes on their word (a GUESS). Not done: first person models, performance, the 21 table's own controls.
- **Read next time:** `garage_car` ("the puppet starts", "are ... m apart", "freed", "put_out"), `player_anchor.counts.died`, "the garage shutter: it stands open", `unstick.counts.at_the_table`, `real_21.lines`, `questions`, `heal_splash.counts.vr` of the one who watches.

## 31 Dec, Claude H: 13.160, the crash at the title with a headset. In v0.13 alpha 104 with 13.159. NOT RUN IN A GAME
- **"game crashed when I loaded up vr"** (31 Dec 00:46, build 13.158, a headset through Virtual Desktop, 36 s after the start, title menu). PROVEN: `CFG.versus` wrote "VERSUS MODE" into the title's list in `re.on_pre_gui_draw_element`, that is on the game's own drawing job, on every picture. `via.gui.Text.set_Message` threw there (the old string was gone already), 70 ms later c0000005 at `re7.exe+0x2D2BDDA`, in the sorting of what is to be drawn. Now written after `app.TitleSubMenu.updateStepMain` and only when it is not there. Test `tools/lua_13160_vr_menu.py`.
- **Never write to a GUI object in a draw callback.** It was the only `on_pre_gui_draw_element` of the script.
- Perhaps the same: the rig's crashes at the title (`+0x2F38911`, called from `0x2D3A234`, the same drawing function) and 13.105's on the way into Not a Hero. Not proven: their logs have no failed `set_Message`.
- **Look at in the game:** the line is there at once, also right after scrolling (a flash of an empty line is possible).

## 31 Dec, Claude H: 13.159, the bug list, chapters 1 to 4 (four subagents, one per chapter; reviewed and merged). = v0.13 alpha 104 (the owner said to release it and tests it themself). NOT RUN IN A GAME
Evidence: the 27 to 30 Dec reports, the level files, re7.exe. What is PROVEN is a cause, never a fix. Script tests `tools/lua_13159_ch1.py` to `ch4.py`. Details, and what is a guess, stand at each place in `re7mp.lua` (search 13.159). New message kind: 102 (hatch).
- **Chapter 1.** Changed: Mia's first leg told (`npcwalk` Walk11; joiner's Mia 14 s late, PROVEN); bubbles (`H.foam`) and dark stairs (row `600_UnderGroundLight_OFF`); the cupboard's chain falls with the cut (`I.cut_wait`, PROVEN); knocking that began unseen; slowed run shown as a walk; licence shared (the owner: one). Only logged: the blur after the stair throw (`H.lens_look`), Pete's jumps (`H.pete_jump`; the owner never saw it).
- **Chapter 2.** Changed: Eveline gone for both (row); Jack at the corner and `500_JackMansionAIOff` (`GS.VIA_STEP`, `GS.begin_if`); his table and wall set off by the joiner (`CFG.jbreak`, the host's own script); the hatch (`CFG.hatch`); a standing car is solid for the watcher (`S.solid`); scissors that can hurt the joiner looked for again (`J.scissors_hurt`, cause not proven).
- **Chapter 2, the owner's answers of 31 Dec:** dog heads one for both (`CFG.crest`, `CFG.sharedkey`; kind 102 "d|"); the shutter opens without a forced press (`H.shutter_tick`; `c03e02_10` is "own" now). The cop scene `c03e02_00` is STILL shared: READ in the level, it puts Jack in place and gives him the fight, and it shuts the shutter, so who is not brought in has no fight or stands outside; the wall's blow for the joiner (`K.knock_go`, kind 102 "w|"; given back after 8 s at the most); a friend's car hurts by speed (60 to 350) and pushes where rays find room (`S.push_tick`). NOT RUN.
- **Chapter 3.** Changed: door insects patch by patch (`CFG.doorbugs`; `getHealthInfo()` returns a copy, writing to it is lost); insects beside the joiner kept awake (`S.near.keep`, hook on `requestOperation`); Marguerite's senses in the old house too (`A.ff.stalks`). For all chapters: one refused scene no longer switches FORCE off (`em_refused`, four in a row do). Tape step 230 stays as it is (the owner). Ignoring Mia at the gate counts for both (`CFG.story.MIA`, event "miagate"; the owner's decision): a scene that has begun wins.
- **Chapter 4.** Changed: the birthday song for both (row `_BDsongBGM_ON`); brought to the cake from afar (`far_from_cake`); winding key gone as its move ends; a press from before a load no longer counts (`X.apply_one`); each game asks its own bag at the trap room's door (`GS.OWN`). **The other player's bag goes into the item box** as one goes into Ethan's birthday room with an empty one (`CFG.ibox.room`, kind 37 "e|"): a force the owner asked for. **Not tried; to check:** bag and both boxes before and after, a gun in the hand, a retry in the room. LOSER stays: the second player turns the key.
- **Look here first after a crash or an oddity:** `CFG.jbreak`, `CFG.hatch`, `CFG.ibox.room`, `S.near.keep`, `I.cut_wait`.
- **Open:** flames on door insects; the blur; the same `getHealthInfo` fault in "the axe kill" (`hi:call("set_health", 1.0)`) and in the last fallback of `HIT.apply`; `N.force` sets Mia's steps by the short names (13.51: probably does nothing).
- **CFG.rooms was not widened** to the story: in the 30 Dec log every insect was put to sleep by a zone, none fell.

## 31 Dec, Claude H: 13.158, Nightmare for two (a report of both players on alpha 102). = v0.13 alpha 103 (the owner said to release it, for a playtester). NOT RUN IN A GAME
The owner was playing, so nothing was started here: script test `tools/lua_13158_nightmare_pair.py` only. The causes are from both players' recordings and logs; the numbers are in the comments at each place.
- **The joiner's rooms stay on in the host's game** (`CFG.rooms`, message 78 "r|id.id"; report: `rooms`). READ in re7.exe: `app.EnvCullingController` switches off the folders, the floor and the doors of every room its own player does not touch. PROVEN: 14 drops from -5 to as low as -14 in 7 minutes, beside the joiner. Nightmare only. If it works, the same cause is behind the Molded that vanish in the story (13.99998). Look at the host's frame rate.
- **Asleep with no clip = never woken** (`local night`): the round hung on one with full health at its spawn point for 100 s. The report says "fell through the map"; that one had not.
- **Holds:** a copy shot dead while holding never sent "o", so the host's stood in the hold on the stand-in for 32 s (6 of 11). 12 s at the most (`GRABBERS.most`), one rest for all Molded (`MOLD_REST_S` 40).
- **The host held from afar** (`held_me` 2): why is NOT known; `not_from_afar` counts how often the guard acted.
- **Kills** (`E.theirs`): the old counter was 0 for both. **Corrosive door** (`CFG.door.asleep`): "state 0" = its room is off. **Compactors:** `CrusherParameterManager.ProductionLevel`, message 79 "l|n". **Survival:** `CFG.line21.unlock`; that it was locked for the host is concluded ("the table never came", four times), not seen.
- **Open:** the 21 line with the mouse (to be measured in the menu). "All Molded spawn on the host": not in the recording.

## 30 Dec, Claude H: 13.157, the saw at the 21 table, Not a Hero's shield machine and filter, the badge of a late run. = v0.13 alpha 102 (the owner said to release it)

**The saw** (the owner: "add the saw"). The traps go fingers, electricity, saw, fingers. It hangs over the electric table (`BetType` 2): one number between the two, 7 steps to each side. Seven steps of 8 cm now (`V.SAW_REACH`; the game's own 4 cm looked like nothing).
- **The scenes** (`V.scene`, a hook on `fsm.GameEventSet.start`): Survival only knows those of the fingers and the electricity. At the saw a lost round shows Clancy's fear (`c07e25_36`), the last one the story's `c07e25_40` (it takes me) or `c07e25_41` (it takes him).
- **"the game over menu isnt there but it still freezes the camera and blurs things out"**: no game over was set. The scene waits for one and never ends: it stays the CURRENT TASK of the body and of the saw (`app.EventActionController`), the sitting scene waits behind it for ever, the saw takes no step, and asked for again the scene does not play. The blur is the camera's second "post" slot (`DOFController.PostControlData1`). The way out (`V.after_saw`): `endForceActiveTask` on each body, the slot off, `gameOverBloodOff`, the seat half a second later, the saw one step home. **Do not destroy the scene's controller:** then the call throws and the body stays held.
- **The hands** ("hoffmans hand is still on the table"): both men have theirs in the lap, by the game's `app.IK2Bone.calc` in PrepareRendering. It does nothing while `Transition` is 0, whatever `TransitionPos` says.
- **SEEN with two copies:** lost rounds; the host taken twice in a row and once more after a game of fingers; the joiner taken; every time the point, the next game dealt, both seated, a clear picture, the saw moved to the loser and back. The order in those runs was set by hand (fingers and saw); electricity to saw and a whole round of the default order were not run in one go.
- **The two games could sort the opening hand differently** when a trump card had put one of its cards back (`V.sort_stock` used the changed deck): sorted by the common deck now, 59 decks compared in the test.

**Not a Hero, "the last objective activated for both of us", "the one in the cell didn't activate the cutscene"** (a report of two on alpha 101). PROVEN: touching the shield machine's locked panel was told as opening it, the joiner's lock opened, the story went from step 300 to 400, and the caged soldier's scene (`MiningRoomEventFlow`) only runs in 300. A key lock is told only when its own machine says open (`X.lock_verify`). The caged soldier's scene and the gas mask's scene now play for both; the mask's is forced on the other player at once (the owner: "there's so little time to breathe").
- **SEEN with two copies:** the lock touched by the host: the joiner's stays shut, the story stays at 300; the key used by both at once; the soldier's scene for both; the joiner takes the filter: the host's mask scene 0.14 s later, both with full air.
- **Not run:** the first soldier, the tram puzzle, the turrets, the third soldier. **A save made after the mistake stays stuck:** load an older one, from before the shield machine's panel. No repair for such saves.

**The badge of a run that was followed late** (13.156, `U.follow`): the run's id says from which part it was followed ("L3-..."), and it needs the parts that were left, at most 6 (`parts_needed`), and a fitting time (`rank_card.hpp`). It earns the badge for finishing only.

**Tests:** the full C++ run: one failure, the TCP reconnect (`core_tests.cpp:1370`, a timing check, known); alone it failed twice and passed once. That code was not changed.

## 30 Dec, Claude H: 13.156, 21 Versus at the real table, "Start RE7", runs without a record. = v0.13 alpha 102 (the owner said to release it)

**21 Versus** (`CFG.vs21`, the owner: "each player views one another as hoffman and we hijack hoffmans AI and cards"). "Play 21 Versus" under the tape 21 starts the game's own Survival in both games. How it works is written above the block in `re7mp.lua`; the level's machines: pak 530610, `tools/pakread`, ids 6283 (his turn), 3644 (my turn), 8845 (who begins), 1911 / 10793 (trump cards), 15341 / 13258 (punishment), 9313 (next game). `CFG.duel` (the drawn table of 13.137) is only the way for its messages now.
- **SEEN with two copies**, through the menu line: the same deck; draw, stay; who begins changes; 21 kinds of trump cards, both tables compared after each one (Return differed first: `restock`); five fingers one by one with nothing set; three at once with Two-Up; death without a game over, a point, a new game with whole hands; fingers, electricity, fingers; draws; both in their seats.
- **Found on the way:** `isFingerNum0` is the real name (`dumpq.py` leaves the digit out; a hook on a method that does not exist says nothing); `FingerMachine.init` cuts the table off from "the cut is over"; the sitting scene `c07e25_03` ends after 2 minutes and after the winner's scene (`keep_seat`); `setPlayerNoTakeCard` and two more share their code with others in re7.exe: never hook them.
- **Open:** after a reset the player's own finger machine still does not say that the cut is over: the net (`HARM_MAX_S`, 5 s) goes on instead. The saw: see 13.157. Not played by two people, not over Steam. Trump cards that look at the other one's hand (Mind Shift, Desire, Happiness) were compared by table only: his hand is kept empty.
- **The rig:** the rules page kept opening because of the test tool: RE7 asks for its buttons from several threads, and a faked OK sometimes answered "map". Close trump cards with `CardGameManager.clearItemExplanationMenu`.

**The launcher's big button** (the owner): "Start RE7" in the lobby, "Starting RE7..." until the script in the game answers, then "Stop"; "Start RE7" again when the game was closed or crashed while the session goes on. `own_re7_open`: only the RE7 of the chosen folder counts (another copy running made the lobby say "Stop"). "Start RE7" looked at in the preview; "Starting" and the change to "Stop" NOT seen with a real game.

**"We didn't get the trophy for finishing the game"** (two reports, both players' files): `run_record: not tracked`. A run only began with a new game, and their saves had none: copied back from the single-player folder, where co-op saves went before alpha 89. Now a save without a run is followed from the part it is loaded in (`U.follow`), as the easiest rank. How many parts it needs: see 13.157. The owner may want to change that rule.
- **Same reports:** the paintings of a part that is unloading were asked every 2 s (1400 exceptions): left alone after three times. **OPEN: a crash** at `re7.exe+0x24B17C4` (an engine heap that gave nothing) on both PCs, 30 Dec 19:06 and 65 hours earlier; cause not known.
- **OPEN: a crash at the title menu** in the test copies, three times on 30 Dec (`+0x2F33C41`, `+0x2F38911`).

## 30 Dec, Claude H: 13.155, saves that went astray, the lobby before the game, 21 Versus, bosses only in their rounds. = v0.13 alpha 101 (the owner said to release it)
- **"Our saves are way back" (a report of two on alpha 100). Nothing was lost.** Both PCs are of the kind where RE7 reads its saves before the script (`save_folder.late`): until 13.119 (alpha 89) their co-op saves went into the single-player folder. After the update the Load screen shows the real co-op folder for the first time, with older saves in it. `strayed_saves` finds them (noted as co-op, content unchanged, in no co-op slot); Start asks ONCE for each (`re7mp_strayed.txt`), ticked, "Copy them / Leave them"; originals stay, nothing is replaced. The autosave can not be brought over (it has no slot). C++ test; the window was not seen.
- **The lobby before the game** (`g_lobby_first`): an invite, an accepted invite, "Use this friend" or a whole friend's ID typed or pasted connects at once WITHOUT RE7. Start is "Start the game" then, "Leave lobby" is beside "Give host". Seen in the preview (`demo_lobby=1`); **not tried over Steam with two accounts**. By IP address Start does both, as before.
- **Versus Mode says UNDER CONSTRUCTION again**; the 21 table is the sixth line of the tape "21", "Play 21 Versus" (`CFG.line21`: the game's list has room for five, so the TV's unused text stands there; see the comment). SEEN in two copies: both sat down, one round played, the same result in both. Keyboard and controller, not the mouse.
- **"Play Endless Nightmare" turned into "Play Survival"** when the tape was opened a second time: SEEN before and after. `get_Message` goes on answering our words; they are written on every picture now.
- **Jack and Marguerite only in their rounds** (6, 11, 16, 21, 26 and those 25 later). Jack came in every round played on wave 2 or 5 (2, 5, 7, 10, 12 ...): a fat Molded answers to his tags now (`E.NO_JACK`), also in rounds 2 and 5; plain Nightmare is untouched. Marguerite's three spawn points of wave 1 kept her name after round 6, and round 11 is played on them (`M.points_back`). What was seen: below.
- **The other player's row on the endless scoreboard from round 1** (it came only after round 5). SEEN in two copies.
- **SEEN in the running game, 30 Dec evening:**
  - Round 2: the level asked for `Jack_Roller_A` and `_B`, two fat Molded came, the wave ended by itself. Round 16: Jack. Round 17: fat Molded, no Jack. Round 6: Marguerite; round 11 straight after it: only fat Molded, her points have their name back. Rounds 5, 10, 21 and 26 not run.
  - 13.152, unseen Molded: `fallSuspend` on a living copy switches all 11 parts off; refused with the hook (`falls_refused` 1, 6 of 11 parts on as before); without it `emptied` made it whole (`mended` 1).
  - 13.152, back at a round's end: dead in round 1, back beside the other player when round 2 began. (Set dead by script, not bled out.)
  - 13.153, garage: with ONE car in the level both read its state, the host claimed it, the other car followed 0.00 m apart. The silent car of the report did not come up here: `S.recheck` is only tested by script. No drive, no crash, no explosion.
  - 13.152 (Eveline) and 13.154 (the door after a retry): not run.
- **Crash, twice in 7 starts of the rig**, on the title's main menu, in engine code without names (re7.exe+2F33C41 and +2F3890A), about 60 s after the start. Not explained; look for it in reports.

## 30 Dec, Claude H: 13.154, the dissection room's door open without its key. = v0.13 alpha 101 (the owner said to release it)
The owner, in a session still on 13.151 (their game had run since before alphas 99 and 100): "the dissection room is auto unlocked without needing a key".
- **Seen in the joiner's log and debug file:** both died and retried at 15:53; the joiner's door `36d4b366` was locked until 15:56:34, when the host's game told it as open the moment the joiner came near (`CFG.sharedkey` tells an open door every 15 s, first only then). No unlock had been told before. Only what the MOD unlocks is not told, so the host's door was opened by the host's mod, not by a key and not by the "a minute at the lock" net (that one is told).
- (Later the same day both files came: the host's shared-key net did NOT open it; the minute it was unlocked is no longer in the host's log.)
- **Fits, NOT proven (the host's log was not at hand):** an unlock of the old try, heard while the game loaded, was kept (`pending_unlock`) and done in the new one. Now nothing heard from the game over to the end of a shared retry's load is kept (`CFG.door.old_try`; `doors.counts.old_try`). An ordinary load keeps it as before.
- **Also:** the net's minute at a shut lock added up over every walk past it; it has to be one stay now (10 s away begins anew).
- The level's `500_DefaultOpen_/500_SlowOpen_FatherKeyDoorInB1Taxidermy` only hold the door open after it was opened: not the cause.
- **NOT RUN in a game.** Test: `tools/lua_13154_doors.py`. If it comes again: a report of both; in the host's log look for "is here now: unlocked, as your friend had done", "lock is shut here and I stand at it", `one_way_freed`.

## 30 Dec, Claude H: 13.153, the garage car not synced. = v0.13 alpha 100 (the owner said to release it), not run in a game
A report of the owner's (both PCs on 13.151, so none of 13.152 was in it): "the car wasnt synced at all and neither was the explosion".
- **Proven:** the car module held a `CarInGarage` that answered no state, no animation and no driver in all 1404 reads (joiner) and 1381 (host), while the host drove, hit Jack and was hijacked. So nobody claimed the car, and everything that hangs on the claim (the car's place, Jack at the wheel, the crash, both explosions) never began. On 26 Dec the same read worked 1566 times of 1570.
- **Not proven:** what the held one was: a second car in the level, or one the level had made anew. It was `list[1]`, and it was never looked for again.
- **Change:** `S.pick` asks every car and takes the one that answers; `S.recheck` looks again once a second while the held one says nothing (never during a claimed fight). `garage_car.cars` in the report lists them all, `counts.recheck` how often another was taken.
- **Jack's name:** in this fight he was `Em3000_n2` for the enemy sync, the car module only knew his object's name `Em3000`. `S.name_jack` finds him by his body.
- **NOT RUN in a game.** Test: `tools/lua_13153_car.py`. First thing to read in the next garage report: `garage_car.cars`, "I got in first", `jack`.

## 30 Dec, Claude H: 13.152, Eveline's camera, back at a round's end in endless Nightmare, unseen Molded, testers. = v0.13 alpha 99 (the owner said to release it, with a playtester ready), the game parts not seen in a game
From a report of two on alpha 98 (Eveline) and the owner's own Nightmare session on it (joiner, 14:00 to 14:29).
- **Camera spinning while Eveline turns to ash: cause PROVEN on one side.** Her last fight is one single scene part from `c04e65_00` to the end of the ash; the "stuck guard" (`U.update`) ended it after 120 s, 7 s after the last Albert hit. That player's view then turned 1100 to 1900 degrees every 2 s, before under 160. Now `U.last_fight`: no limit while the giant is there. **Open:** they said both screens; the other one's view, as sent, never spun, and its guard only came when the scene was over. Script test only.
- **Endless Nightmare: who bled out comes back when the round is over** (`CFG.endless.respawn` -> `CFG.dw.on_round_over`): at the wave's end step or when either game is a round further; next to the other player, full health (a tape recorder still gives the revive health). The words on the screen say so, and the round board stands under the spectator's bar. Script test only.
- **Unseen Molded in Nightmare: cause read in re7.exe, fits the file, not seen.** The owner's file: two living copies had head and all limbs off 2 s after they were taken, their spawn points let go of them, and they lived on with a health bar for 17 and 47 s. `MoldedActionController.fallSuspend` does just that to one that "fell out of the level": `isFallSuspended`, parts 0 to 10 off, a warp to its safe place. The joiner's game no longer may for a living copy (`CFG.molded.no_fall_suspend`); the net under it is `CFG.molded.emptied` (off for 0.7 s and alive on the host = `recoveryAll`, limbs really lost taken off again). NOT the end of a death (tried in a copy: `finishDead` leaves the parts on). What makes the copy "fall" is not looked for. **Neither was seen in a game**: the owner needed the PC. Next: two copies, Nightmare (`private-tests/twin/nm.sh`), call `fallSuspend` on a living copy of the joiner with and without the hook; in a real report `molded_copies.counts.falls_refused` (the proof) and `mended` (should stay empty).
- **Tester pass (third kind, `kPassTester`):** `tools/make_pass.py <key> <SteamID64> tester`; the text goes into `re7mp_tester.txt` (or `re7mp_creator.txt`) beside the launcher. Every badge, top rank, stickers, finishes, pictures, title "Tester", silver star. Not: Master tape, the creator's name, locked characters. Launchers before 13.152 show them like anybody. Seen in the built launcher (`demo_creator=3`): title, star, every page; no Master tape listed. A real pass is accepted by `pass_kind` as a tester's, for its own account only. Not seen: another player's launcher showing it.
- Test: `tools/lua_13152_ash_rounds_bodies.py`.
- All 125 `tools/lua_*.py` were run: 95 pass; the other 30 fail in the same way on alpha 98 (old ones that no longer match the script).

## 13.151 (30 Dec 2026): the knocking stops for both; two faults of the new badges; the launcher tested for alpha 98

Released as v0.13 alpha 98 (30 Dec, the owner's word), with 13.147 to 13.150. Two copies on one PC and two real launchers; not played by two people.

- **The knocking ("still plays during Mia knife fight"; the owner: it is Mia in the basement, stops at the door before the steps, "doesnt seem to stop for both players"): FIXED, both faults SEEN in two copies.** (1) The clean-up looked for the door by its container's name, which answers nothing. The knock and its stop belong to `sm0001_WoodDoor01A_Dynamic` of c01_Corridor03_dynamic (-13.6 / 2.0): `H.knock_door`. (2) The bathroom's script counts as begun at once but waits 5 s before it knocks: an end in those 5 s was played BEFORE the knock, and nothing ended it. SEEN: stop 371.8, knock begins 375.4, ended by the repeated stop at 378.6. Now the stop is played 1, 3, 6 and 9 s after the end, in both games, and in both when either player is within 4 m of that door ("KnockL|step|door"; an older build ignores it). SEEN: the sound engine reports the knock ended in both games 0.2 s after one reached the door.
- **13.150 seen now:** the ladder, with a control (old rule: the host "moved 5 m" to the joiner in the kitchen; new: stays). The knife run: with a targeting that always preferred the joiner, the rule held her on the host 152 times and no change of target came.
- **Badges, two faults of 13.149:** `look_falls` got the clock instead of nothing when no run is going on: an error twice a second (1,500 in 13 minutes). And "End of Zoe" was written down as finished at every level jump: a DLC's end counts only for somebody who was in that DLC in the last 3 minutes, and only from an object of that class (`counts.not_in_it`, `strangers`).
- **Launcher, SEEN:** all pages and tabs, 125 and 150 %, big and smallest window, creator view, local / split screen without `channel=`; two real launchers, Host and Join by IP, on two running games: names, cassettes and both achievement pages of each other; one goes down, the other revives: "Badge earned: Not today", on the other's screen at once. The questions about REFramework, a running game and single-player saves came as they should.
- **NOT tried:** a sticker with a real mouse, Windows' own scaling (only the preview's), alpha 97 beside this one, 21, a DLC to its end, a run to its end. Cosmetic: at 150 % the sticker "Birthday cake" is shortened; in the smallest window the last word of the hint on the rank card is cut.

**Rig:** `krec.lua` / `kget.lua` (what the knocking door plays and when it ends), `preferj.lua`, `closer.lua`, `ladrec.lua`; the test copies are muted in Windows' mixer. Two launchers on the copies: `out/l98/two.ps1`, `look.ps1`, `prof.ps1`.

## 13.150 (30 Dec 2026): Guest House, from a playtest: the joiner locked in Mia's rising scene, her knife run past both, the ladder

Eight reports: five of 29 Dec (13.141, splitscreen, both players' files, one sitting), three of 28 Dec (13.117; their logs are from the wrong folder, a fault fixed in 13.120, only the recordings are theirs). Not released, not played by two; two copies on one PC.

**Fixed**
- **"Joiner was not properly forced in Mia rising cutscene" (twice, and once on 28 Dec): A SOFTLOCK.** PROVEN in all three files, REPRODUCED and SEEN FIXED in two copies. c01e04_00 first has the game walk my player to its start spot (app.GameEventActionController, Process 2 = MoveInterp, 1.0 s) and has no limit for it. The joiner walked to Mia instead (-3.93 / 0.44, the spot is -2.35 / 0.37) and stood there locked, over 5 minutes in one file. Cause: the scene switches her mind on, and in that frame it begins the first fight anew with its opening, `Chapter1Battle1Crawl` (action 8 -> 2 -> -2; clip 0/5), which takes the player's camera. `H.no_crawl` refused it only during the knife scene; now for good once that was here (`T.knife`, until a load). In the fixed run: 8 -> -2, 0.98 s, the same as the host.
- **The net under it, for every scene:** `U.walk_in`: a walk that goes away from its spot (0.5 s) or does not end (3 s) is ended by the game's own `warpCoord`; after 4 tries he is let out of the scene. SEEN working in the reproduced case.
- **The knife scene was cut off on the joiner after 30 s, always** (`most` = 30 in GRABBERS, then `endGrapple`; the scene takes 43 to 50 s). `THROW.KINDS.F.most` = 90. SEEN: it ends by itself.
- **"Mia ran past both of us" (twice): ALSO NO WAY ON.** PROVEN by the five runs of that sitting: up from the hold on the floor she runs, and takes hold on the way. In the two reported runs "Em2000 goes for (the other player)" came as she got up; a hold can only take the host's own player: she ran on into the corner at 3.95 / 2.35, for good. `H.knife_run`: she stays on the host from the floor until the knife. NOT provoked in the copies (the test covers the rule): count `knife_run_kept`.
- **"Ladder break suddenly teleported back to kitchen":** PROVEN by the recording. The host fell, his flag began c01e00_01 (Mia in her cell) in the joiner's game first, and that pulled the host to the joiner. It is on the never-shared list, but 12.43 lifts that where a scene has Pos_ markers, and those are Mia's own. `CFG.story.NEVER`. NOT seen in a game.

**Not solved**
- **"Knocking still plays during the knife fight":** in that run this script had begun and ended the host's knock 3.5 s apart. The clean-up at step 700 never worked ("its door is not here" in every line). It is played earlier now (2 and 6 s after the end, at the stairs, on the floor), but in two copies the door was not found at step 600 either: **probably not enough**. Read what "the knocking: its stop is played once more, at step 600" says in a real session.
- **"Pete animations out of sync in Derelict House Footage":** that recording has nothing about him. A report on the new version is needed.

**Read in the next report:** "stuck guard: ... still walking to its start spot" (which scene, from where), `crawls_refused`, `knife_run_kept`, the knocking lines.

**Rig:** a jump out of the car leaves the player locked in it: end the part (`leavecar.lua`), but only its second one (`Drive`, step 25), or the picture stays black. `run600.sh 1|2`, `hallgo.sh`, `rise_go.sh`, `rise_rec.lua` (both scene controllers), `canmove.lua`. `rooms.sh` had put the host behind the fridge.

**Tests:** `tools/lua_13150_guesthouse.py`.

## 13.149 (30 Dec 2026): 20 more badges: together, the DLCs, 21 against each other, five waiting for the versus mode

NOT released. The owner: "I think we should have more achievements ... we might want to make one for 21 versus and some ready for the real versus game mode", and of the proposed list "All, versus waiting".

- **The badges** (`rank_card.hpp`, from `kTeamBadges` on): 12 on the new tab "Together" (reviving 1 and 25 times, the main game with nobody down, with four players, on a BioRand seed; Bedroom, Daughters, a birthday stage, Ethan Must Die, Not a Hero, End of Zoe, all six), 3 for 21 and 5 `later` ones on the tab "Versus". Nobody can have a `later` one, a creator neither: they give no points and are not taken from another launcher. When the versus mode comes: take `later` away and give them in `watch_more`. 36 can be earned, 82 points; the ranks stay as they were (28 is the highest).
- **The facts** (`CFG.badges`, same file `re7mp_badges_out.json`): `eps`, `helped`, `duel`, `falls`, and for a finished run `players`, `seed`, `falls`. READ in re7.exe, each runs only at a real end: `Cp7ResultControlBase.startControl` with IsGameClear (Bedroom, Daughters), `fsm.ResultIMD.start`, `BirthdayGameMaster.notifyGameClear`, `CH8ResultMenu.onOpen`, `CH9EndingControl.changeStepMovie/Credit/Result`.
- **What counts** (`watch_more`): only what goes up while the launcher is open and the other player's link is up. A DLC: both in it for 5 minutes (a birthday stage: 1) and at its end. "No one left behind" needs a main game begun on this build: falls are counted from its first moment on (being down, dying, a game over, of anybody).
- **21:** looked at BEFORE the keys (`CFG.duel`, `D.tick`): one press deals the next cards, and the win was gone. Found by the simulated games.
- **For the others:** launcher message 65014 (`profile_more_text`): all badges in one message would be over 200 bytes. An older launcher shows the old 21. Their page has a second half ("More achievements").
- **The pictures:** `data/badges/more.png`, made by `tools/mold/make_badges_more.py`: the recipe of `make_badges.py` in the browser, nothing to install, about 25 s.
- **Tests:** `test_more_badges`; `lua_13129_badges.py` (DLC ends, helping, falls); `lua_13137_duel.py` (40 simulated games of 21, the winners against the referee's own record). The full C++ run: one failure, the TCP reconnect (`core_tests.cpp:1370`, a timing check, while a compiler had every core); that group passed three times alone.
- **SEEN** in the preview: both tabs, both halves of a friend's profile, all medallions.
- **NOT tried in the game:** every one of the new facts. **Read next in a report:** `badges` in the debug file: `hooks_missing` (must be empty), `now_in`, `both`, `episodes`, `falls`, `helped`, `duel`, `last_error`; in the launcher's log "Badge earned" or "A DLC was finished, but it gives no badge".

## 13.148 (30 Dec 2026): both creators have everything; the infected Zoe's photo; local co-op without settings

NOT released. Launcher, and one line in the script (`CFG.who.read_exe`). The owner: "as a par of being a creator I should have everything unlocked on max too, same with croissant", "where is the local co op?", "some of the character photos are broken".

- **Creators (`RankCard::has`, `shown_points`):** every badge to wear, all points and the highest rank, every sticker, and the three locked Molded. What was not earned has no day and says "Yours as a creator" (for the others: "creator"); nothing of it is written down as earned, and without the pass it is gone again. The Master tape stays the owner's alone, as decided on 29 Dec.
- **The locked Molded:** the launcher writes `"open": true` beside the choice in `re7mp_char.json`, the script opens `CFG.who.open` on it. For the others nothing changes: what a player says they are was always shown.
- **The infected Zoe** was photographed much closer than the others: a wide place showed only her chin. Her whole photo is shown now, with dark sides where the place is wider (`player_photo`). All 21 others were looked at in the wide place: they are right.
- **Local / split screen is only on the alpha channel,** and a launcher without any settings began on the normal one. An alpha build without settings begins on the alpha channel now.
- **Preview only:** `demo_creator=1` (or 2) in re7mp.ini. (Started from another program Steam's signed-in account may not be seen, so the pass is not read there.)
- **Tests:** `test_creators`; the full run passed but for one line that expected the old rule, corrected; card group again.
- **SEEN** in the preview: all badges, stickers, finishes as a creator; the fat Molded chosen; Zoe on Play and Character.
- **NOT tried:** the real pass in this build, a Molded chosen by a creator in the game, how another launcher shows a creator's profile.

## 13.147 (30 Dec 2026): the cassette as the player card, 32 stickers, three to drag

NOT released. Launcher only (the script has nothing but its build number). The owner, on alpha 97: "I want more detailed and more variety of stickers, related to re7 and 8. Then the cassetes can be like a player card that will be shown when someone clicks on the other persons profile, we should make more detailed cassettes"; then "up to three stickers you drag onto your tape".

- **The cassette (`src/gui_tape.inl`, `draw_cassette`):** a shell with screws, a torn paper label, reels behind a window, the photo under a strip of tape. Shown large on a player's profile, on my own Rank card and in the editor. The lobby keeps the photos (too small for a cassette), with the first sticker in the corner.
- **Its parts are baked** (`tools/mold/tape.js`, resources 327 to 333): what takes a colour of the player's own comes in two pictures, without the colour and half of what the colour adds (`tinted`). The finishes are materials now, all eight. The old drawn ones (`paint_finish`, `draw_tape`) are gone.
- **32 stickers** (`tools/mold/stickers.js`, resource 326): the nine old ones drawn again in the same order, 11 more of RE7 (points 1 to 24), 12 of RE8, opened by the RE8 badges (`Extra::badge`). A new one goes to the end of both lists.
- **Three on a cassette (`Stick`):** a click, or pulled over from the list; pulled about on the cassette, turned with the mouse wheel, taken off by pulling it away or with the right button. A locked one says what opens it.
- **For the others:** launcher message 65013 (`sticks_text`), beside the profile's 65012, because 13.143 to 13.146 throw away a whole profile with something new at its end. What a player may not wear by the badges of their own profile is left out (`worn_sticks`). An older launcher shows one sticker, of the ten it knows.
- **The file:** the places are in a list of their own ("sticks") in `re7mp_card.json`; an older launcher still reads its tapes. A sticker from before gets a place at the right.
- **Tests:** `test_sticks`; the lobby of three passes player 3's stickers to player 2; groups card, lobby, label.
- **SEEN** in the preview on real Windows at 100 %, with mouse messages sent to the window: pulling about, turning, pulling off, right button, pulling over from the list, the limit of three, both kinds of locked, all there after a new start; the profile of a made-up friend; five finishes. 125 page changes: no lost GDI objects.
- **NOT tried:** a hand on a real mouse; two real launchers; scaling over 100 %; the Master tape and the gold star on the new cassette (need the creator's account); very long names; Linux.

## 13.146 (30 Dec 2026): the Headless Deputy; large photos

Released as v0.13 alpha 97 with 13.142 to 13.145 (30 Dec, the owner: "this is deputy without head, after you change that then release").

- **`beret` is no man with a red beret:** Em6500 is the deputy after the garage, the "beret" is the cut of the shovel. Label "Headless Deputy", group Police, "Headless" under Pictures. The key stays `beret` (it is saved and sent).
- **Faint lines over a large photo (seen by the owner):** the mold's surface was smaller than the photo, and its middle row and column were repeated (`from_edges`). A larger photo takes the surface enlarged now (`player_photo`).
- **SEEN** in the preview, with the launcher built by zig as the release is: the character at 1500 x 980, the lobby, Pictures, Resident Evil 8.
- **NOT tried:** all that 13.142 to 13.145 list, above all two real launchers with each other's profile, and an RE8 badge in a real game.
- **What to read next:** the first reports on alpha 97; text that is cut off at a display scale over 100 %.

## 13.145 (30 Dec 2026): the Resident Evil 8 page, winter and gold; no light mode any more

Released in v0.13 alpha 97. Launcher only (the script has nothing but its build number). The owner: "Do the re8 page next"; of four drawn looks D, winter and gold: "dial it back with the frost and snow for d, I like that one but is a bit much".

- **The page (`winter()`):** Steam's own Resident Evil 8 picture behind all of it, the wolf's eye beside the title; a thin edge of frost and a few flakes in place of the mold; gold paint in place of red; a trace of snow on Start. New surfaces: `frost`, `gold`, `goldbrush`, `rime` (tools/mold, resources 322 to 325).
- **Start Resident Evil 8 is the big button** now, between Install / update and Releases page. What the buttons do has not changed.
- **No light mode any more.** This was the last page that had one: the sun and moon, `theme=` in re7mp.ini, the books, the camcorder heading and the native look of the switches are taken out of the window. A player with the light theme gets the dark look; the old line in their ini is ignored. **To tidy:** `ui_theme.hpp` still has the old palettes and theme functions, only its tests use them.
- **Tests:** card, lobby, installer, BioRand and colours (the new palette too), the three script checks. 125 page changes: no lost GDI objects.
- **SEEN** in the preview on real Windows at 100 %: the page at 1000 x 680 and 1700 x 1000; Play and Settings are as they were.
- **NOT tried:** a real install or start of RE8 from this page, release notes from GitHub in the box, a PC without Steam's picture (plain dark with the frost), the Linux rows, and what 13.143 and 13.144 list.

## 13.144 (30 Dec 2026): the dark look on every page but Resident Evil 8's

Released in v0.13 alpha 97. Launcher only (the script has nothing but its build number). The owner, on 13.143: "Do the other pages ... Character, Balancing, Rules, Saves, Settings and BioRand the same look, unreleased".

- **`ui_theme::mold_page`: every page but 2.** The log has it too (it opens from every page). Resident Evil 8 keeps its old books; it was not in the owner's list. The sun and moon are only on that page now, and the light theme changes only that page.
- **Taken out:** the evidence tapes of the menu, the camcorder heading, the old tabs. Nothing used them any more. The cassettes on the Cassette tab stay.
- **Character:** the photo is graded as on a player's card (`player_photo`), a red strip under it, the chosen row in red paint.
- **Text boxes (an old fault, since 13.108):** a text box throws the style WS_BORDER away, and `shell_child_proc` knew the boxes by it. So its code never ran for them: the text stood at the top, the frame never took the accent colour. Known by class now; the frame is ours.
- **Windows that open over ours** (list of saves, friend picker): dark buttons, scroll bars and list head (`dark_popup`). A button in such a window took a piece of the main window's picture in 13.143 (`copy_backdrop` asks whose window it is now).
- **Tests:** card, lobby, installer, BioRand and colours, the three script checks. 150 page changes: no lost GDI objects.
- **SEEN** in the preview on real Windows at 100 %: every page and tab, a character, the list of saves, 1700 x 1000, light theme.
- **NOT tried:** the friend picker (needs Steam), typing into the boxes by hand, a BioRand seed's progress bars in this look, and all that 13.143 lists: two real launchers, scaling over 100 %, Linux.

## 13.143 (30 Dec 2026): a dark, gritty look for Play, the rank card and a player's profile

Released in v0.13 alpha 97. Launcher only (the script has nothing but its build number). The owner: the launcher should "not look so cartoonish", "gritty and detailed"; of three drawn looks the third, "without as much rust and go for more mold look", then "reduce slightly as its a bit overdesigned"; "I like the mold on rank", and "being able to see all of someones profile details like how many hours on re7, rank and what achievements they have". They asked for these three pages first: **the other pages keep the evidence tapes until these are liked.**

- **Where:** `src/gui_mold.inl` (all of the drawing), `ui_theme::mold_page` (which pages), `palette_mold`. The surfaces are pictures: `data/mold/*.png`, resources 310 to 321, made by `tools/mold/make_surfaces.py` (noise and light in a page without a window, 11 s; nothing of the game). Behind everything lies Steam's own RE7 picture from the player's PC, as before in the heading; without it: plain dark.
- **How a label lies on a picture:** `backdrop_brush` (WM_CTLCOLORSTATIC gives a brush made of the page's picture). `kSeeThrough` as the ground of `draw_smooth` and `draw_medal`: they keep what is there. `draw_buffered(d, ...)` begins with what is behind the control.
- **The three pages are always dark** (`dark_now()`), so the sun and moon are hidden there. The light theme goes on on the others.
- **A player's place:** a photo in place of the tape: the picture chosen under Pictures, else the character they play, else Ethan. The rank's mold grows over its edges, never over the face. The tape's stripe is the band under it; a finish is painted on that band; the sticker sits in the corner; the hours on RE7 are at the top left. The tape itself is still made and shown on the Cassette tab. Not shown any more in the lobby: the turning reels and the Steam picture of wide places.
- **The profile (a click on a player):** new launcher message 65012 (`profile_text`): every badge with its day and its mark, the best speedrun, the character. Each badge has a letter of its own (`Badge::code`): a new badge takes a new one, never an old one. All 21 with marks fit into the 200 bytes. **Both players need 13.143 to see each other's**; from an older launcher the page shows what the card has and says so.
- **Quicker:** pulling the window's edge took 0.22 s for each step (before this, too); now 0.07 s: only controls that move are moved, and all is painted once. 120 page changes: no lost GDI objects.
- **Tests:** `test_profile` (days, the longest line, bad input), the lobby of three passes player 3's profile to player 2, colour contrast. Groups card, lobby, label, installer, saves, BioRand. (Two test runs at once need a TEMP of their own each: they share one folder.)
- **SEEN** in the preview on real Windows at 100 %: all tabs, 1000 x 680 and 1700 x 1000, a made-up session, both themes, split screen, Steam, Ethan's friend.
- **NOT tried:** two real launchers over Steam; scaling over 100 %; Windows without the font Bahnschrift, Linux; a creator's card (star, gold title); the player's own pictures in wide places; no Steam picture.
- **What to look at next:** the owner's word on it; then the other pages (Character, Balancing, Rules, Saves, Settings, BioRand, log), or back.

## 13.142 (30 Dec 2026): five badges for Resident Evil 8

Released in v0.13 alpha 97. Launcher only (the script has nothing but its build number). The owner: "Build launcher side ... the five planned badges, without releasing".

- **Where the facts come from:** RE8-coop **0.8.4** (croissant, 30 Dec) carries `coop8_badges.lua`, ours with their fixes. It writes `reframework/data/coop8_badges.json` in the RE8 folder every 10 s. Older versions write nothing: no badges.
- **The badges** (`badges()`, from `kRe7Badges` on; pictures `data/badges/re8.png`, resource 302): `vfin` Out of the village (bronze), `vhard` Leader of the pack (silver, Hardcore), `vos` Village of Shadows (gold; also gives the two easier ones), `vrose` Shadows of Rose (silver), `vmerc` Against the clock (bronze, a Mercenaries stage). The names are mine, the owner may want others. 49 points in all now, the ranks begin where they did.
- **The rules (`RankCard::watch_re8`):** RE8 runs, the file moves, and it happened while the launcher was open. Story: a friend there at the end, 45 minutes and 5 different chapters together (Hardcore and Village of Shadows: that much on it), kept over days in `re7mp_card.json` ("re8"). Rose: 30 minutes, 3 chapters. Mercenaries: not lost, a minute together. **The numbers are my guess:** nobody has played a story in front of it.
- **The witness:** the friend's RE8 says when it finished the same thing. **Fault in 0.8.4 (simulated):** one such word counts for every finish of the same thing within 15 minutes, also for a stage repeated alone. The launcher gives no tick when the same thing was finished within half an hour before, and no badge without a friend. A fixed script was made for croissant (outside the repository).
- **Splitscreen:** player 2 counts as a friend, as in RE7. The folder on the RE8 page is read first, so it is player 1's file.
- **The window:** a tab "RE8 badges" beside "Badges" (16 fill a page). The tabs are 88 wide now. The badge buttons have numbers from 1700.
- **Also:** `const auto small` (13.140) did not compile with Visual Studio (`small` is a macro of the Windows headers): now `one_line`. The release build was not hit.
- **Going back to an older launcher:** earned RE8 badges stay in the file (it keeps keys it does not know), worn ones are taken off, the seconds of a story that is not finished are lost.
- **Tests:** `test_village_badges` (over days, joined late, lost stage, friend gone, typed numbers, half a file), the card and lobby groups, both script tests. SEEN in the preview on real Windows: the tab, worn, witnessed, grey, on a tape.
- **NOT tried:** a real RE8 with the launcher open, so also not that it finds the running game and its file; another player's tape with an RE8 badge; the light theme; display scales over 100 %.
- **What to read next:** the log line "Badge earned" or "was finished, but it gives no badge"; both players' `coop8_badges.json`.

## 13.141 (29 Dec 2026): the badges as molded medallions, two new names

Released as v0.13 alpha 96 (29 Dec, the owner: "merge 13.141 into alpha and release alpha 96"). Launcher only. The owner on the drawn badges: "I like the badges and the ideas behind them but they look too cartoony?", and on the versions shown: "the molded look the best".

- **The pictures (`tools/make_badges.py`, `data/badges/re7.png`, resource 301):** all 16 are made by our own script (shapes, noise, light), nothing from the game. One sheet, 4 in a row, 192 x 192 each, in the order of `badges()`: **a new badge goes to the end of both lists.** The old drawing code and `Badge.sign` are gone.
- **`draw_medal` (`gui_card.inl`):** shrinks them itself (clean edges on any ground), keeps what it made, brightens earned ones (more when small), makes the grey one and the green tick. If the sheet could not be read, the place stays empty.
- **Names (the owner):** "Lantern out" is "Lights out", "Two of us" is "Just the two of us". The keys (`e6`, `two`) are the same: nobody loses a badge.
- **RE8:** its five ideas in the same look are in `docs/badges/re8.png`, NOT in the launcher.
- **SEEN** in the preview under Wine: the list in both themes, on a tape, grey, worn, witnessed. The card group and the script checks pass. **NOT tried:** real Windows, display scales over 100 %, another player's card (the same function, 56 pixels).

## 13.140 (29 Dec 2026): the creator's line on the tape, a pass for the creator of RE8 co-op

Released as v0.13 alpha 96 (29 Dec, the owner: "merge 13.141 into alpha and release alpha 96"). Launcher only. The owner: "the creator banner for me should be a line down from ready to start since you cant see it"; and to the maker of the RE8 co-op mod: "Do you want me to make one for 8 and give you one?" (the answer: yes).

- **The line (`draw_tape`, `TapeLook.title`):** in the lobby "Creator" stood behind "Ready to start  /  " and was cut off. It is a line of its own under it now, in gold. With a line of the player's own too there are four rows: they move a little closer and the label is a little longer.
- **The second pass (`pass_kind`, `creator_pass.hpp`):** 1 = the creator of this mod, 2 = the creator of RE8 co-op ("RE8 creator"): the star, the title, every sticker, finish and picture, but NOT the Master tape and NOT the creator's protected name. Same private key, other words signed, so one cannot pass for the other. Launchers up to alpha 95 show that player's normal rank.
- **Making one (`tools/make_pass.py`):** runs on the owner's computer with the owner's key, refuses another key, writes nothing to disk. NOT run with the real key (it is not in the repository, and its file format is not known here: PEM or 64 hex digits are read).
- **Tests:** a pass made by the tool with a throwaway key, checked by the launcher's own code under Wine: right kind, refused on another account and when changed. Card group passes. SEEN in the preview under Wine: both titles, four rows, the Rank card page.
- **NOT tried:** two real launchers over Steam; Windows' own fonts.
- **Badges for RE8:** plan in `docs/BADGES.md`. **New badge look:** 13.141.

## 13.139 (29 Dec 2026): the infected Zoe's photo on the Character page

Released as v0.13 alpha 96 (29 Dec, the owner: "merge 13.141 into alpha and release alpha 96"). The owner sent a picture of the card: "why does zoe look like this?" Her photo was taken much closer than the other 23, so the card cut off her mouth, neck and the crystals there. `photo_cut` (`character_card.hpp`): her strip is taken from the bottom of the photo; the very small pictures show all of it. The cut was looked at in a drawing of the same numbers, not in the launcher's own window.
- **Open:** she is pale, nearly see-through. Pale and with crystals is how End of Zoe has her (`em6800`); whether the story sets how far she is crystallised, and our copy misses it, is NOT known. Needs one screenshot of our body and one of the real Zoe near the start of End of Zoe. A photo from as far away as the others would be better too (`private-tests/twin`).

## 13.138 (29 Dec 2026): the tests that failed by chance (and the bug behind one of them), the BioRand seed kept with a co-op save, a connection log

Released as v0.13 alpha 95 (29 Dec, the owner: "merge 13.138 into alpha and release alpha 95"). **NOT run in a game.** The owner: "yes start on the release tests, BioRand warning and connection log".

**The release tests.** The logs of the last 60 release runs: nearly every failure is one check, the "mark" of player 3 in a lobby of three (`test_lobby4_engines`). Run eight times side by side here it failed once, also after a wait of 20 s: the message was LOST, not late.
- **The bug (`engine.cpp`, `take_extra`, `extra_early`):** the host's launcher confirmed a script message of player 3 or 4 and only then looked up where its kind goes. Before the host's own script had written its lists (`re7mp_msg_out.json`, "routes") it was thrown away, and never sent again because it was confirmed. Now it waits for the lists, in order (1000 at the most). In play that is the time until the host's game talks to its launcher: a launcher started again in the middle, a game still starting. READ, no report shows it. In the test the lists were there but without that kind: a race of the test's own two files, now written in the right order.
- Seven tests with several launchers waited a fixed time and then looked. They now wait for the thing itself (`wait_for`, up to 20 s) and the made-up games run until the test is done (`FakeGames`). A real fault still fails.
- Not changed: the older one-launcher tests with fixed times (one failure in 60 runs, "Both players are ready", then at `core_tests.cpp:360`).

**The BioRand seed of a save (`CFG.biorand.save_word`, `save_clash`).** With every save the script says which seed RE7 has installed ("none", or number;check code). The launcher keeps it with that file (`CoopEntry.seed`) and gives it back in `re7mp_coop_labels.json`. The Load screen writes OTHER SEED where the balancing's name stands and a line at the top says how many; after loading one, a warning for 25 s and in the chat. The launcher's list of saves names the seed. It stops nobody. Only co-op saves; a save made before 13.138, or with a seed that could not be checked, says nothing.
- **Guess:** that the text fits beside the difficulty (the balancing's name did). The line at the top comes when the list is written, so also on the Save screen.

**The connection log (`src/link_log.hpp`, kind 65011).** `re7mp_link.txt` in the report: once a minute how much was heard and sent, the longest silence, the longest standstill of this launcher's loop. After 5 s or more of nothing it says why, also in the launcher's log ("Connection: ..."): this launcher stood still; the other one was started again; they kept sending (their positions' running number moved on), so it was the connection; or they sent nothing, so it was their PC or launcher. Then each side tells the other what it saw, so one report has both views. Only the link to the first other player. No names or addresses.

**Tests:** `test_link_log`, the seed in `test_coop_folder`, a message before the lists in `test_lobby4_engines`; `tools/lua_13138_seed.py`. The check of the kinds in `tools/lua_1355_biorand.py` was out of date.
**Look at first:** `re7mp_link.txt` after a drop: does what it says fit what the players saw? Save with a seed in, take the seed out, open the Load screen: is OTHER SEED there and readable? Report: `biorand.my_save_word`, `save_folder.labels.other_seed`.

## 13.137 (29 Dec 2026): 21 against each other (step 1), endless Nightmare for two, and items taken while the other one loads

Released as v0.13 alpha 94 (29 Dec, the owner: "merge 13.137 into alpha and release alpha 94"). **NOT run in a game.** The owner on "21": "I want it to be a vs", and the other modder has not answered: we make our own (none of his code is used; we never saw it).

**21, step 1: the referee (`CFG.duel`, kind 85).** The host's game holds the deck, the turns and the lives; the joiner's asks and shows what it is told. The way in is the title's Versus Mode line: both choose it, then a plain drawn table appears (H draw, J stay, 1 to 8 trump cards, K leave). Two players only. It touches nothing of the game: no save, no level.
- Cards 1 to 11 once each, first card face down (the other game is sent "?" until the end of the round), nearest to the target wins, 18 trump cards.
- OUR numbers, not the game's: 10 lives, the bet 1, 1, 2, 2 ... up to 5, two trump cards at the start and one each round.
- **Why a drawn table:** the rules and the connection can be played and judged now; the real table needs facts that are only in the running game.

**21, step 2: the real table, only looked at (`CFG.table21`).** In the tape (chapter 30) the report's `table_21` gets the fields and methods of `app.CardGameManager`, `app.CardGameMaster` and a card with what they take, then every call of a round with the cards of that moment. **One round of the tape in a report is what step 3 waits for** (put the referee's cards on the table, and let the opponent do what the other player does).

**Endless Nightmare for two (`E.pair` and on, kind 97).** Until now it ended after round 5 with a second player.
- The host decides every way back and gives it a number (`hop`); both say once a second where they stand, the joiner's game goes along with the host's number. Choosing a line of the Nightmare tape counts for both; after that the host's word.
- While the numbers differ or somebody is on the way (`E.is_apart`), no flag, step, machine or wave's end of the other one is taken (`FG.on_message`, `F.receive`, `GS.receive`, `CFG.waves`, `hold_why`). When both are there, what is left of the old round is thrown away (`E.clean`). 45 s at the most.
- A joiner who starts the tape again is taken to the round being played. The other one leaves: the run goes on alone (before: it ended). Not ready or an older build: ends after round 5, a line says so.
- Round 6 is the fat Molded and round 26 the scissors Jack with two: neither Marguerite was ever seen as a copy.
- The scoreboard has a row for each. A kill is whose shot was the last (`CFG.pvoice.killed`); bombs and traps count for nobody.
- **Guesses:** that the joiner's level takes the jump like the host's; that the copies keep coming out after it; that `650_EnemyCheck_Activate` can be held back like the ends of waves 1 to 4 (if not, the joiner sees the results for a moment first).

**The talk at the 21 table (`c07e25_02` to `_99`)** is each game's own now ("own"): it was started by hand in the other game, 12 to 37 s off.

**Items taken while I load (`items.wait_for_load`).** READ, not from a report: the message was handled in the middle of the load, the item was not found, and every load empties the list of what to look for again, so both had it. Now it waits until 2 s after my load. Not when their game loaded after they took it, or after a shared Retry: then the item is back for them too, and mine stays.

**A load that does not end (`loading_gate.stuck_log[].more`):** after 40 s the report now has the last scene, the story steps, the other game's chapter and whether it loads, and every yes of `app.GameManager`. For the end of Daughters.

**Why alpha 93 did not come out at first.** `test_card_lobby` failed 3 of 3 on GitHub and passed here, on look 99 of 100: a changed rank card went from player 3 to player 2 in two rounds of 5 s, and the test waits 10 s. The host now passes a changed card on at once, as it does with passes (`engine.cpp`, `card_heard`); 5 s. The failed job was started again as it was, without this change, and came through. In that run another test failed twice by chance: `core_tests.cpp:5945` (the recording's "mark"), NOT looked at yet.

**Tests:** `tools/lua_13137_duel.py`: 40 games between two copies with 15 % of the messages lost and doubled; the rules; leaving; the items. `tools/lua_13122_endless.py`: two games side by side in the made-up level.
**Look at first:** both on the title, both choose Versus Mode. Do H, J, K and the numbers do anything to the game's own menu behind it? Does the game's menu react to Enter while the table is open? Endless with two: does the joiner come along into round 6, and do Molded come out for both? In the report: `endless` (`hop` the same in both? `apart`? `lines`), `versus_21`, `table_21`, and `came_while_loading` in the item part.

## 13.136 (29 Dec 2026): the item box takes turns, crate items are shared again, and the launcher

Released as v0.13 alpha 93 (29 Dec; it came out at the second start of the job, see 13.137) with 13.135: the testers need a release to play it. **NOT run in a game** before that. The owner's answers: "The other person should wait for the item box, crate items should be shared, yes build the necessary changes", and an update check "every time the hook stops or someone closes down the game", with "a warning while making a bug report to say you are not on the most recent version".

**Item box (`CFG.ibox`, kind 37, "w|rank|1 or 0|knew|n")**
- There WAS a wait since 12.154 (`CFG.mlock.box`, by the pause note); the review had missed it. Read, three holes: it ended before the changes were in the other box (whoever opened theirs at once still saw the taken item); players 3 and 4 never heard it; two who opened in the same moment were both let in.
- Now: the box alone is refused while somebody is at theirs, and until their changes are in mine (8 s at the most). It goes to everybody. Nothing heard for 8 s = they are gone.
- **Not closed by force:** two boxes opened in the same moment both open; one of the two gets a red line, "please close yours and wait". The game's call that shuts the box is not known: the report lists the names (`item_box.turn.closers`). With a name like `forceCloseItemBoxMenu` in it, the next build can do it.
- **The wait stands on the hooks of `CFG.mlock`, never proven to be what the game asks for the box.** `item_box.turn.counts.held` above 0 while somebody waits = it holds.

**Crates (`items.crate_own`)**
- One item for everybody: whoever picks it up takes it from the others, and a line says "X took what was in the crate" within 8 m. This undoes 13.76 ("crates dont have any items for me"); `items.CRATE_EACH = true` brings that back.
- Still each player's own: fuel, knives, handguns, and the boxes of Ethan Must Die (half the supplies for two otherwise). Both players need this build, else the one with the older one keeps theirs.
- Two who pick up in the same tenth of a second still both get it.

**Launcher**
- `src/update_ask.hpp`: a look for an update 3 s after Stop or after RE7 closes, at most one a minute. What is there is offered once for each version, only with no session and no game running, and never installed without a yes. The box in Updates switches all of it off.
- "Report a bug" has a line about the version, red when there is a newer one; the report's first lines say the same.
- One launcher a folder: a second start brings the first window to the front. A second launcher in another folder may run, but not on the same RE7 folder.
- Closing the window asks first while somebody is connected or the game sends; an update offered in a session says that it ends the session.
- Windows shutting down: settings, card, log and the recording are kept.

**Tests:** `tools/lua_13135_messages.py` (turns with two and three games), `tools/lua_1315.py` (crates), `test_update_ask`. SEEN with the zig launcher under Wine: the second start, the bug window (newest, and red with a made-up newer version), the offer once and not again, the look after a stand-in re7.exe closed.
**NOT tried:** everything in RE7; the question on closing and the end of Windows (they need a running session).
**Look at first:** both players at the item box, one straight after the other; a crate broken by one and picked up by the other.

## 13.135 (29 Dec 2026): the code review: messages that got lost, and six smaller faults

Released with 13.136 as v0.13 alpha 93, **NOT run in a game** (no PC at hand). All of it was found by reading, none of it comes from a report. The whole review, the ideas for the bug list and the plans: `docs/REVIEW_2026-12-29.md`.

| What | Proven how | Changed |
|---|---|---|
| **Messages lost while a game stands still in a load.** The launcher confirms a message at once, then kept only the newest 64 for the game. A gun's moving parts alone are up to 36 a second: two seconds without a read pushed doors, items and story steps out, for good, uncounted. **How often it happened in real play is NOT known** | read; `test_inbox`, `test_frozen_game` (two launchers, 200 messages while one game reads nothing: all arrive, in order) | the script says how far it has read (`got`, `gotep` in `re7mp_msg_out.json`), only that is thrown away; the file still holds 64, the oldest unread first (`src/inbox.hpp`). Kinds 51, 62, 65 are left out first when older than 4 s (`late` in `CFG.mp.ROUTES`). An older script or launcher on this PC works as before |
| **The script's own outbox kept 32**: more than that between two writes and the oldest never left | read; `tools/lua_13135_messages.py` | one leaves only after 1 s in the file; 16 are kept in quiet play (a smaller file); a failed write is tried again |
| **The shared item box cut its message at 180 letters**: about nine kinds of item changed in one visit and the last ones never reached the other box, or came as "+1" instead of "+10" | read; same test | as many messages as it takes (`CFG.ibox.tell`) |
| **A friend on the title screen locked the other player out of every door and item.** "GUI_menu" is the title's own menu, and it was told like the pause menu, every 2 s | the line was seen on 26 Dec (13.9995), the rest is read | nothing is told from the title or obeyed for it (`CFG.mlock`) |
| Update that fails at the last step put back `.old`, which may be the launcher of the update before, or nothing | read; test | the one that ran a moment ago comes back; the last step is tried for 3 s too (a virus scanner looks at the new file) |
| An update was installed without a check that it arrived whole | read; test | compared with GitHub's own SHA-256; no checksum given = as before |
| A save received on a full disk could get its real name although it was cut short | read | the file is closed and checked first (`write_save_file`, `CoopManifest::save`) |
| `%d` with a fraction throws in Lua 5.4; balancing makes health a fraction: enemy tags, the boss pool's note, the friend's page | read | whole numbers |
| Players 3 and 4: the left hand's hold always played over the left hand's move (`a and nil or b` is always b) | read | written the right way round. LOOK at it: it was never seen right |
| A box in the story panel was there twice (same id); game files are opened by their wide name on Windows (a game folder with foreign letters could not be written) | read | one box; `_wfopen` |

- **Not changed on purpose:** character voices (kind 95) for players 3 and 4: the voice is played where the FIRST other player stands; it needs a sender in the message first.
- **Tests:** the whole C++ suite (0 failures), the three script checks, `tools/lua_13135_messages.py` (new), the Windows launcher with zig.
- **Read in the next report:** `debug.json`, `message_inbox_poll.lost`: `exe` and `here` should be 0; `longest_outbox` above 32 = the old script would have lost messages here; `worthless_by_then` = old gun parts left out; `cut_at_180_letters_by_kind` names every message that was too long.
- **NOT tried:** everything, in a game. Look first at: doors and items used by one player while the other loads; a big item box visit; one player at the title while the other plays.

## 13.134 (29 Dec 2026): nobody else can use the creator's name

Released as v0.13 alpha 92 (29 Dec), with 13.129 to 13.133. The owner: "but anyone could use my name in the name section, shall we just make it so that it uses their steam name?", and yes to both.

- **Steam names:** over Steam they were used already (13.9994, `my_name`), the name box is only there for an IP address and splitscreen. New: the rank card shows that name too. A Steam name can be changed to anything, so it proves nothing by itself.
- **The name is kept free** (`creators_name`, `creator_pass.hpp`; `fair_name` in `engine.cpp`): the creator's name, or one made to look like it (capitals, signs, 1 for i, letters of other alphabets, something around it, one letter different), is shown as "Player" unless that player's pass is good for the Steam ID the link reports. In the lobby list, the name tags, the team's health and the chat of 3 and 4. The first half of the name alone is free: many people have it.
- **By every receiver for itself.** Somebody with an older launcher still shows what was sent. The one who does it gets a line in their log, their game goes on as always.
- **When the pass comes** the real name is put back at once and passed on. FOUND by a test: without that a third player went on seeing "Player".
- **Over an IP address and in splitscreen nobody can be checked:** the creator is "Player" there too when using that name.
- **Tests:** `test_fair_names` (three launchers; with the variable RE7MP_TEST_PASS the good way, needs the private key). The card tests now run in the whole suite too, so before every release; they did not until now.
- **NOT tried:** real players.

## 13.133 (29 Dec 2026): the creator's own card

Pushed, NOT released. The owner: "I should have a special one, me being the creator and all that". Launcher only.

- **What it is:** "Creator" instead of a rank, a gold star before the name, the finish "Master tape" (nobody else has it or sees it in the list), and every sticker, finish and picture unlocked. Badges and points stay honest.
- **How it is known** (`src/creator_pass.hpp`, `.cpp`): `re7mp_creator.txt` beside the launcher holds a signature (ECDSA P-256) over the account's Steam ID. The others get it as launcher message 65010 with the cards and check it against the ID the Steam link itself reports: a copied file is worth nothing on another account. A Master tape without a good pass is shown plain. No Steam ID and no private key are in the repository; the key is with the owner only.
- **Its limits:** over an IP address (Radmin) and in splitscreen there is no Steam ID to check: only the creator sees it there. Somebody who changes their own launcher can show themselves anything, but only to themselves.
- **SEEN** in the preview with the real pass (own card, lobby). **Tests:** `RE7MP_ONLY_CARD=1 re7mp_tests` (a good pass, on another account, changed, through three launchers). The zig build works.
- **NOT tried:** a second real launcher that sees it over Steam.

## 13.132 (29 Dec 2026): photos of the characters as rewards, instead of the drawn figures

Pushed, NOT released. The owner: "just use pictures that you screenshot in the game", "do it for every model that we let them use as a character so they can use it as a reward", "use outside the trailer to photograph".

- **24 photos** (`data/portraits/<key>.jpg`, 512 x 512, 1.1 MB in all), each character of the Character page and the three locked Molded, taken in one private test copy in front of the trailer (`private-tests/twin`: `studio.py`, `studio.lua`, `cast.sh`, `crop.py`). In the exe as resources 201 to 224, in the order of `pictures()` (`rank_card.hpp`): a new character needs a photo, a line there and one in `app.rc` (a test asks for the line).
- **Fourth tab "Pictures":** unlocked by points, Ethan 0 to fat Molded 34. The chosen one is between the reels, for everybody in the lobby. It no longer follows "Play as". A very small one shows only the face.
- **The Character page** shows the photos too; a player's own picture (folder "portraits") still comes first, on their own screen.
- **Until now the launcher carried no pictures of the game** (it did carry the character models). This is the owner's decision.
- The drawn figures of 13.131 are gone. The card's line and file have the picture's key where the figure was.
- **The zig build works** with 13.129 to 13.132 and was looked at in the preview.
- **NOT tried:** a new launcher among real players, RE7 with this build in play.

## 13.131 (29 Dec 2026): what points unlock: finishes, stickers; and the character's figure

Pushed, NOT released. The owner: "add special tape colours and stickers that unlock with points, maybe a cutout of characters for showing selected characters". Launcher only (in the script just the build number).

- **Third tab "Extras"** on the Rank card page. Finishes over the plastic: Static 3, Clear 5, Rust 8, Wood 12, Mold 16, Gold 28 points. Stickers on the label: Key 1, Bandage 3, Crow 5, Fly 8, Hand 10, Lantern 13, Saw 16, Skull 20, Crown 28. Lists in `rank_card.hpp`: their numbers are saved and sent, so only add at the end.
- **The figure** between the reels: "Play as" of the Character page, for everybody, no points. Drawn from shapes in `src/gui_extras.inl` (25 of them); no picture of the game is in the program or sent. A player's own picture (folder "portraits") takes its place on their own screen only.
- **To the others:** `.finish.sticker.character` behind the colours in the card's line. The receiver leaves out what their rank cannot have and what it does not know. Launchers of 13.129 and 13.130 (never released) show such a card as the plain tape.
- A label's line is 72 bytes at the most now (24 characters, but 18 emojis).
- The lobby says the rank without "Joined /" in front (a sticker needs the room). The reels turn only while the launcher is the window in front: 6.8 % of one core with four tapes, 0.0 % behind another window.
- **SEEN** in the preview: all figures, finishes and stickers, a locked one refused, the lobby. **Tests:** `RE7MP_ONLY_CARD=1 re7mp_tests`.
- **NOT tried:** a figure from an own picture, real players, RE7. (The zig build: done with 13.132.)

## 13.130 (29 Dec 2026): badges count only what the launcher saw, and a witness mark

Pushed, NOT released. The owner: "how are we gonna make sure people earn it? surely they can cheat it", and yes to both of these. Not run in RE7.

- **Live check** (`RankCard::watch`, `src/rank_card.hpp`): the script writes the round and the part of the run as they are now (`live` in `re7mp_badges_out.json`). The launcher looks once a second and counts only with RE7 running:
  - endless: rounds one after the other, 20 s each at least; a boss needs the launcher open from two rounds before it until the next round;
  - main game: 6 of 8 parts ended with the other player's link up (by the launcher's own link, 60 s of a gap allowed), the ending among them, 45 minutes together. Kept with the card (`runs`), so it may take days and many starts;
  - speedruns: 70 % of the clock went by here. Times from before are taken over once, unwatched.
  What is finished and does not count gets a line in the launcher's log with the reason.
- **Witness mark:** launcher message 65009 (`kMsgWitness`), ask and yes, every 10 s for half an hour. A launcher says yes only to what it saw end itself. A green tick on the badge, `*` behind its key in the card's line (13.129 drops such a key). Story and speedrun badges only: endless is for one player, and hours cannot be confirmed by one session. Only host and joiner confirm each other, not two joiners.
- **What it does not stop:** a changed launcher or script (it can write the marks too), trainers, two friends together, a new card with an edited speedrun file. Do not sell it as more.
- **SEEN** in the launcher's preview: a file with round 27 gives nothing and says why; 19 to 22 with 21 s each gives "Snip"; the ticks.
- **Tests:** `RE7MP_ONLY_CARD=1 re7mp_tests` (honest and cheated ways, restarts, a link gap, the witness between three launchers), `tools/lua_13129_badges.py`. Full C++ suite: all passed.
- **NOT tried:** a real round, a real ending, two real launchers. The 20 s, 45 min and 70 % are guesses on the safe side. A run begun before this build has no parts seen: it needs 6 from now on.
- **Private lobby simulator:** "host's other player is Ann" and "play on as a pair" fail now and then: they read a file once, sometimes while it is written. 12 of 12 passed afterwards, old build and new.
- **Read next:** the launcher log ("is not counted", "gives no badge", "Badge earned", "is witnessed now"); `badges` in debug.json.

## 13.129 (29 Dec 2026): badges, rank card, own cassettes

Pushed, NOT released. The owner: "name badges to show like ranks", "customise the cassette tapes and let people save customised tapes". Plan and rules: `docs/BADGES.md`, approved by the owner. NOT run in RE7 and not with two real players.

- **Launcher:** page "Rank card" (`src/gui_card.inl`), tabs Badges (16, three can be worn, five ranks) and Cassette (four colours, a line of 24 characters, 12 saved tapes). The lobby's tapes have each player's colours, line, rank and badges; a click on one shows that player's card. "Show the other players' tapes" off: plain ones (`other_tapes=0` in re7mp.ini). The slots are 14 taller, Start 8 lower in height.
- **What a badge is worth** is decided in `src/rank_card.hpp` only, from facts: `re7mp_badges_out.json` (script, `CFG.badges`: highest endless round, finished runs), `re7mp/speedrun.json`, and the launcher's own clock (link up and game hooked, not with Ethan's friend).
- **Kept** in `re7mp_card.json` beside re7mp.ini, with a checksum and a `.bak`. It can be cheated, on purpose no more than that.
- **To the others:** launcher message 65008 (`kMsgCard`), by the rules of the hours (13.88): only the host speaks for others, at most once a second, else every 30 s; a change is there within 5 s. PROVEN in the code: a script without a handler drops a kind it does not know, so an older launcher is safe.
- **Changed in `CFG.runs`:** `with` (parts played together) no longer counts Ethan's friend.
- **SEEN** in the real launcher window (preview, made-up lobby, 100 % and 150 %, dark and light): earning from a facts file while it is open, wearing (a fourth and an unearned one refused), a tape changed, saved, used, and there after a restart, another player's card. At 200 % and more Windows allows no row as tall as the tapes (255 pixels): they are drawn smaller there.
- **Tests:** `RE7MP_ONLY_CARD=1 re7mp_tests` (conditions, damaged and edited file, bad messages, three launchers of which one has no card), `tools/lua_13129_badges.py`. Full C++ suite: one failure, a real one (the tapes' height at 200 %), fixed; its group passed afterwards, the whole suite was not run again. Private lobby simulator: 113 of 115 in the first run (two checks that read a file once), 115 of 115 in the second, as the old build beside it.
- **NOT tried:** the end of a real main game (does `CFG.srun.me.k` become 8, is the run still there: it is only code), a real endless round, real Steam, an old launcher for real, splitscreen, the colour window ("More..."), the zig build.
- **Read next:** `badges` in debug.json (`round`, `runs`, `last_error`), the launcher log's "Badge earned".

## 13.128 (29 Dec 2026): the owner's list: Guest House and Local Coop, first round

Released as v0.13 alpha 91 (29 Dec), with 13.121 to 13.127. NOT played by two. Three subagents read the code for all 14 + 4 points; changed is only what has a cause in the code.

**Changed**
- **Axe in the Mia fight:** each player's own (`items.is_personal`, id `HandAxe`; the id is taken from the BioRand list, look for "took HandAxe"). It was first come, first served on purpose.
- **Axe in Mia's neck** (joiner): was taken away 5 s later whenever she read as alive; now only when she has moved 1 m (`H.neck_moved`).
- **"Mia rise sometimes forces incorrectly":** lying there after the knife she is still in the hold `..._Finish_EM:FinishSuccess`; the host coming back told it as a new one. Not told again once it was, until a Retry. LIKELY the complaint.
- **Wet clothes after a Retry:** a load forgot the darkened materials without giving the colour back. That a body lives through a Retry is a guess.
- **Fridge:** its machine not found at the first look was "never"; asked again every 5 s. LIKELY.
- **Bolt cutters at the jail door:** clips of sm0316 no longer wait 0.3 s. LIKELY.
- **Splitscreen echo** (`CFG.localcoop.hush`): players 2 to 4 have voices and music off within 15 m of player 1, and everything off while both are in the same film or scene; weapons and steps stay. The sound engine's mute switches, never the saved volumes. Box in the script's menu, on by default (`local_one_voice`). SEEN in one running copy: the switches go on and off and are given back. **Nobody has listened to it**: which switch carries grunts, phone calls and film sound is not known.

**Looked at, not changed (each needs one thing from a session)**
- Chainsaw door does not break / she stands idle, the saw floats: the lines "Mia saws through", "no door or wall is known near her here", "her half ... is not on". 13.9999 changed all of it and it was never seen.
- Saw and wood chip behind her hands: `ewpn.grip` counts, and which player sees it (13.9999 only covers the joiner).
- Knocking during the stabbing: the time of "the knocking: started here for the other player" against "Mia's third part".
- Mia's driver licence: the line "you picked up ..."; without one it is an object to look at, not an item.
- Mia / Pete a step too high: which scene, who, in whose game.
- Ladder at an angle: `low_body.lean` (`most` near 0 = the tilt is never sent).
- The breaking ladder: DECIDED by the owner (29 Dec): only the one on it falls, as it is now; the other sees it. In general: "I dont like having to force things ... I like the individuality of it". Show it to the other player rather than force them; ask the owner before a new force.
- Cutscene delay in splitscreen: 0.6 s near, 1.1 s far, from `SHORT_SETTLE_S` and `LEVEL_WAIT_S`; shorter risks a scene played twice.
- Load and end of game together: a manual Load is not shared (a guess, from a search); Retry and Continue are.

**Tests:** `tools/lua_13128_onevoice.py`. `tools/lua_1397_house.py` fails since before this build (stale).

## 13.127 (29 Dec 2026): endless Nightmare: why the mutated Marguerite fell, and the fix

Pushed, NOT released.

- **PROVEN:** with the player in the far west room (-33.8, 16.5) the game takes away the floor of the rooms in the east (-18, 17). Whoever stands there falls at once: 7 of 7 there with the far west, never from three other places. Not her speed (she fell at x1.0 too), not the hole mode. The game puts its own Molded aside when they are far away; it does not know a boss brought in from outside.
- **Changed** (`M.no_floor`, both Marguerites, every frame): off the ground, 0.4 m under the last floor, and the map of ways has a floor there: she is brought to within 9 m of the player. SEEN: 5 of 5, 0.45 m of a drop, `M.rescue` not needed. Putting her somewhere needs `MovementController.warp()` as well as the character controller's, or she goes on falling from the old place.
- **For anybody who brings enemies into a level:** the floor is only there around the player.
- **NOT tried:** the first Marguerite in that place; Nightmare's own Jacks (not looked at: do they fall too?).
- **Read next:** `endless.marguerite.carried`; the lines "the floor was gone at".

## 13.126 (29 Dec 2026): endless Nightmare: the mutated Marguerite's last phase is certain, she gets off edges

Pushed, NOT released. The owner: "maybe we can force trigger her last phase at like 20000 health?"

- **Last phase** (on all fours, `Em3600Think` mode 5): by itself it begins at `LastModeHealthRate` (0.25, here 0.2) and only out of mode 0 (`Goal.Last.precondition`), so not while she waited for a hole. Now it is set at 20 % at the latest, out of any mode. SEEN: set from mode 8 at 19500. It was also seen to begin by itself somewhere between 26000 and 22000; why above 20 % is not known.
- **Correction to 13.125:** she does not fall because of the hole mode; `Em3600ActionController.fallLongTime` switches it on AFTER she fell. WHY she falls through the floor is not known. Her 90 s warp timer (`WarpTimeSec`) is off now, and she still fell twice in 113 s of her normal phase (at -17.9, 16.5 and -15.3, 17.6); not once in 3 minutes of the last one. Both times `M.rescue` put her back. The x1.6 speed was not tried as the cause.
- **Edges** (`M.unhook`, both Marguerites): on all fours she hung on the furniture for as long as the player stood still (wanted 13 to 18 m a second, did 0.08). 1.2 s on one spot while she is on her way: on to the next corner.
- **A boss with her plain health:** seen after a test jump: 15000 instead of 100000, because her spawn point still had the mark of the visit before. The boss's mark is checked against her real number now.
- **SEEN, one copy, no player at the keyboard:** my character moved to another place every 9 s, 113 s of the normal and 3 minutes of the last phase; she died, the wave let go of her and its last rush came.
- **NOT tried:** a whole fight by a person with this script.
- **Read next:** `endless.marguerite`: `last_phase`, `unhooked`, `rescued`.

## 13.125 (29 Dec 2026): endless Nightmare: the mutated Marguerite does not get lost any more

Pushed, NOT released. The owner, in round 26 with 37961 of her health left: "bro where is she".

- **SEEN:** she was 570 m under the basement, alive, still falling: the round could never have ended. Her goal was `NearAppear` (`Em3600Think.CurrentMode` 8): the greenhouse's "hide and come out of a hole", which looks for the nearest hole (`MotherHoleInfo.getNearSelectTypeHole`). There is none here. Why she fell is NOT proven (that goal, or x1.6 speed).
- **Changed:** the modes that need holes or wall points (1 wall, 2 sneak, 3 generate, 4 escape, 8) are turned back to 0, twice a second. And for both Marguerites (`M.rescue`): below y -12, or 6 s where no way leads to the player, she is put on the way to the player, up to 9 m off.
- **SEEN in the same fight:** put back twice, one mode refused, then she fought on, went into her last phase (mode 5, left alone: on all fours, a grab for about 500 that ended by itself) and died.
- **NOT tried:** a round 26 from its start with this script; the rescue of the first Marguerite.
- **Read next:** `endless.marguerite`: `rescued`, `modes_refused`; the lines "put back at".

## 13.124 (29 Dec 2026): endless Nightmare: both Marguerites, boss bars

Pushed, NOT released. The owner played these rounds in the test copy while they were made, every number below is from their fights. The code: `CFG.endless.M`, its comments say what each part is for.

- **Round 6, Marguerite with the lantern:** comes in by the back door (`sm9222_BackEntranceDoor01B`), runs up and throws you down once, then walks for 25 s and sends a flying insect and a swarm, then runs again. Shot down to 1 health: counts as a kill, one last throw, she runs to the back door and is gone (the old house's own `Goal.PatrolEvacuate`). 13500 health.
- **Round 26, the mutated one:** her Ethan Must Die mood (`OmakeMode`), so she needs none of the greenhouse. 100000 health, every hit x2.3, all her clips x1.6 (the owner's numbers, after six fights). She dies by herself; the wave is told 10 s later (`IsAlive` off, `IsCompleted` on: `requestKill` does nothing for one that is dead already, SEEN: the wave waited for more than a minute).
- **Boss bars** for all boss rounds, the place and look of the story's boss bar (its box in the launcher counts), gone with the round.
- **How an enemy of the main game gets into this level:** every one is a small scene of its own (`Install_Active_Root/LoadEnemyScene/EmXXXX`), here too, switched off. Switch it on, wait 5 s, give the body to the wave's `EnemyPool` (`pickupInstanceAndInfo`), let a spawn point the wave does not use ask for it (`UnitAlias`), and let that point answer to a tag of the wave.
- **Learned the hard way (each one SEEN):**
  - **`List:Add(object)` on one of the game's lists from Lua hangs the game for good** (29 Dec; 13.86 said the same of the pool's list). Look for the game's own method that adds.
  - Pathfinding: `NavigationSurface.MapName` must be the level's ("" here). A path's corners are 0 until `PathInfo.createTraceLine()`, and only `get_PathPointCount` of them are real.
  - Molded spawn points are inside walls: nobody else may begin there.
  - Marguerite without an `Em3100SpawnManager` stands in her "send" gesture for good. One is made; its own `<doStart>b__20_0` takes the insects' points (their option needs `IsUseMother`).
  - Her insects fly by a map of the air (`BugEnemyMap`) that is not here: they are led along the floor's path, from inside the game's own turn (from the frame callback the swarm jumped back).
  - Her throw never ends here: the clip starts again at frame 290. `endGrapple` alone is not enough, `Em3100Order.resetThinkAndAction` ends the goal. Setting a mood does not.
  - Her speed: the difficulty's `AnimationSpeedRate` moved the Molded, not her. `Motion.PlaySpeed` is put back by her own update in every frame: it is set in `UpdateMotion`, right before it is used (SEEN: up to 2.9 m/s instead of 1.5).
  - Mood 1 (main house) kills with one grab and drops the lantern: not used. She runs in mood 6 when `PatrolParam.ThreashouldHPDash` is raised (it is a file the old house reads too: put back afterwards).
- **SEEN, start to end, the owner fighting:** round 6 with the script as it is (only the 25 s and the round 26 speed came after), her throws, her insects, the run to the door; round 6 into 7 and round 26 into 27, everything put away; no errors.
- **Frame time:** 0.055 to 0.07 ms a frame with a boss, her insects and the drawing (one copy).
- **NOT tried:** her nudge off a wall (`nudged`; it was made because she once hung on one, and was not needed since); 25 s between her runs; a second round 6 in one session (round 31); the way from round 1 to 26 in one go (the rounds were jumped to); splitscreen; a second player; whether Endless is still beatable with 100000 without late upgrades.
- **Tests:** `tools/lua_13122_endless.py` (a level where she cannot be brought in: the round goes on without her; the numbers of round 26). The fights themselves cannot be tested there.
- **Read next:** `endless.marguerite` (step, out, grabs, fled, threw, left, gone, nudged, insects_freed, given_up) and `endless.lines`.

## 13.123 (29 Dec 2026): endless Nightmare: a line in the game's own menu, boss rounds, harder rounds

Pushed, NOT released. All asked for by the owner while 13.122 was made. Still one player. Plan: `ENDLESS.md`.

- **Menu:** "Play Endless Nightmare" stands under "Play Night Terror" on the Nightmare tape, with words of its own at the bottom. It replaces the box and the setting of 13.122 (the box comes back only if the line cannot be added: `menu_refused`). How: the tape list (`app.Cp7MainMenu`) shows `Cp7MainMenuFootage.SubList`; kind 4 (the Survival of "21") is put in after Night Terror, `getStep` answers "new game" for it on the Nightmare tape. `onOpenUpdate` never reaches a hook; `updateStepMain` / `updateStepSub` do. "Play Nightmare" and "Play Night Terror" switch endless off. The words are English in every language.
- **Boss rounds** (`CFG.endless.SPECIAL`), each the first round of a pass: 11 fat Molded (wave 1; the fat ones answer to the slow ones' tags), 16 Jack (wave 2), 21 the scissors Jack (wave 5); after 16 and 21 it goes back to wave 2 as rounds 17 and 22. They come again from round 36 on, tougher. **6 and 26 (the two Marguerites) are ordinary rounds:** they are not loaded in this level. Lead: the folders `Install_Active_Root/LoadEnemyScene/Em3100` and `Em3600` DO exist here, switched off (SEEN); whether switching one on gives a body that can walk and fight in the basement is not tried.
- **Harder:** from round 6 the Molded have 4 % more health a round (double at the most, round 30), every enemy's hit takes 2 % more (x1.5 at the most). A boss has x1.3 / 1.5 / 1.75, always 0.25 above the rounds around it. Jacks in ordinary rounds keep their own health. Hits go through `DamageRate` of the difficulty and are put back when the run ends; while the balancing is on that number is left to it.
- **Frame time** (the owner: "dont make the difficulty check destroy the fps"): the level is searched once a wave, then only the wave's own spawn points are asked, twice a second. MEASURED with one copy: 0.03 ms a frame with everything and the drawing, 0.005 ms in Nightmare with it off. NOT measured in splitscreen.
- **Downs:** held to the end by a Molded the health never reads 0; the game over counts now too.
- **SEEN in one running copy:** the line, chosen, starts an endless run; tape 21's lines and the ordinary Nightmare are as before; round 5 to 6; round 11 to its end and 12; 16 to 17; 21 to 22; the health numbers in the enemies; the hits back to the game's own after leaving.
- **A trap in the test:** the kill script asked for the death action of a fat one that still had health: it was put away "alive" and the round hung. With real deaths it does not. Whether something in the game can do the same is not known: if a round never ends, look for a spawn point with `IsAlive` and no body.
- **NOT tried:** real play, so whether the numbers are fun is a guess; rounds past 22 in one go; Night Terror's difficulty with it; a locked Night Terror line; other languages; splitscreen; BioRand.
- **Tests:** `tools/lua_13122_endless.py` (boss rounds, levels, the scoreboard; not the menu).
- **Read next:** `endless` in debug.json: `lines`, `boss`, `last_health`, `hits`, `menu_line`.

## 13.122 (29 Dec 2026): endless Nightmare, version one: one player, a round counter, off by default

Pushed, NOT released. The owner: "Build version one: one-player loop with a round counter in the mod, off by default, not released". Plan and measurements: `ENDLESS.md`.

- **What it does** (`CFG.endless`): box in the in-game menu, "Endless Nightmare (experimental)", setting `endless_nightmare`, never shipped as a default (`NEVER_SHIP`). Rounds 1 to 5 are the game's own waves, untouched. When the last of wave 5 are dead the level goes back to wave 1 as round 6, without a load. "ROUND n" stands top left (under the speedrun clock), also on the results page after a death. The waves do NOT get harder yet.
- **How:** at step 100 (the tutorial) the objects of the waves are looked at, twice, 2 s apart, until both looks agree (145 of them). At the end of wave 5: the waves' flags off, those objects put back and their scripts started again, `CurrentWaveState` = 1, 0.5 s later the main script to 200. On every later visit the wave's spawn points are signed up again. If the main script stays at 600 or more it is asked 3 times, then left alone.
- **Not endless:** a real second player seen in this run (the story sharing only knows forward), being down or dead, the box ticked after wave 1 began (it says so on the screen). Ethan's friend may be there. The box taken away in the middle: this pass is played to its end with its enemies, then the normal results.
- **Two faults found by trying it in the game, both fixed:** (1) `650_EnemyCheck_Activate` comes on and the main script is at 700 within the same quarter of a second, so the first version went to the results: now a look every 0.03 s in step 650, and 700 straight after 650 counts too. (2) `state.role` is still "join" when a player who joined somebody the last time is alone: the test is now whether a real second player was seen.
- **Scoreboard** (the owner: "a leaderboard for how many down, kills and total scrap spent like cod zombies"): kills, downs and scrap spent under the round, one row for each player (one for now: `E.scores`). Kills are the game's own list (`app.Telemetry.deadStatesCHP73`, the one the results page counts, emptied when the level starts). Scrap spent is what `subJunkParts` takes: traps, crafting and upgrades all go through it (read in re7.exe), the level's own reductions are left out.
- **SEEN in one running copy** (13.122, alone): jumped to wave 5, its real end, back to wave 1 as round 6, then rounds 6 to 10 with their enemies and last rushes by themselves, and at the end of round 10 back again to round 11. 0 errors, no load. A death: the results page came, its kill count (2) and the scoreboard's were the same, 1 down, 300 scrap spent (taken by calling `subJunkParts`; no trap was bought by hand).
- **Tests:** `tools/lua_13122_endless.py` (a made-up level, 26 cases).
- **NOT tried:** real play (in the test the Molded and Jacks were killed by script, the rushes called early, wave 5 of the first pass was jumped to), traps / workbench / doors after a way back, dying in a later round, a run with Ethan's friend, Night Terror, more than two ways back, the game's score and rewards over many rounds.
- **Read next:** `endless` in debug.json: `lines` (every way back and every signing up), `round`, `step`, `last_error`.

## 13.121 (29 Dec 2026): Ethan's friend walks your path, sees walls, looks after himself, takes real damage

NOT released. By Claude D. The owner cannot playtest with a second player yet and wants the friend better: "walking and fighting"; then "he doesnt move smoothly, he jolts forward" and "we need him to avoid enemies going for him too and make actual damage rather than making him drain health just being around them". Almost all in `addons/friend.lua`.

| What | Before | Now |
|---|---|---|
| Walk (`CFG.friend.walk`) | the launcher moved him straight to you, through walls | from point to point of the way you walked; aside when you walk into him; F5 and being down hold him still |
| Jolting | he moved with each launcher message: about 8 a second in the test copy, 24 cm at a time | every frame (`W.frame`, called by `update_remote` through `B.each_frame`), speed eased and matched to yours |
| Walls | "line of sight ignored" | `FT.sees`: `CFG.aim.eye.blocked` to head, chest, low; "cannot tell" counts as seen |
| Targets | only enemies within 5 m of YOU | also within 3.5 m of him, or one that hit him in the last 4 s; an attacking one first |
| Avoiding | none, he blocked | an enemy within 2.5 m that closes in or swings: he backs off, facing it, also while reloading, healing or without ammo |
| Damage | flat 8 % a hit | `AttackUserData.Damage` x `AttackValueGain` x the difficulty's `DamageRate` (`K.power_of`), x 0.4 blocked; the menu's percentage only when unreadable |

- **Old fault, PROVEN: garage Jack could never hurt him.** `isNowAttacking` was false in all his swings (364 of 364). A shape with real damage (5 or more) now counts without it.
- **Launcher (`engine.cpp`), PROVEN in its log:** a message sent again because its ack was slow counted twice for him (Jack's first two hits). Now known by session and id, as real players' launchers do.
- **SEEN in one running copy (save 3, `private-tests/twin/solo.py`):** round corners with no wall crossed where the straight line was blocked; at 1.8 m/s his drawn speed stays at 1.6 to 1.8 on the straight parts; shot garage Jack from 10000 to 2943; with no ammo he backed off 17 times in 38 s, Jack never nearer than 1.6 m, no hit taken; held still beside Jack: 7 hits of 48 and 64 (blocked).
- **Left:** at a sharp corner he can still slow down or stop for a moment. The wall check also answers for the floor.
- **NOT tried:** Molded, stairs, ladders, the lift, doors shut between you, a scene's camera, a game over, a real play session; an enemy BEHIND A WALL was only tried in the stand-in; the repeat fix only by the build and its tests, not in a game.
- **Read next:** `health.friend.walks` (`counts`, `last_error`, `last_put_beside_you`) and `fights.strikes` (`real_damage`, `flat_damage`, `last_attack`).
- Tests: `tools/lua_1369_friend.py` (walls, corner, even walk, aside, stay, down, defence, avoiding, damage).

## 13.120 (29 Dec 2026): splitscreen: the keyboard and mouse can be shared, and a report has the right games

Released as v0.13 alpha 90 (29 Dec). The owner: "people might play with 2 monitors and a keyboard and mouse on one pc", and they want to test both sides alone with Alt+Tab.

- **Keyboard:** Start refused the keyboard for two players, and the launcher put the one keyboard player's game back in front within a second. Now "Keyboard and mouse" can be picked for several players (`local_pads_problem`); a controller still belongs to one. `keyboard_game_to_front` decides: a game whose player has the keyboard is left in front, a controller player's is not, and then it goes back to the keyboard game that was in front last. Windows gives the keyboard to one game only: the others stand still meanwhile.
- **Changed for the player:** picking the keyboard for player 2 no longer takes it away from player 1 (it was swapped before). Picking somebody's controller still swaps.
- **Bug report:** it always read the NORMAL game's folder, so every splitscreen report so far holds an older session's `debug.json`; and it waited for "the other player's launcher", which does not exist there. Now `local_report_copies`: the copies while splitscreen runs; with nothing running, whichever was played last. Player 1's files at the top, player 2's in `other player/`, 3 and 4 in `player 3/`, `player 4/`; the note says so.
- **SEEN** in the real launcher window with a test folder, no game running: both lists on the keyboard, the report with all copies' files. Tests: `RE7MP_ONLY_LOCAL=1 re7mp_tests`. Full C++ suite: all passed (names kept this time).
- **SEEN in two running games** (real launcher, one save, both on the keyboard): S and the mouse move only the game in front; real Alt+Tab changes over; the launcher leaves the window in front (5 s watched); a key held through the switch moves nobody afterwards; a report made meanwhile has both games' files, both 13.120. **RE7 locks the mouse in the front game's window (ClipCursor): clicking the other game does not work while playing, only Alt+Tab.**
- **A second Start while the first one's save question was open started every game twice** (four games; my test program's press, the mouse cannot do it): `do_local_start` refuses a second one now.
- **Rig:** the Claude app's own shell sees a stale private copy of HKCU ("nobody is signed in to Steam"): start the test launcher from the Terminal panel (`private-tests/local/startreal.ps1`).
- **NOT tried:** two monitors ("A screen each"), Alt+Tab with other windows open between the two games, the zig build.
- **Read next:** `local_coop.keyboard` is true in both players' debug.json.

## 13.119 (29 Dec 2026): the co-op save folder also works when RE7 was quicker than the script

Released as v0.13 alpha 89 (29 Dec), with the note about the saves below.

- **The fault** (reports 27 Dec 21:26 and 20261229-004244, both players, every start seen): `save_folder.state` = failed, "RE7 had already read its saves". REFramework runs the scripts once RE7's scene is there, 4 to 7 s after the start; on some PCs the list of saves is read by then. The script gave up, and co-op wrote into the single-player folder. On the owner's PC the script wins this race, so it was never seen there.
- **Changed** (`CFG.savedir`, `V.late`): at the title, when nothing is saved or loaded and no list is open, the folder is changed and RE7 reads its list again (`SaveService.updateSaveFileDetailTbl(User0)`, done when `SaveFileDetailUpdateRequest` is off). No time limit at the title. A game that begins first, or a list that does not come in 15 s: the old folder is put back, and the red warning as before. Splitscreen stays strict.
- **Launcher:** it read the script's answer once, in the second the game was hooked. Now once a second, and only a new answer is logged; `"waiting": true` = say nothing yet (`save_folder_answer`).
- **SEEN in one running copy** (test folders twinA -> twinB, armed by hand at the title, not a real late start): changed after 4.3 s, the autosave row was the other folder's, RE7 saved its settings only into the new folder, a save loaded from there and played; armed during a game it refused. The real save folders were identical before and after.
- **Tests:** `tools/lua_13119_folder.py` (12 cases, the fallbacks too); `RE7MP_ONLY_SAVES=1 re7mp_tests` (1 s).
- **Full C++ suite:** first run 2 checks failed (names not kept, other work ran beside it), second run of the same exe passed all. Not explained. The zig build was not tried here.
- **NOT seen:** a PC on which the script really comes too late; the launcher's new line with a real RE7; the splash of the title's Continue when the two folders differ.
- **SAY IT IN THE RELEASE NOTES:** who had this fault has the newest co-op saves in the SINGLE-PLAYER folder. With this build the Load list shows the co-op folder, so those saves seem gone. They are copied with Co-op saves > "Copy a single-player save here...".
- **Read next:** `save_folder`: `late`, `listed_after`, `late_took_s`, `late_held_by`, `why`.

## 13.118 (29 Dec 2026): a story step taken over without its flag was lost in the save

Released as v0.13 alpha 88 (29 Dec). Not run in a game: only simulated (`tools/lua_13118_steps.py`, which fails on 13.117).

- **The report** (20261229-004244, both on 13.117; host's clock about 1.5 s behind the joiner's): both played the lantern, the arm and the phone together, closed RE7, loaded, and the host's game wanted the lantern and the arm again.
- **PROVEN: RE7 does not save the step numbers.** `GameFlowFsmManager.getGameFlowFsmManagerData` only makes an empty list. After a load the steps are gone through again, each waits for ONE flag, and the first that is off is where the save stands.
- **How the flags got lost.** The joiner loaded a later save than the host. `CFG.match` pulled the host's c03_3 forward by number, and the host's list switched the flags of 700, 800 and 900 OFF at the joiner. Nobody had them any more. The host's save held `GetLantern` and `LongHandMargueriteBattleFinish` and loaded at 700. When the three came on, the number went 700, 800, 900 and straight to 1200, the next one missing.
- **Changed.** `FG.STEPS`: step -> flag for c01, c03_1 to c03_5, c04_1 to c04_3, read in the level files. (1) A part that is pulled gets the flags of the steps it passed (`M.passed`, `FG.steps_passed`), through the normal queue. (2) The host's list does not switch off flags of steps my own story has passed. (3) After a shared Retry, a fall back to exactly where the part was pulled from is pulled again after 30 s (12.166 still holds for what a player played themself).
- **A save that is broken already** mends itself: load it with the other player further on, wait for the pull, save at a recorder.
- **Left out of the table:** the birthday puzzle's inner steps, the choice, the last battle, `HelpOutEthanStart`, the DLCs and tapes. A pull there can still lose a flag.
- **NOT tried:** two copies; whether a passed step's flag starts something in the level that is long over (the flags of the normal sync come late in the same way).
- **Found, not changed:** co-op saves in their own folder failed for BOTH players at every start ("RE7 had already read its saves (16)" / "(8)"), as in the 27 Dec 21:26 report. `lua_1373_keypad.py` and `lua_1354_cake.py` fail, on 13.117 as well.
- **Read next:** `story_flags.events` ("was taken from ... to ...", "kept, my own story has passed them"), `counts.steps_passed`, `kept_passed`; after the next load, `story_flow` must start where they stopped.

## 13.117 (28 Dec 2026) = v0.13 alpha 87: the release build of 13.114 did not compile

Released with 13.110 to 13.116.

- Found by running `tools/build_windows_zig.sh` before the push: `save_stamp` in `coop_folder.cpp` called `std::to_string` on a file time, which zig's library counts in 128 bits ("ambiguous"). Visual Studio and g++ do not show it. Now cast to 64 bits; the text of the stamp is the same with Visual Studio.
- Checked: the zig build makes the exe, the C++ tests, the script checks, `lua_13114_runs.py`, `lua_13115_safeguard.py`.
- NOT tried: this exe on Windows, "Played on" in a real session with it, and all that the entries of 13.110 to 13.116 name as not seen.
- A launcher change is worth a zig build before it is called ready: `pip install ziglang`, works on Linux in a few minutes.
- Read next: the launcher log and `run_record` in debug.json when a save says "not tracked" and should not.

## 13.116 (28 Dec 2026): three Molded as locked characters

Step 3 of docs/UNLOCKS.md (what was measured and decided is there). Nobody can choose them yet; no rewards.

- Script: `molded` (Em4001: em4000 without a part; the name exists only in `CFG.load.KNOWN`), `molded_blade` (Em4000 with em4050), `molded_fat` (Em4200) in `CFG.who.LIST`. New fields: `others` (my own hands stay Ethan's, `CFG.myself.want`), `locked` (`set_choice` refuses it unless `CFG.who.open`; what another player says is always shown), `left` (`W.pick_joint` hangs the gun on L_Hand, `W.apply_grip` mirrors the grip).
- Launcher: `CharacterChoice::locked` says what it is earned for. The list shows "locked", the card a padlock; a click, the ini and `write_character_choice` refuse it.
- Seen in one running copy through the mod's own code (Ethan's friend as player two): all three made, right parts, gun in the right hand; idle, crouch, block, down follow Ethan's clips. NOT SEEN: a real second player, a gun raised to aim (the friend does not raise it as Ethan either), a two-handed weapon in the left hand.
- Known: crouching, the long arms put the hands on the floor and the gun up to 27 cm into it.
- They need loading by path (`CFG.load.on`, on by default). A player with an older version hears a name they do not know and sees Ethan.

## 13.115 (28 Dec 2026): a run cannot be made easier unnoticed, and nobody is flagged for nothing

Step 2 of docs/UNLOCKS.md. No rewards yet.

- How hard (`balance_options.hpp`, `balance_rank`): the highest preset a choice is at least as hard as in EVERY number: 0 none, 1 two players, 2 hard, 3 nightmare. "Both get every item" = 0. An update that changes a preset does not lower who had picked it (`balance_kept`, ini `balance_rank`). Written into re7mp_balance.json (`rank`).
- Script (`CFG.runs`): the run counts as the easiest balancing and difficulty really played. It goes down after 30 s of play on the easier one (`WAIT_S`), or 150 s altogether (`SUM_S`: going to and fro), with a warning on screen. Play: connected, control, no load, no menu, no cutscene. Not readable = the clock stands. The first 30 s of a run set it without a word. Kind 96: the host tells its rank. `with`: parts passed while connected.
- Launcher: asks before the host makes a tracked run easier (re7mp_run.json, told again every minute); "No" puts everything back.
- A NEW INSTALL HAD STARTED ON "CUSTOM" since 13.9994 (the numbers of 13.23, no extra supplies, rank 0): now "Two players". Who has "Custom" from that saved keeps it: they have to pick a preset themselves.
- Tested: `tools/lua_13115_safeguard.py` (40 cases, the script's real code), the C++ tests, the question in the preview (No and Yes). SEEN in one running copy with a pretend friend over the real link: the warning and its countdown, set back in time (nothing happened), lowered for good (counts as the easier one after 30 s, said once). NOT SEEN: two real players, the joiner's warning, a new game from its start.
- Read next: `run_record` in debug.json (`counts_as`, `balancing_now`, `warning`, `log`).

## 13.114 (28 Dec 2026): what a co-op save was played on, and the run's record

Step 1 of docs/UNLOCKS.md. No rewards, no safeguard yet.

- Script, `CFG.runs` (behind `CFG.srun`, whose look at the game it uses): a new game begins a record: id, parts passed, most players, seconds played on each balancing / difficulty. Only connected play with control counts; what cannot be read adds nothing. When RE7 has saved, `re7mp_saved.json` carries `bal`, `diff`, `run`, `slot`. A loaded save (`SaveDataManager.LoadSlotNo`) brings its record back.
- Launcher: `SavedInfo` in `coop_folder.hpp`. Noted for files written within 20 s of the message, with the file's own time (`stamp`): a file written or copied since is "not tracked". Given back in `re7mp_coop_labels.json` (`on`, `run`), shown in RE7's Load list and in the launcher's Co-op saves window ("Played on").
- Tested: `tools/lua_13114_runs.py` (the script's real code), the C++ tests, the window in the preview (`demo=1`, Saves, Co-op saves: made-up ones).
- SEEN in one running copy (28 Dec): `LoadSlotNo` and `SaveSlotNo` hold the save's file number; a loaded save brought its record back; a save told the launcher balancing, difficulty and record, its files 1 to 3 s older than the message. In the Load list the balancing stands beside RE7's own difficulty (`m_difficulty`): beside the friend's name it was cut off.
- NOT SEEN: two connected players (the balancing was set by hand in that copy), the launcher keeping it in a real session, a save loaded from the pause menu, the Autosave. The record counts time in menus as play.
- Read next: `run_record` in debug.json (`log`, `save_slot`, `load_slot`).

## 13.113 (28 Dec 2026): case files beside the character list

The photo card is a case file now: a picture (the player's own from `portraits`) or the symbol of the character's group, the name, the group, and what choosing them changes for the others and for you. Words and groups: `src/character_card.hpp` (tested: a new character without a group fails the test unless it is meant to be unidentified). Symbols: `draw_group` in `src/gui_look.inl`, plain shapes of our own.

- The words follow `CFG.myself`: everybody but Ethan changes your own hands and body too. Change them when that changes.
- Seen in the preview: every group, dark, light, Ethan's friend mode, maximised. NOT tried: the release build (zig).

## 13.112 (28 Dec 2026): the photo card without its frame

The owner did not like the border: the picture fills the card, the name stands under it. Seen in the preview. The plan for unlockable characters is in docs/UNLOCKS.md (nothing built).

## 13.111 (28 Dec 2026): a photo beside the character list

The owner: "for the character select we should have pictures for each character when you go over them". `draw_char_photo` in `src/gui_look.inl`: the card follows the mouse over the list and shows the chosen character otherwise. This program carries no pictures of the games' characters: it shows the player's own from `portraits` beside the launcher (`<key>.png` / `.jpg`, keys of `character.hpp`; "Add your own pictures..." opens it and writes `names.txt`), else a plain figure drawn by code.

- Tried in the preview with a real mouse and a test picture; dark, light, maximised. NOT tried: the folder button in a real launcher, the release build (zig).
- Testing a hover: pretend mouse messages do not work (the list says "left" at once); slide the window under the real mouse instead.

## 13.110 (28 Dec 2026): messages keep their order after a reconnect

Found with a test of the real link over a bad connection (delay, stalls, drops, silence; host and joiner, 213 numbered messages each way). Nothing was ever lost or doubled, but after a broken and restored link about 30 of 213 arrived out of order: what was on its way waited up to 2 s for its next try while newer messages went straight out. An older "closed" could overwrite a newer "open".

- `Engine`: `after_reconnect` sends everything unconfirmed again, oldest first, before anything new; players 3 and 4 too. It notices a reconnect by `ITransport::links()` (`IpLink` counts connections, `SteamTransport` counts a player heard again after a silence). No change to the packets: it works with older versions, but each side only fixes what IT sends.
- `test_order_after_reconnect` (in `RE7MP_ONLY_IP=1` too); it fails with the fix switched off (14 7 11 12 ...).
- NOT tried: a real drop over Steam, players 3 and 4 with a drop, two running games over a bad connection.
- Read next: "never confirmed" and "reconnecting" in the launcher log beside something that has two different states in the two games.

## 13.109 (28 Dec 2026): VR support and Install / update on the Play page

The owner: "a bit hidden and people may get confused/lost". Both left the Settings page (`place_controls` in `src/gui_look.inl`); the rows under Start moved closer together. Tried for real in an empty stand-in folder: first install, the VR add-on on and off, Install putting a missing script back. `demo_scale=150` (with `demo=1`) shows the window in another display scale: 125 and 150 % look right. = v0.13 alpha 86.

## 13.108 (28 Dec 2026): the launcher's new window (evidence tapes)

The owner: "im considering making it look less like a random windows exe". They tried three looks in a preview and chose the evidence tapes; Resident Evil 8 got a look of its own (old books on cold stone), and the picture behind the heading stayed at their wish.

- `src/gui_look.inl` (included by `gui_win.cpp`) draws the window and says where every control is (`place_controls`). The controls, their numbers and what they do are the old ones. New pages: Character 10, Rules 11, Saves 12, Log 13. The menu replaces the tabs, the gear and the Back buttons.
- No system title bar: `WM_NCCALCSIZE`, `WM_NCHITTEST`. Buttons, boxes and radio buttons are drawn by us in both colour modes.
- The lobby list is a row of slots (a list box with columns; item data 1 = an empty place, a click opens the Steam friends list). `ui_layout::taller_slots`: they grow in a tall window.
- The heading's picture is Steam's own from the player's PC (`banner_art_win`, as before): it is not in this repository or the download. Everything else is drawn by code.
- `demo=1` in `re7mp.ini` opens the window as a preview: no game, Steam, saves or network, and friends who are not there. Use it for pictures.
- Tried: every page in pictures, all connection kinds, light and dark, maximised; as a real launcher on a test copy (script updated, health bars, boss bar, balancing and death rule reach the script).
- NOT tried: a real session (Start pressed outside the preview), Steam invites from an empty slot, other display scales than 100 %, Linux / Wine.
- Read next: the launcher log in a report as before; a complaint about the window needs the display scale and a screenshot.

## 13.107 (28 Dec), by Claude B: balancing for the DLCs. Pushed, NOT released

The owner: "what about adding specific balancing options in the exe in a different category for the dlcs since they have seperate enemies and bosses?"

- **Launcher:** a fifth tab "DLCs" on the balancing page, six rows with two numbers each (docs/BALANCING.md, last part). The twelve numbers stand at the end of `kBalanceFields`; a saved line of an older launcher keeps them at the preset's (100).
- **Script:** `CFG.bal.DLC` (chapter -> whose numbers its ordinary enemies have), Lucas, the swamp man and Nightmare's Jacks in `CFG.bal.WHO`. The host works it out, the joiner gets the finished numbers as before (kind 59 unchanged).
- **Found:** Lucas was in no boss list and had the numbers of ordinary enemies. Recommended preset: you do 80 % instead of 75 %, he does 115 % instead of 125 %, he staggers a little less.
- **NOT tried** in a running game. Tests: `tools/lua_13107_dlcs.py`, `RE7MP_ONLY_BALANCE=1 re7mp_tests`.

## 13.106 (28 Dec), by Claude B: Not a Hero's puzzles in two copies: rescue, arm bomb, masks. Pushed, NOT released

| What | Cause | State |
|---|---|---|
| **The bomb on the arm had a clock in one game only** | The scenes of the last rescue were played by hand in the other game, so the soldier's script stood at its event there and `300_ArmBomb_ExecuteEvent_Proc`, which waits for him, at `ck_state` | Row in `GS.RUN_ON` (Start_HUD), `BY_SCRIPT` for c08e45_00. SEEN, freed by the joiner: clocks in both |
| Two clocks, two times | each game has its own stopwatch (`app.CH8ArmBombTimer`) | `CFG.armbomb`: kind 83 `t|ms`, the joiner's `calcLimit` is moved. SEEN: 0.5 s apart |
| **My partner invisible for the whole episode** | Whoever loads second hears "Chris" at the title, finds none, gives up; "a new scene tries again" never came | `CFG.who`: again every 10 s while no body stands. SEEN: host in first, joiner 40 s later: body after 3 s (`tried_again` 1) |
| **The joiner choked beside a host with a filter** | One filter, one night vision; each is a flag and one call (`attachFilter`, `attachNightVision`), both kept to the one who picked it up | Flags shared, `CFG.hudgear` makes the call. SEEN both ways, with the flag set by hand |

- **SEEN right:** a real rescue (soldier 3) by the host and by the joiner: scenes in both, count and number in both, by 13.105's `CFG.rescued`; freed with the lasers' sensor on = the game's own failure, game over for both; a Retry by either brings both back; the bomb taken off by the joiner stops both clocks (the row of 13.991, never seen before).
- The camera of whoever takes the bomb off drifts level for about 30 s when the scene is set off far from its place: the game's own, both roles.
- **NOT tried:** the filter's real button (this late save never set that object up), soldiers 1 and 2 by hand, the nitrogen by its button, both bombs running out, the tram puzzle, the turrets.
- **Rig:** `nah-late-save/` = the copies' late save; `d_resc3.sh A|B` (that player frees soldier 3 from it), `d_clean.lua` (flags of the DLC's hub), `d_near4.lua`, `d_gear.lua`. The gas scene is timed: about 10 s of air after it.
- Test: `tools/lua_13106_puzzles.py`. **Read next:** "the bomb's clock:", "the other player took the filter", `they_are` with `tried_again`.

## 13.105 (28 Dec), by Claude B: Not a Hero in two copies, from the first ambush to the last film. Pushed, NOT released

The owner watched and named three of these ("molded are jumping about like crazy", "the other player is falsely crouching", "one of the moldeds doesnt have a head").

| What | Cause | State |
|---|---|---|
| **Molded jump about for the joiner** (any chapter, not only here) | MEASURED, both players still, 10 s: the host's moved 1.5 m, the joiner's 137 m, 140 jumps up to 1.45 m. Two spawn points named one body: a parked one sleeps, and the game takes a sleeping body for the next. The rule for it (13.12) was for insects only | For all now (`CFG.molded.scan`, count `shared_body`). SEEN: it fired, the second had a body of its own after 1.4 s, no more jumping |
| **False crouch of Chris** (and very likely Joe) | His part is `app.CH8PlayerMovement`, looked for as `app.PlayerMovement`: not found, so guessed from the eyes' height; wrong for 40 to 50 s after a knock | Parts are known under the plain name too (blocking and healing are read the same way). SEEN: none in a whole session |
| **Game crashed on the way into the DLC** (once) | `set_Message` threw, 24 ms later c0000005 in the game's menu code: the title's Versus line was written on every picture, also while the menu was taken down | Only in the main list (step 0), nothing asked of a menu that is not being drawn. Four entries since without an error; one crash is no proof |
| **Freed soldiers** | READ in the soldier's script: flag, count + 1 and number in one step; only the flag was shared. The other game's `300_PostRescueEvent` (next part, save) waits for the count; two players freeing different ones: nobody at 3 | `CFG.rescued`: the count is what the flags say. SEEN 0 -> 3 with flags set by hand, NOT with a real rescue |
| **"Ready. Waiting for ..." over the whole game** | A tape picked, then back to the title and on into something else: the held start stayed, and would have run later | Dropped after 5 s with a player there (`CFG.ready_stale`). Stand-in test only |

- **SEEN right:** the joiner's own trigger brings the ambush out for the host too; steps 200 to 800 from either side; Lucas: place, clips, second form and gas in both, dead in both, his scene in both; the ending set off by the joiner alone (the message path of 13.991): the host 20 s later, once its scene was over.
- **Headless Molded:** not seen again. The odd one at the ambush has the parts of a blade arm (part 2 off, 7 on; a lost head is 1 off, 6 on). When the host's bodies are put away they read "all lost" for a moment; `not_grown` holds that back.
- **Small, left:** a copy can have the plain arm where the host's has the blade; Lucas is hidden 6 s after death for the joiner when he is killed by script (the real end is his scene).
- **NOT tried:** a real rescue, the arm bomb, gas masks and night vision (does each get one?), the tram puzzle, the laser traps, the shield machine's ride, a downed Chris, dying there, 3 or 4 players.
- Test: `tools/lua_13105_hero.py`. **Read next:** `molded_copies.counts.shared_body`, "freed soldiers:", "The start you picked before was dropped", `crouch.from` (must be PlayerMovement.IsCrouch).

## 13.104 (28 Dec), by Claude B: the boss who stays standing after his death, Marguerite's flames, swarms, the grab. = v0.13 alpha 85, with 13.103

Two testers' files (host and joiner of one session, **both on 13.9997 = alpha 72**, twelve alphas old; clocks 1.3 s apart) and the two copies.

| Report | Cause | State |
|---|---|---|
| House Jack locks into a pose when he dies and stands there (joiner) | **PROVEN in two copies.** For an event of the joiner's game, or a grab on the joiner, the copy has its own AI; afterwards only a LIVING enemy was taken over again. Host's Jack dead 1.5 s into an event: he lay (head 0.15 m up), the joiner's stood in 10/32 for good (1.78 m) | `enemy.fallen`: taken over again, held on the host's place, the host's death clip. SEEN: same place to 1 cm, 50/0 to its last frame |
| Greenhouse Marguerite freezes when dead | Joiner's file: 40/6000 to frame 30, no death action; the host's played 50/2000 | Already repaired in alpha 74 (`die_here.after`). SEEN on 13.104, also with a burn on the copy: same clip, gone together |
| "The flamethrower kept burning her, she didn't catch fire" / "can't tell if my attacks do anything" | (1) `CFG.burn` knew only the small enemies. (2) **SEEN: `CFG.burn.ac` found `app.CommandActionController` on her**, so the 13.9999 rule for the joiner's burning damage on her never worked, up to alpha 84 (620 drops left out in the file) | Both repaired. SEEN: a burn at the joiner's takes the host's from 15000 to 14522; each game's fire lights and goes out in the other. Only the look: the shared `onSlipFireStart` is called, not hers (it changes her mode) |
| A dead swarm hangs in the air | Read in re7.exe: `Em5520` is an empty body, its insects are objects of their own; a dead one's were never switched off | `CFG.deadhide.swarm_*`. Stand-in test only, NOT seen |
| Marguerite's overhead grab throws the joiner above the map | NOT found, no file has the moment. The net after a grab only knew "below" | It knows "above" now (10 m, twice in a row). NOT seen |
| A nest the host had destroyed was still there for the joiner (once) | NOT found | open |

- **Old-house Marguerite:** she cannot die on her patrol (1 health is the least there); her copy follows. Her pit death was not run; the host's old log shows it in order.
- **Characters:** Jack, Lucas, Mia, Zoe, Andre, Chris during hits, grabs and deaths: no errors.
- **A hang, once, cause not known:** copy A stood still (one thread at full load) a moment after save 4 had loaded and was told to quit, with a test recorder of mine running. Six more loads and quits: nothing.
- **Not covered by `enemy.fallen`:** Mia, chainsaw and Mutated Jack (rules of their own). If one of them stays standing, look there first.
- Test: `tools/lua_13104_deaths.py`. **Read next:** `enemy_aim.taken_back_dead`, `burning_and_nests` (Em3600 / Em3100 lines), `enemy_hits.records.n.by_fire` against `not_after_attack_Em3600`, `dead_copies.swarms_dark / swarms_back`, "the grab left me ... above".

## 28 Dec, Claude A: 13.103, the launcher's watchdog and fuller bug reports. Pushed, NOT released, no play session

**Why:** report 20261228-024108 (another pair of players, alpha 84 on both, only the host's files). Three drops (02:13:37, 02:26:49, 02:39:49): the OTHER launcher's packets, its hello included, stopped within about 1 s of its game's positions. **The cause is NOT found and nothing here fixes it.** Steam called the session connected for 2.5 min after the first drop (after one normal Stop, 24 Dec, about 19 s), so probably neither Stop nor RE7 alone crashing. Guesses left: that PC stood still or ran out of memory, its launcher hung, its connection broke. Ruled out: the recorder's 10-minute trimming.

| Changed | How |
|---|---|
| **Watchdog** (`src/watchdog.hpp`) | a thread of its own watches the engine's loop (3 s) and the window (5 s), and writes `recordings\watchdog.txt` itself: who stands still, at which step and file or Steam call, for how long; "the whole PC stood still (or slept)"; free memory; at the next start "did not close properly" (`alive.txt`) |
| **In every report** | `watchdog.txt`, `launcher_log.prev.txt` (the log is on disk now, cleaned before it is written), `re2_framework_log.older.txt` (kept at Start, before RE7 throws it away), `crash.txt`, and `recording.prev.jsonl` also when this session is longer than 10 minutes |
| **`crash.txt`** (`src/crash_summary.hpp`) | the error, module + offset and the stack's module addresses out of `reframework_crash.dmp`. The dump stays on the PC: it is memory, names cannot be taken out |
| **Asked again** (`ask_bug_again`) | the other launcher did not answer: the same Steam account is asked again when its game is back (3 times, within an hour, launcher kept open) |
| Names | the launcher remembers names it met (`re7mp_names.txt`, never in a report), so logs of an earlier run are cleaned too |

- **Seen:** `RE7MP_ONLY_WATCH` (new), REC, LOBBY, TCP, MODS, INSTALLER and the three script checks; the built launcher in a throwaway folder: closed, ended by force, opened again, a report made; `crash.txt` from a real dump.
- **NOT tried:** a session between two PCs, asking again over Steam, a real hang in a session. A report can be some MB bigger (the second recording).
- The script is unchanged but for its build number.
- **Next report:** both players' `watchdog.txt` first, around the time of the drop.

## 27 Dec, Claude A: 13.102, the four findings below fixed. = v0.13 alpha 84 on the owner's word, tried in two copies, no play session yet

| Bug | Cause | Changed | Seen |
|---|---|---|---|
| **A scene refused for a whole session** | RE7 closed within 90 s of a scene played for the other player counted as a crash | `FORCE_VERIFY_S` 90 -> 20; the title screen and a Retry take the mark away (`forget_played`) | closed 28 s after the talk, came back: given again. Title within seconds: mark gone. Closed within seconds: still refused next time, as meant |
| **Mia's hair before her own eyes** | PROVEN: she has two bodies, and for Pl2100 her hair (`pl2120`) was put on my own body; for Pl2000 it was left out | `pl2120` in `S.HEADS` | made to happen by choosing that body, then gone. (Corrects yesterday's note: not the dinner, but the body the game's Mia has there) |
| **Downed lines over each other** | both countdowns at y 190, "YOU ARE DOWN" 214, revive 220 | rows 190, 214, 238; no revive line while I am down myself; nothing over the death screen | both down, death screen |
| **False alarm about other mods** | REFramework's `re2_*` / `re4_*` scripts, which stop in their first lines in RE7 (READ) | `reframework_script` in `other_mods.hpp` | `RE7MP_ONLY_MODS` only, not in the launcher's window |

- Checks: the three script checks, `lua_13101_retry.py` (title takes the mark away), `lua_13999993_fixes.py`, `lua_other_mods.py`; launcher built, mods and installer tests. `lua_smoke.lua` was changed for the 20 s but not run.
- **Cost:** a crash 20 to 90 s into such a scene no longer keeps it away in the next session.
- **NOT tried:** one player down and the other helping (their rows did not change), a real connection, 3 or 4 players.
- Rig: `talkA.sh`, `pieces.lua`.

## 27 Dec, Claude A: the untested parts of alphas 81 to 83 tried in two copies. No code changed

| Tried | Seen |
|---|---|
| Both die near the cop, Retry on the death screen, the talk again (twice) | the joiner gets it 0.7 s after the host |
| Second body (13.999993), as Lucas and Mia: two reloads, and the body let go while the player lives on (forced by a call) | hanging = pieces each time; `lived_through_a_load` 1, the old one taken down |
| Jack at the hatch: dinner, chase, steps 200, 300 and 400 set by hand, the hatch's own trigger | he gives up 2 s after step 400 and is switched off and hidden in the host's game; gone in both |
| The statue, forced (drawn while switched off) | hidden, hidden again, drawn when woken |
| "Co-op saves" warning (state set to "failed") | 30 s in play; its start is under the speedrun box in a small window |
| Launcher, other mods | the log line, on a real folder. `RE7MP_ONLY_MODS` passes. **The question at Start: NOT seen** |

**Found, not changed:**

1. **A softlock can repeat (first to fix).** `forcestate` / `FORCE_VERIFY_S`: RE7 closed within 90 s of a scene played for the other player = that scene is refused for the whole next session. SEEN after the rig closed a copy 81 s after the talk: the joiner was moved and not given it. A player who is stuck and closes the game does the same. Going back to the title, or a Retry, should clear the mark; closing is not yet told from a crash.
2. **False alarm:** `other_mods.hpp` names scripts that seem to come with REFramework itself (`re2_sharpness_removal`, `re2_smooth_movement`, `re2_vr_*`, `re4_vr_crosshair`) as "may cause trouble". SEEN in one install; probably everybody's.
3. **Mia's own hair** hung across her view after the dinner's chair, for minutes; not later. It is the hair piece (`re7mp_me2`); its joints read full size (0.11 to 0.2 m from the camera) also when nothing is seen, so why it showed is NOT known.
4. The "you are down" and "revive" lines are printed over each other, and stay over the death screen.

- **NOT tried:** a real connection, 3 or 4 players, a headset, Retry in the DLCs, croissant's real mod.
- Rig: `copdeath.sh`, `mybody.lua`, `jrec.lua`, `jq.lua`, `hair.lua`, `hair1.lua`.

## 27 Dec, Claude A: 13.101, a Retry forgets the scenes that were played. = v0.13 alpha 83 with 13.100 on the owner's word, tried in two copies, no play session yet

**Reproduced on 13.100:** the cop's talk, Retry, the host at the cop again 54 s after the first time: the joiner was neither moved nor given the talk. Two causes, both SEEN:

1. `recent`, `forced`, `followed`, `ran_here` (and `by_script_at`, READ) lived through the load.
2. The old level, while it is taken down, starts a scene once more for a player who stands in its sensor: the host 0.2 s after the Retry, the joiner 0.2 s into the load. It was noted as played and told to the other game.

**Changed (`CFG.story.old_level`, `forget_played`, `forget_tick`):** starts of the old level are neither noted nor told (up to 3 s after the Retry and in the first second of its load); then everything is forgotten, once for each restart both games make (`CFG.retry.shared_at`), not while an old scene still runs. The title screen forgets too. A story load keeps the memory: a scene that ends in a load could be played twice.

- **SEEN:** the same 54 s: host led and retried, joiner led and retried: moved, the talk 0.6 to 0.8 s later, both free after a skip. Quit to the title: 3 and 1 scenes remembered, then 0. `CFG.opening.title_now` is false there (IsTitleDisp is only set at the start of RE7), so `CFG.body.on_title` is asked.
- Test: `tools/lua_13101_retry.py`; the three script checks.
- **NOT tried:** a death with Continue (same mark, `shared_at`), Retry in the DLCs, 3 or 4 players, a slow disk.
- **Left alone:** quitting to the title in front of a sensor still tells the other game that last start.
- **In the next report:** story lines "forgotten: ..." and "started by the level that is being taken down". Rig: `copretry.sh`, `copretryB.sh`.

## 27 Dec, Claude A: 13.100, the brought player's delay at the cop, the waiting line's menu name. = v0.13 alpha 83 with 13.101, tried in two copies

**The number:** the owner wants 13.100, then 13.101 and so on. `compare_builds` read 100 as older than 999994: the builds 13.991 to 13.999994 now come between 13.99 and 13.100 (`run_of_nines`). A launcher of alpha 82 or older still takes a hand-placed 13.100 for older and overwrites it.

| Changed | Seen (both logs, one clock) |
|---|---|
| The brought player's cop talk: no `LEVEL_FIRST` wait while my own Near script is not at `StateEnd` (`CFG.story.level_first`); the far move is looked at after 0.5 s for this scene (`QUICK_LOOK`), sinking more than 0.5 m = the old look at 1.1 s | host first 0.7 s, joiner first 0.8 s (3.1 s before); joiner already past the cop: their own level starts it, 0.3 s. One start each, flag in both, both free after a natural end and after a skip. The sinking fallback by calling the function |
| "Wait: X is in the PauseMenuGUI" -> plain words (`CFG.mlock.where`); an unknown menu = "in a menu" | the pause menu on both sides; the other names only by calling the function |

- Checks: the three script checks, `lua_13999993_fixes.py`, `lua_other_mods.py`, launcher built, installer test (with the new order).
- **Found, not changed:** `S.recent` / `S.forced` live through a load ("not playing c03e01_00 here: my own game started it 54 s ago", after a trip to the title). A Retry within `FORCE_REPEAT_S` (60 s) of a scene could refuse it to the brought player when their own level does not start it. READ in the code and the line seen; no softlock seen. Not simply cleared in `on_load`: a scene that ends in a chapter change could then be played twice.
- **NOT tried:** 3 or 4 players, a slow disk, a real connection.
- Rig: `coptime.sh`.

## 27 Dec, Claude A: v0.13 alpha 82 (13.999994) tried in two copies: the cop scene and the other-mods warning. No code changed

Only our mod in both copies, from save 3 (step 500), through Continue. No play session yet.

**The cop's scripts, READ in the level (scene 31933):** a chain of script STATES, not of cutscenes. Far (sensor, `_02`) -> Near waits for Far = `StateEnd` (sensor, `_01`) -> DaveMeet waits for Near = `StateEnd`, then for the player within 2 m with the cop in the picture (`_00`) -> `600_Main_DaveMeetEventEnd` waits for DaveMeet = `StateEnd` and sets `c03_1_Main_PolicegiveKnife`. DaveMeet's own sensor is thin, right at the glass (it started at z = -2.4, not at -1.5). So `_01/_02/_03 = "own"` fits the level: **keep it, do not go back to "env"**. That a piece played by hand blocks the chain is LIKELY, not tried.

| Tried | Result |
|---|---|
| Host first, joiner in the laundry room | `_02`, `_01` for the host only; `_00` brought the joiner 16 m and played there. Both free, knife flag in both |
| Joiner first | the same the other way round |
| Both trigger their own pieces, host's Retry, then both walk in together (the alpha 80 pattern) | step 600 -> 500 in both, scripts reset; `_00` started by each level itself, 0.3 s apart; both free, flag in both |
| Skip with Y by both, in `_00` | ended within 0.1 s of each other, knife in the hand |
| Other mods: `coop_dummy.lua` / an unknown script on the list | red line at the start and in play / orange line at the start |

- **Found, not changed:** (1) the player who is brought to `_00` runs about 3 s behind (1.1 s for the move to hold + 2 s `LEVEL_FIRST`). Their own level can only start it when their Near script is at `StateEnd`: without that the 2 s are for nothing. (2) The waiting line shows a raw name: "TwinA is in the PauseMenuGUI".
- **NOT tried:** the launcher's half of the warning (its log, the question at Start); frozen Jack after the crawlspace, the clone (both players were Ethan) and the co-op saves warning of 13.999993; croissant's real mod.
- **Rig:** `copload.sh`, `copwalk.sh A|B far|near|glass`, `coprec.lua`, `crout.sh`.

## 27 Dec, Claude (cloud session): 13.999994, a warning about other mods in the RE7 folder. = v0.13 alpha 82 on the owner's word, not seen in the game

**The testers of the 21:26 report had croissant's RE7 co-op mod installed together with ours** (the owner, after alpha 81 was out). That report, and what 13.999993 concluded from it, must be read again with that in mind:

- Cop: that each game got the other's lead-up piece by hand is still proven (our own log). That the joiner's LEVEL asked for `_02` again (`echoes_not_told_back: 2`) is NOT proven any more: the other mod may have asked. `SCENE_RULES.c03e01_01/_02/_03 = "own"` costs a cop at different times per player: **after a clean playtest (ours alone) decide whether to go back to "env"** (commit `6ee6ed5`).
- Jack drawn again by "nobody of ours", and the second body: croissant's mod is a suspect for both. The clone clean-up and the "parked" mark were faults in our code either way.
- The logs only hinted at it: `REFramework.NET.dll` was loaded in both games, which our mod does not need. REFramework's log does not name the scripts it runs.

Changed: `src/other_mods.hpp` (header only) looks through the RE7 folder. **breaks** = `coop_*.lua`, `coop<n>_*.lua`, a second script with ours inside, `CoopNet*`; **maybe** = any other top-level autorun script, plugin, or loose level / enemy / logic / animation file. The launcher logs it when it opens, when a folder is picked and at Start; Start asks for "breaks" only. It leaves `re7mp_mods.json` for the script, whose `CFG.othermods` shows a line for 90 s as RE7 starts and 30 s once there is a player (orange "maybe": 20 s each), and looks for croissant's known files itself. Nothing is removed or stopped.

- Tests: `RE7MP_ONLY_MODS=1 re7mp_tests`, `tools/lua_other_mods.py`.
- A guess: croissant's file names come from our own notes (`coop_dummy`, `_story`, `_world`, `_enemies`, `_gunsound`, `CoopNet.cs`); his RE7 release was not looked at. NOT seen by it: mods inside a `.pak`, and trainers that are programs of their own.
- **In the next report, first:** `health.other_mods` (both players), or the WARNING line in `launcher_log.txt`. No `other_mods` = a build before this one.

## 27 Dec, Claude (cloud session): 13.999993, the alpha 80 report of 21:26 (cop softlock, frozen Jack, clone). = v0.13 alpha 81 on the owner's word, not tried in the game

Report: `bug_report_20261227-212636_joiner.zip` (both on 13.999992; joiner's clock = host's + 11.2 s). The game's files and the two-copy rig were not reachable, so **no level script was read**. Test: `tools/lua_13999993_fixes.py`.

| Bug | Found | Changed |
|---|---|---|
| **Cop never talks (softlock)** | PROVEN: in both tries each game got the other's lead-up piece by hand (`_02` on the joiner, `_01` on the host) and `c03e01_00` came in neither, with both players 1 to 2 m from him for up to 17 s. New: the joiner's level asked for `_02` itself after it had been played by hand (`echoes_not_told_back` 2); the host's never asked for `_01` after it. LIKELY: their scripts wait on their own request (as 13.70) | `c03e01_01/_02/_03` = "own" again (`CFG.story.LEAD_UP`: still no "event just started"); `c03e01_00` stays "move", my own level gets 2 s first (`LEVEL_FIRST`) |
| **Jack a statue after the crawlspace** | SEEN: switched off by the level (365.1) and by us (369.2), drawn again 0.6 s later each time, still not updating. By no call of ours: the game, by what is NOT known | `A.statue_look` / `statue_keep`: kept undrawn while he does not update, drawn the moment the game wakes him; steps 400 to 700, not in a scene or 8 s after a load |
| **Jack "parked" while walking** | PROVEN by elimination: drawn, moving, valid clip, so only `isStarted` = false was left. The joiner's copy did not follow for 70 s | `inactive_flags`: Em3000 up, drawn and in a clip is not parked |
| **Jack a minute in clip 10/17** | not known | only written down: `enemy_aim.jack_stuck` |
| **Clone** | LIKELY: `CFG.myself` forgot its body at every load, also when the player object lived through it; it stayed on him, drawn, head back | `S.old` / `S.settle`: taken down after the load, Ethan's skin back first |
| Lua error in `A.sense.of` | no think component | asked first |
| Co-op saves "failed" for both | the warning ran out during RE7's logos | `CFG.savedir`: again for 30 s once you play, and while a save list is open |

- **Cost of the cop's change:** he can come to the window at different times for the two players again (the reason for 12.152).
- **Left alone:** `c03e21_01/_02` (before the first dog head) are still "env", the same kind of rule; no report of a stall there. Mia's wall (bug 4): needs `bug report 20261227-210124`.
- **NOT tried:** everything above in the game; the cop scene first by the host and then by the joiner; after a shared Retry.
- **In the next report:** `gimmick_sync.cop_scripts` (each `600_Event_Dave...` script's step and when), `story.recent_events` (is there a `c03e01_00`?), `enemy_aim.jack_statue` / `under_floor_log` / `jack_stuck`, `my_own_body.on_my_player` (`hanging` more than `pieces` = a clone), `my_own_body.counts.lived_through_a_load`.
- **With the game's files at hand:** read what the `600_Event_Dave...` scripts wait for, and what step 500 does with Jack.

## 27 Dec, Claude A: 13.999992, nine more characters to play as. = v0.13 alpha 80 on the owner's word, no play session yet

The owner: "Add all nine". `CFG.who.LIST` (files = true), `CFG.load.KNOWN`, `src/character.hpp`, `bot_logic.hpp`; the launcher's list is longer (22 entries, the box opens 420 high).

| Key | Who | Files |
|---|---|---|
| `lucas` | Lucas Baker | em3200, head em3250 |
| `alan` | Alan Droney (he plays the ship's scenes of Mia's tape, ff050) | em6010, em6050 |
| `deputy` | Deputy Anderson | em6100, em6150 |
| `jack_saw` | Jack of the chainsaw fight; Jack's voice | em8000, em8050 |
| `beret` | a bearded man with a red beret, used by no scene found | em6500, em6550 |
| `worker` | hard hat, gas mask, grey clothes (c00e62) | em9600, em9650, em9610, em9620 |
| `crew` | the ship's crew, orange | em9900, em9950 |
| `crew_dirty` | the same, filthy (the ship's dead) | em9700, em9750 |
| `soldier` | rescued Umbrella soldier, **Not a Hero's file**: without that DLC the script says so and Ethan stays (the rule of 13.999) | em7300, em7350 |

- **SEEN in two copies, all nine:** on the other player (face, front, back), as my own body and hands, height within 6 cm of Ethan, the watch on the arm; ten quick changes in a row, then the title and Continue, no error.
- **Lucas:** his hood stood round my own picture like a tunnel. It is a material of his body (`em3210_body`), off on my own body only (`CFG.myself.no_hood`). The strings of the hoodie are joints that only his enemy moves: they stood out sideways, now they hang (`CFG.myself.hang`, before each picture, only while somebody is Lucas).
- **Corrected from yesterday's list:** em9600, em9700 and em9900 are workers with gas masks, not a helicopter crewman or soldiers.
- **No voice** for the others: Alan and the deputy only have the lines of their scenes, no hurt or healing sounds.
- **NOT tried:** a PC without Not a Hero, cutscenes, ladders, crouching and swimming as them, a cut hand, spectating, a headset, 3 or 4 players. Both players need the new launcher AND script: an older one does not know the names and shows whoever was shown before.
- Launcher built; checks: Ethan's friend with the list of characters (`RE7MP_ONLY_BOT`, `test_character` is in it now), installer.
- **Rig:** `nine.sh KEY...`, `pair.sh`, `face.sh`, `closeup.sh`, `owncam.sh` (my own body from outside), `launchview/chars.ps1`.

## 27 Dec, Claude A: 13.999991, the General section of the bug list checked in two copies. = v0.13 alpha 80 on the owner's word, no play session yet

Test: `tools/lua_13999991_general.py`. No play session yet.

**SEEN right, nothing changed:**
- The watch: worn by Jack and Lucas's model, and it shows the OTHER player's health (B at 250 of 1100: 232 of 1000 on their arm, my own 1000).
- "It's locked from the other side" and "You unlocked it": only for the one at the door; the door is open for both (`GS.free_door`). The garden's bar door has no text at all in the game.
- Locked doors: an unlock kept for a room that was not loaded is forgotten on the title screen; after Continue the same doors are locked in both games as in the save.
- The quick-equip wheel, really open: not counted as a menu, nothing is held back.
- The remote bomb in the hand: fingers round it, from three sides.

**Changed:**
- **Dropped items (SEEN):** in front of a table the herb lay under it (nothing free at 1.5 m, so 0.8 m ahead on the floor, inside the furniture). `give.drop_spot` takes a place the player's eyes can see: on what stands there, on the floor, or a little to the side.
- **Ragdolls (MEASURED):** a Molded's fall is the host's own clip, 2 frames apart (13.99995 works; 3510 on the layer is a tree, 3503 the clip in it). New: the copy slides to the host's place while it falls (0.8 to 1.3 m apart before, 0.06 to 0.1 m after, `CFG.molded.fall_place`), and goes when its fall has played out (`CFG.deadhide.fall_over`): 0.9 s after the host's, it was 11 to 15 s.

**NOT looked at this time:** scenes that repeat when near, scenes played from afar, shadow puzzle's opening, slow walk stuck, Molded holds seen by the other player, props, Mia's watch (ship, tape), "you better check the rest of the floor", the sound of the voices. Crate items wait for the owner's answer.

**More characters (the owner asked, 27 Dec; only looked at, NOT built).** Whole bodies whose skeleton fits Ethan's clips (156 or 157 of 158 joints): Lucas `em3200`, a bearded man in a leather jacket `em6000` (Alan, a guess), the deputy `em6100`, a man in uniform with a cap `em6500`, a helicopter crewman `em9600`, a masked soldier `em9700`, a man in red overalls `em9900`, an armoured soldier `em7300` (perhaps Not a Hero's file only), chainsaw Jack `em8000`. Files: body `emNN00`, head `emNN50` (`em6000`: body `em6010`; `em9600` has `em9610` and `em9620` too). Molded (`em4000`, `em4400`, `em7700`) have 31 of the joints: no fingers. **Not young Eveline (`em3500`): a child, stretched to a grown-up's height, part of her dress missing.** To build: `CFG.who.LIST` (files = true), `CFG.load.KNOWN`, `character.hpp`, heights (`CFG.body.TALL`), own hands (`S.HEADS`).

**Rig:** `cands.sh`, `look.sh A NAME [DIST] [SIDE]` (looks at the other body), `fallrun.sh` (once per load), `wtest.sh`, `msgrec.lua` (every text on the screen), `locks.lua`, `setk.lua` (a machine of the gimmick sync by its key). `nohurt.lua` cannot be switched off again: no health tests after it. `nkill.lua` is right now (`requestDeadAction(System.Int32)`).

## 27 Dec, Claude A: 13.99999, bug list chapter 4 (Lucas's testing area), Lucas's two TVs. = v0.13 alpha 79 on the owner's word. Tried in two copies, no play session yet

Read: the 27 Dec 02:40 pair (13.99991, the birthday puzzle from both sides; joiner's clock = host - 49 s) and the level's files. SEEN = seen in two linked copies. Tests: `tools/lua_1399993_lucas.py`, `tools/lua_1397_owner.py`.

- **Extra bag slots for no reason (PROVEN):** four backpacks (main house, old house, ship deck, ship 1F) share one name and one key; the word about one, told again when its room comes in and kept for an hour, was done to another. The place is in the key now (`placed` in `GS.RUN_ON`; digits only, `GS.serve` reads the name off it). SEEN: same key in both games. If other names stand in several levels, the same fault can sit there.
- **Snake key:** a move refused (just after a load, just moved, down) counted as one of three tries. It does not count any more. SEEN: blocked for 7 s, then brought and pressed. That this was the owner's case is likely, not proven.
- **Winding key:** out of sight the moment the other one takes it (`items.hide_now`); it stayed 5 s for its machine. SEEN.
- **Straw doll invisible (SEEN before and after):** it hangs on the stand-in, whose DrawSelf is off, and that hides all that hangs on it. The stand-in is on while it holds the real doll, its own mesh is off (`A.show_pinned`).
- **Note on the burnt body:** reading it puts the trap room's panel in Start_PanelFinal, in one's own game only (`900_PassCoadMemoCheck`, new row). SEEN: read by one, both panels take the code. (The panel is not one of `GS.m`: a first version that asked there would never have run.)
- **Lucas's TVs (the owner, 27 Dec: "the tv doesnt stop for either ... the other person must join in mid cutscene"; replaces 13.99993):** `CFG.tvask` is new. Nobody waits; the question stands over the running video, also for one whose room sleeps; Y takes them there (first TV: into the chair) and the video goes on from where theirs is. The second TV asks too.
  - **How a film is entered in the middle (READ in re7.exe, MEASURED):** `Movie.seek` is taken only in the state Buffered (5), so `VideoDisp.update` is held for the moment. A film can only be entered at certain places: Lucas's every 5 s, the second TV's far closer; seek goes to the one before, `FirstFrameTimeStamp` says where. The next one ahead is taken and held until theirs is there: the one who joins sees a dark TV for 5 s at most.
  - SEEN: 0.02 to 0.06 s apart, over a minute long, to the end of the scene in both. Subtitles go by their own clock (`TimeCount`) and are put right.
  - **NOT KNOWN: the sound.** It is sought too (`seekTrigger`, milliseconds), but the test copies are silent. If the words are not in step with the picture, that is the place (`CFG.tvask.sound`).
- **Looked at, right as it is:** the tap (valve, open and close by either player, also from 8 m: SEEN); LOSER on both arms and the way to the one with the candle (both in the 02:40 pair); the cake's steps run at the same time in both, so the song starts together (not heard).
- **Not understood:** "Happy birthday fix for inventory items?" (asked of the owner).
- **Daughters, endless loading screen at the end (01:47 joiner file, 13.9998), NOT fixed:** the joiner took the car (`850_BadEndingEvent`), c07e46_00 ran in both to 2885.5, then a load began and the file ends 17 s later. The host's file is not in the zip. A report from both players, filed while it hangs, is needed.
- `check_states.py` was run with an index for the first time since 13.9999: all rows of the main game are right; the DLC names are not in that index.

## 27 Dec, Claude A: 13.99998, Molded, Mia's hallway, every character as own body, drawers; the night with two copies. = v0.13 alpha 78 on the owner's word, no play session yet

The owner's words of that morning: fix the Molded fully, chapters 1 to 3 of the list, the hand of every character, own body for every character, heights, Nightmare, the whole hallway scene, "the mia wall throw keeps happening for the joiner", locked drawers. All below was SEEN in two linked copies unless it says otherwise. Tests: `tools/lua_1399998_mine.py`, `tools/lua_1399998_once.py`.

- **Molded the host cannot run (`CFG.molded.give_me`, `CFG.spawns.mine_*`):** the joiner's game takes the body over on its floor, tells place and health once a second (kind 48: m, d, e), the host takes it back within 14 m. Killed there = dead here.
- **Mia's hallway, all three parts for both:** throw, hold on the floor, knife (`H.THROW.KINDS.F`: action 8 with type 1; type 0 is the throw). **Why the throw came again:** (1) an order left in her list when her controller was switched off, carried out at the next hold (`enemy.clear_orders`, for every enemy); (2) her mind starts the fight anew the moment her parts come on: action 2, the crawl, which beside the stairs becomes the throw (`H.mind_start`, `H.no_crawl`); (3) the joiner asked for it again every 45 s (`H.THROW.done`). **The wall throw (c01e04_00)** has the same kind of fault in the code: its starter went on waiting after the story sync had played the scene (`GS.wall_once`). READ and tested by script only, not seen.
- **Knocking and scraping:** right as they were, walked by the host alone: begin, stop and scraping in both.
- **Own body for all (`CFG.myself`):** heads and hair never (HEADS), Head and Neck joints made nothing, `set_IgnoreDepth` only where it was seen to work: with Zoe it crashed the renderer (re7.exe+2ed98a3). A piece that is still loading is never destroyed (that crashed it with Mia).
- **The other player wore MY own model** (headless): `find_one` copied re7mp_me from my player. **Heads missing** on Andre, Marguerite, Eveline since alpha 76: the watch counted as "parts are already added".
- **Heights:** fixed sizes, nothing is compared any more (`CFG.body.TALL`).
- **Cut hand:** the hand's joint is made nothing (`AC.joints`, `S.joints`).
- **Drawers:** behind a lock stands a second piece of furniture, switched off until then; an "open" that came too early only turned the mark over (`drawer_off`). The opener's lock no longer springs back.
- **Wet clothes** never worked: `getMaterialFloat` exists twice and the script gets the one with a single number.
- **Nightmare, Molded that never came out for the joiner (from wave 2 on):** `EnemyPool.doStart` makes the pool's list of bodies ONCE, from what hangs under it then. Our copies are taken out from under it, so a new wave's pool did not know them (host 11 bodies, joiner 4; 11 times "nothing came out in 20 s"). Now every loose one is hung back before `doStart` (`CFG.molded.pool_starts / pool_started`, `loose`). SEEN: 35 of 35 came, 1.4 s at most. **Never add to that list by hand: it froze the game.** Also: asked every 0.5 s at first, and a "used" mark without a body is taken off again up to 8 times (`ASK_FAST`, `RESETS`).
- **Nightmare otherwise, SEEN:** steps, waves, scrap, light, Jack (place, health, clip) equal; Jack hunts and grabs the joiner while the host stays free.
- **Mia's wall throw, SEEN:** started by the host's own script: once in each game (43 s). The starter put back to waiting by hand in either game: let go within 0.1 s, no second throw. (`St.ran_here` is renewed every 5 s WHILE a scene runs: not a sign of a new start.)
- **Leg scene for the joiner, SEEN** (story flags set back by hand, `CFG.legv.begin`): he walks past the host to the joiner, cuts, puts the bottle down, same clips in both; nobody pressed anything, so it ended in game over for both, as it should. The healing was not played.
- **Greenhouse Marguerite, SEEN:** place, clip and frame equal; she dies in both with the same clip and is gone at the same moment. She can jog on the spot against furniture when her target does not move at all; one step freed her.
- **Marguerite's tape, SEEN:** the joiner alone springs her third entrance, she comes in both games and walks the same way; the jumps of the crawl are off.
- **NOT seen:** the end by the axe (Mia takes that order only in the attic fight), the sawn door, chainsaw Jack's scissors and burst (woken outside his arena he does nothing), the window grab, a trap built in Nightmare, the crash at the phone call, whether voices are heard.
- **Rig:** advance the story in ONE copy only (`setProgressiveNo` twice with the same number switches the step's objects off again: six of them, once in A, once in B). FF030 is Marguerite's tape (`tape030.sh`), FF040 the birthday. `wall.sh`, `nmj.sh`, `delay2.py`.

## 27 Dec, Claude A: 13.99997, the two-copy test of alpha 77. Pushed, NOT released

Two linked copies with 13.99996, then 13.99997. Tests: `tools/lua_1399996_voices.py`, `tools/lua_1399997_near.py`.

- **Birthday fire: SEEN fixed.** The host's list went out with `OlicanInteract` on and the flag was switched off at once. With the old `take_batch` the joiner's game switched it on, with the new one it stayed off.
- **Scene skip: SEEN working** in the dinner (c03e00_00): real Y presses, nothing at 1 of 2, 8 times as fast after the second, 1 for the last frames, both in the chair (c03e00_02, not offered) within a second of each other, sound and story right after it. Only this one scene was tried. New: the text stands under a boss's bar, and a joiner whose host is through first runs the rest on fast.
- **Voices: all 36 sounds load and exist, hurt and healing go both ways** (Mia and Jack), healing is played for oneself too. NOT KNOWN whether they are heard: the test copies are silent altogether (no sound at all reaches Windows, not even the room's). A kill was not tried.
- **Molded that vanish: cause SEEN,** see the comment at `S.near.MOLD_M`. The host walks away and its game puts the Molded away. Asked for by a zone (suspendType 1): brought back now while the joiner is within 20 m and the host more than 15 m off (bringing back was seen live; this last form of the rule only in the script test). Fallen out of a room the host has unloaded (suspendType 2): NOT solved. **Next step for it:** the joiner's own game runs such a Molded, as it does its insects (`CFG.molded.to_mine`), and the host takes over again when it is back.

**Read in the next report:** `spawns.near` (molded, resumed, fell): `fell` says how often the unsolved kind happens in a real session.

## 27 Dec, Claude A: 13.99996, the birthday fire, scene skip by both, voices, Molded that vanish. = v0.13 alpha 77 on the owner's word, NOT run in a game

Read: the 27 Dec 02:40 pair (build 13.99991) and the 01:24 joiner file. Test: `tools/lua_1399996_voices.py`.

- **The birthday room always burns for the joiner (cause PROVEN):** after a load the host lists every flag that is on (197) and tells them over about 45 s. `OlicanInteract` was on when the list was written, the level switched it off a second later in both games, and the old list switched it on again in the joiner's (2751.9 and 2931.4). The cake asks that flag. Each flag of the list is read again as it goes out (`FG.take_batch`, fresh). It held for ANY flag that went off in that time, so other oddities after a Retry may go with it.
- **Scene skip (new, `CFG.cutskip`, kind 39 "c|<scene>"):** the game has no skip for scenes played by its figures. Once both press Y in the same scene, both games run 8 times as fast without sound until either player is out of it. Nothing of the scene is left out. Not offered: scenes that wait for a press (`NO`), the DLCs, a lobby of 3 or 4, and when the other one is not in the scene (the speed is the whole game's: a lone host would speed up the joiner's enemies). RISK: something in a scene that counts on real time or on speed 1 (physics) may end wrong; its number then goes into `NO`.
- **Voices (new, `CFG.pvoice`, kind 95):** hurt (15 health or more), badly hurt (150), healing (50 or more) and a kill, with the chosen character's own sounds, from the other player's body; my own healing and kills I hear too unless I am Ethan. The sound names were found by hashing the names in re7.exe against each character's list, so the numbers are right; that they SOUND without the character's own state is NOT KNOWN: the menu has a "Hear" button for each. Zoe and Clancy need Banned Footage, Chris Not a Hero, Joe End of Zoe. Grandma Eveline, Pete and Andre have none. On the joiner a kill is only noticed if their copy dies in their own game: a guess. Players 3 and 4 hear none of it.
- **Molded that vanish for a moment:** 01:24 file: 24 times a copy was put away and taken again, 14 of them within 2.6 s. A living one within 30 m now stays 3 s in its last clip (`CFG.molded.just_lost`). In the 02:40 pair all 11 gaps were 14 s or longer: this does NOT help those, and why the host stopped sending them that long is not looked into.

**Read in the next report:** `scene_skip` (log, last_error), `voices` (parts, counts.no_sound, log), `molded_copies.counts.lost_a_moment`, flag counts `catch_gone_off`.

## 27 Dec, Claude A: 13.99995, third part of the General section: bodies, the bomb in the hand, props. = v0.13 alpha 76 on the owner's word, NOT run in a game

Read: the 27 Dec 00:55 pair and 01:24 recording. Test: `tools/lua_1399995_bodies.py`.

- **Ragdolls:** the host goes on telling a dead Molded's clip for 2 to 3 s (40/7000, 40/8220, 40/8221, 10/3500 to 3503: in the recording) and nobody read it; the copy fell by a death of its own choosing. It plays the host's clip at the host's frame now, over its own death action (`CFG.molded.same_fall`). Molded only. If the action's end depends on its own clip, a body may stay or go at the wrong moment: look at `dead_copies`.
- **The bomb in the hand:** the right fingers alone take the item set's hold (layer 5, mask 125, set 200, clip 2001), the arm stays low (`CFG.gmot.low_fingers`).
- **Props:** `WoodChip`, the wood in Mia's hand, was a loose prop to the sync: 275 of the 454 prop messages the host heard had "no match", mostly that one, and in the joiner's game it glided after the host's. That is probably also "wood chip not in her hands, slightly behind" (guest house). Whatever hangs on a character is left out (`P.hangs`), and the jointed parts of the hanging dolls. Cans, bottles, chairs and the ball matched and stayed in these files; tyres were put back.
- **Mia's watch:** nothing changed. The ship's Mia without it was SEEN in 13.86; the flashback's Mia wears her own, whose screen shows the tracker of the game it is seen in. To be looked at in the next playtest; if it is still wrong, a report from that place is needed.

**General, what is left:** enemy overhaul, cutscene skip, voice lines for the chosen character (all three are new features or need the owner's word), and what the playtest shows. **Open questions to the owner:** a crate's item one each or one for both; cutscene skip by one press or by both.

**Read in the next report:** `molded_copies.counts.same_fall`, `dead_copies`, `game_motion` counts `fing_played` / `fing_missing`, `prop_sync.counts.hangs` and `no_match`.

## 27 Dec, Claude A: 13.99994, second part of the General section. = v0.13 alpha 76 on the owner's word, NOT run in a game

Read: the 27 Dec 00:55 pair and the level's files. Test: `tools/lua_1399994_general.py`.

- **"You unlocked it" on both screens (cause PROVEN in the level's files):** on the one-way doors (`1WayOpen`, `1WayGimmickOpen`) the step `Unlock` is the text and the unlocking in one, and the other game's door was set to the step before it. It is put behind the text now (`InteractOn`) and unlocked directly (`GS.free_door`); a bar plays first (`GS.oneway_tick`).
- **Scenes that repeat when you come near:** `c03e21_01` / `_02` start again each time a player walks past (the game's own doing) and were played in the other game each time as well. Once per load for the other player now (`story.lead_up_not_again`).
- **Scenes that do not play from afar:** a second scene within 15 s of a move did not bring the other player (4 times in the joiner's file). Another scene 4 m or more away may, 5 s after the last move (`story.moved_again`). Mia in the basement itself is not in these files.
- **Dropped items unseen until you step back:** they lay 0.8 m in front of the feet, 60 degrees down. Now 1.5 m, if nothing solid is between and there is floor. The cause is a guess: the log says they are drawn.
- **Shadow puzzle's opening:** 0.4 to 2 s late in the other game; looked at at once now.
- **The watch on other characters:** any body with a left forearm wears it, not only Ethan's and Joe's (`W.fits`). Not Mia of the flashback, who has her own. How it sits is NOT SEEN.

**General, what is left:** Mia's own watch (none on the ship at the start; hers with the tracking number in her tape), the bomb in the hand (the hand goes through its end), ragdolls, enemy overhaul, props, cutscene skip, voice lines for the chosen character. **Open questions to the owner:** a crate's item one each or one for both; cutscene skip: one player's press for both, or both must press.

**Read in the next report:** `story.lead_up_not_again`, `story.moved_again`, `gimmick_sync.counts.one_way_freed` and "unlocked this door from its side", `ethan_watch.log` ("has the left arm's joints"), "drop: ... placed ... now", puzzle lines "the other player solved it" against "set to".

## 27 Dec, Claude A: 13.99993, first part of the bug list's General section, Lucas's TV and his two cards. = v0.13 alpha 76 on the owner's word, NOT run in a game

Read: the 27 Dec 00:55 pair (main and old house) and the 01:47 joiner (Daughters to the bad ending), all 13.9998; the 23 Dec files for the cards and the TV. Test: `tools/lua_1399993_lucas.py`.

- **Lucas's TV waits for both (the owner, 27 Dec; replaces "don't stop the cutscene" of 25 Dec).** Told from the sitting down on (`StartEvent`, 3.9 s before the video). While the other one is asked, and until they sit, their pause note says "tv" and the first game stands still (27 s at most). Both must have this build. If the room is not loaded for the other one they cannot be asked, and it runs as before.
- **Lucas's cards:** a reader took a card only from its holder as long as they were in the game, however far off. Over 8 m away a press uses their card. A card that is in for one is put in for the other whenever the reader is loaded (`K.card_in`, `L.put`).
- **"Molded grabs don't have cutscenes that you can see":** in every hold the clips 340, 350, 360, 370 were "not a character's clip: not played". The clip that runs in them is told now (`CFG.jack.leaf`). That they are trees is a guess from their names.
- **"Cutscenes not playing because I have the quickequipmenu open":** the wheel counted as an open menu everywhere; not any more (`CFG.menu.wheel`).
- **"Every door that requires a key is unlocked":** unlocks kept for rooms that were not loaded lived over the title screen into the next playthrough; forgotten there now. NOT proven to be the cause.
- **13.99992's rope is confirmed by the 01:47 file:** "you picked up ItemRope: key item, so it is not shared", then DoorLocked told from `Fsm_InteractRope`.
- **Looked at, no fault in these files:** the slow walk (every one was ended by the level; Zoe walks at 0.75 in Daughters by design), the watch (300 on their arm, 300 theirs).
- **Not done yet:** Mia's watch on the ship and in her tape, watch on other models, scenes that repeat when near (`played_again` holds c03e21_01 / 02), shadow puzzle's opening, bomb in the hand, ragdolls, enemy overhaul, props, "you unlocked it" (the game shows it from its interact manager; which door?), cutscene skip, far positional scenes, voice lines, dropped items unseen until you step back. **For the owner:** should a crate's item be one for both, or one each?

**Read in the next report:** `lucas_tv`, `pause_note`, shared key lines "is in already: the reader takes it here too", `scripted_moves` count `leaf` and whether 340 to 370 are still refused, `doors.counts.forgot_unlocks`.

## 27 Dec, Claude A: 13.99992, Daughters: the rope on the playroom door (the only line of that section). = v0.13 alpha 76 on the owner's word, NOT run in a game

READ in the level's files (Chapter7_4: `Fsm_InteractRope`, `Fsm_ChangeInteract`, `sm9510_DoorPlayRope01_SetSwing`); no report shows the scene. Test: `tools/lua_1399992_rope.py`.

- **The rope is not one for both:** `ItemRope` is a key item, each picks up their own (13.94's row said otherwise).
- **After the escape each game asked its own bag "was the door tied?"** (`ItemTest ItemRope`: a rope left = never tied). The one who tied it and the one who still carried a rope got two different doors. Now both ropes are used up when one ties it; if nobody tied it and one player never took a rope, the one who still has it decides for both.
- **The other game's door goes its own way when it is tied** (from `CheckDoorAngle`: closes, sound, rope, locked), not straight into `DoorLocked` with the door open. Not there after 6 s (an enemy in the room): tied by hand (`CFG.rope.tick`).
- **The rope shakes in both games** when somebody pulls at the tied door.

**Read in the next report:** the gimmick sync's lines with `Fsm_InteractRope`, `Fsm_ChangeInteract`, `SetSwing`, "tied by hand".

## 27 Dec, Claude A: 13.99991, the Nightmare section of the owner's bug list. = v0.13 alpha 75 on the owner's word, NOT run in a game

Read: the 27 Dec 01:24 report (both games 13.9998, both recordings; the joiner's clock + 8229.7 = the host's). Test: `tools/lua_1399991_nightmare.py`.

- **"One gets grabbed, the other is forced into the grab" (PROVEN in the logs):** 7 times the host's own player was mounted by a Molded that was going for the joiner, and the joiner was told to be held as well. The host now asks the game whom the hold has (`EnemyGrappleBase.TargetObj`, `A.rg.whom`); if it is the host, the joiner is not told.
- **"... and gets stuck" (PROVEN once, 1513 to 1539):** the host opened the workbench during a hold, the joiner's copy was "parked" with the joiner in its hands. A copy that holds me is not parked (`CFG.molded.holds_me`).
- **Scrap (PROVEN):** a grinder emptied by its button never went across: the game does it in `app.Crusher.update`, the mod watched `collectJunkParts`. Only the 4 to 6 s correction worked, and it took the joiner's own scrap away. Now told at once (`addJunkParts`, then `updateJunkParts` with an empty pile); the correction comes after 1 to 2 s.
- **Into the first compactor (PROVEN, 4 of 4):** it was the move to the other player after a load. None in Nightmare any more; elsewhere it waits while the other player is in a scripted move.
- **Two Molded without collision (LIKELY):** the two the oil can killed came out again only healed. They get the game's own `recoveryAll` now, which switches the hit layers on again.
- **Not on the list, PROVEN:** in the second wave the host had four Molded, the joiner none for over 2 minutes: dead bodies did not go back to the pool. Their pool is remembered (`M.pool_of`), and one still named by an old spawn point is given up when another needs a body (`CFG.deadhide.rescue`).
- **An oil can counted twice:** the joiner's trap hits went across as their own. Left to the host's trap.
- **The start message:** "a new game on Normal" while the host had picked a DLC: the word "dlc" came about 10 s late. Until it is there the text names both ways. An episode picked 5 s (was 15) after the DLC menu opened is held for both.

**Read in the next report:** `health.nightmare` (scrap `mine` / `heard` / `emptied` / `set`: `set` should be small; `trap_owner`), `enemy_aim.real_grabs.counts.held_me`, `molded_copies.counts.molded_reset`, `dead_copies.molded_freed` / `rescued`, and that "nothing came out in 20 s" is gone. "Jack sync" (orange) was not touched.

## 13.9999 (27 Dec, v0.13 alpha 74, the owner's word, NOT run in a game), by Claude A: the owner's bug list, chapters 1 to 3 (all 39 lines before Lucas's section)

Evidence: `bug report 20261227-005500 joiner.zip` (both on 13.9998, guest house attic to Lucas's phone call; joiner's clock = host + 55.9 s), the older logs, the level files, re7.exe. Everything below was only checked outside the game (`tools/lua_1399b_*.py`, stand-ins). "Proven" is about the cause, never about the fix. Longer notes per area: `C:\Mods\re7mpresources\out\findings\*.md` on the owner's PC.

**A freeze to remember:** `set_Parent` on a body the game has destroyed (or with a destroyed parent) freezes the game for good; `pcall` does not help, the engine's lock is never given back. Ask `CFG.molded.is_there(xf)` first.

**Old house, Eveline's room, phone**
- *Crash at the phone call*: the JOINER froze at 8057.8 (their clock), not from the phone: insects of the old house were put back into their pool after the level had destroyed them. `CFG.molded.repool / release` ask first now.
- *Molded round Eveline's room*: proven, 8 places for copies, all taken by insects and nests. Molded keep `MAX` 8, insects have `MAX_BUGS` 16. The same cause as *her bugs do not show for the joiner*.
- *Piano, ball, dolls, teddy, Eveline*: each script waits for its own player. Eight rows in `GS.RUN_ON`; most only within 20 m (`GS.beside`). If somebody gets stuck where the light goes out, take out `^1300_HandLightOff_Voice$` first. Not covered: rocking chair, doors that open a crack, flashlight blink.

**Marguerite on the tape**
- She never hears footsteps (levels 1 to 3, she hears 5) and never feels through walls: both were our inventions, removed for her everywhere. The host is only handed to her when her own sensor has him. Hiding places are 0.8 m wider (`F.by_cover`, our number).
- *Teleports*: the level's own jump to the end of the crawl is switched off for two players (`F.JUMPS`); the joiner's copy follows the host's from the start after a Retry. Which of the two the owner saw is not proven.
- *Spawns*: `ffspawn`, whoever walks in first starts the entrance in both, once per game. *Hatch*: rows `300_YukaFuta_Close`, `300_Box_Close`, done when one's own player is down there.

**Marguerite otherwise**
- *Flames, spiders*: the host took 10 hits a second for all enemies together; now per enemy, and hits are put together (`HIT.R.give`). OPEN: flames on Marguerite herself are not shown to the other player.
- *Spider door*: she is let go before the scene (`CFG.marg.door_scene`); likely, not proven. *Window grab*: the nearer player springs it and is grabbed (`A.amb`). *Bugs freeze*: their appetite only knew the host (`A.desire`). *Freezes when dead*: her death action is ordered (`enemy.die_here.after`), greenhouse only.

**Jack**
- *Leg scene for the joiner* (`CFG.legv`, message kind 94): the joiner's own Jack does the whole hold, the host's shows it; a death in it is an execution. Two players only. *Shutter*: waits for a scene's end instead of being dropped. *Bodies in the car scene*: one drawn 0.8 m to the side, fixed; the owner was asked what else is wrong. *Sitting until the explosion*, *cop's kick*: worked in this report's log, unchanged; the watcher is measured now (`garage_car.the_one_who_watches`).
- *Table*: looked at every 0.03 s (`P.quick`). *Cut leg*: glides (`LC.ease`). *Dog head shelf*: `CFG.story.clear_shelf`. *Weapon in his hand*: `W.car_hands`, `J.hands`. *Scissors*: `J.scissors_hurt`. *His body*: the burst at the right moment, and `finishDead` for what stays behind (`J.leave_body`).

**Mia**
- *Stairs, 2nd part*: read as the hold on the floor (Mount). *Axe kill*: 13.97 had the knife's name; now `Chapter1Battle2_KnifeRush` for both (`H.kill_step`). *Axe in her neck*: a copy for the joiner (`H.NECK`); why it goes for the host is only logged. *Sawn door*: it has a fuse of 298 frames, started twice; *idle Mia, floating saw*: five doors share one name (`H.wall_half`). *Saw behind the hand*: written every frame (`W.grip_tick`).

**Guest house**
- *Gate button* = the interphone beside it (`X.REPEAT_NAMES`), likely. *Fridge*: own presses went to the stand-in (`P.run_swings`). *Bolt cutters*: `A.own_cut`. *Wet clothes*: from the water they stand in (`H.wet`), the strengths are a guess. *Knocking*: start and end told (`H.knocking`); the RISKIEST here, 12.109 to 12.113 failed at it. *Angled ladder*: the body leans (event "lean").
- *Ladder delay in the tape*: LOGGING ONLY (`scripted_moves.ladders`). *Breaking ladder*: the 0.3 s wait is gone; whether both should fall is the owner's to say.

**After a crash or softlock look first at:** `finishDead` (12 s after chainsaw Jack bursts), `H.kill_step` and `H.neck_show` (axe kill), `H.knocking` (endless knocking, Mia's fight not starting: take its line out of `H.update`), `CFG.legv` (leg scene), the light-out row.

**NOT done:** any run in a game or in two copies (the owner was playing); `check_states.py` for the ten new `GS.RUN_ON` rows (it needs its index built from the installed game, with RE7 closed; the names were read by hand); the frame time of it all; players 3 and 4 in the leg scene, axe, stairs, wet clothes, leaning.

**Read next, both files:** `leg_scene.victim`, `guest_and_main_house.lines`, `ewpn.grip`, `jack_does.log`, `enemy_aim.marguerite_on_the_tape / insects_desire / greenhouse_ambush`, `marguerite.log / own_death`, `molded_copies` (`gone`, `no_place`), `enemy_hits.records.left_out`, `scripted_moves.ladders`, `perf`.

## 13.9998 (26 Dec, v0.13 alpha 73, the owner's word, not run in a game), by Claude A: the black box recorder (plan part A, Tasks 1 to 3)

Plan: `docs/superpowers/plans/2026-12-26-recorder-and-viewer.md`. No bug is fixed here; it is a tool to find them.

- **The launcher keeps the last 10 minutes in memory** (`src/recorder.hpp`, at most 4 MB): everybody's place 10 times a second, enemy snapshots 5 a second, messages, health, the link. It goes into every report as `recording.jsonl` (the other player's as `other player/recording.jsonl`), cleaned like the rest. No change to what is sent between launchers: an older one on the other side only means their recording is missing.
- **After a crash:** `recordings\last.jsonl` beside the launcher, written when the game was silent for 10 s (also a long load), at Stop and when the launcher closes. A launcher opened again puts it in the report if it is under an hour old. Began the session under 10 minutes ago: the one before it goes along as `recording.prev.jsonl`.
- **What this game shows** (`CFG.see` in the script, 4 a second, `re7mp_see_out.json`): chapter, load / cutscene, my place, where the other bodies stand, the 8 nearest enemies. Bodies are at their FEET, "me" and the poses are EYES: compare x and z, or allow 1.6 m.
- **Delete marks a bug** (kind 91, to everybody). The launcher puts the player's number on it.
- **Not as the plan says:** kind 64 (the lobby's chat, "c|name|words") is blanked too, not only kind 1. A joiner's number comes from the host's roster (its own list begins with itself), so player 3 is "2" for up to 5 s, then a "slot" line follows. "Parked" is not recorded: asking for it wakes enemies on the host.
- **SEEN:** `RE7MP_ONLY_REC` and `RE7MP_ONLY_LOBBY` (real engines, pretend games: 2 over TCP, 3 over a mock Steam), `tools/lua_see.py`. `RE7MP_ONLY_TCP` fails now and then at "The host goes away and comes back", also on 13.9997 (1 of 6 runs): the pretend game ends 0.8 s after the host is back and the joiner tries once a second.
- **NOT tried:** the game, the launcher's window, a real report between two PCs, a real crash, the size and the time of a real report.
- **Read next:** `recording: what I see` in the debug file's frame times (the limit is 0.1 ms a frame; over it: `CFG.see.EVERY` 0.5, then `MAX` 5); both `recording.jsonl`; the mark. Then part B, Task 4, with that real zip. Message kind 91 is taken; next free 92.

## 13.9997 (26 Dec, v0.13 alpha 72, the owner's word, not run in a game), by Claude A: Ethan's body in step with an enemy's hold, the ladder twitch, the friend picker's text

Evidence: the owner's pictures and log of 26 Dec (03:04, 13.9994, the owner was the joiner), and the game's motion lists.

- **Held body behind Mia.** In the log her half of a hold began at 18.63, the body heard of it at 18.85 and moved at 19.23 (up to 0.3 s before the clip is told, 0.3 s of `START_DELAY_S`), then ran at speed 1 beside a boss at 1.05. READ in the files: `.._Finish_PL` and `.._Finish_EM` have the same numbers and lengths. Now: told at once (`S.fresh`, read every 0.08 s), no start delay, and the body follows the frame of the enemy beside it (`CFG.jack.holder_frame`, `pace`). For every enemy whose hold is a list under `Animation/Enemy/`.
- **The knife catch never played** ("KnifeCatch_Loop_Tree ... not played"): a tree of three loops. Its middle one, `.._Loop_PL`, plays now (number 10 -> 11).
- **Ladder twitch.** READ in `Ladder.motlist` (Up_L, Down_L, 30 frames): the clip lifts the hip 0.17 m until frame 10, the game moves the object 0.3 m from frame 12 to 22. The place is shown `root_delay` late (0.21 s in the log), the clip was not. The climber tells rung, frame and clock now (event "lad", 12 a second on a ladder); the body shows the frame of the moment whose place it stands on (`CFG.jack.lad_now`). With an older script on the other side: the old way.
- **Friend picker:** its text needs three lines, the box held two.
- **Only simulated** (`tools/lua_1399_step.py`, the real functions, the game's curve, 60 to 180 ms on the way): the hip fell back by 18.5 cm on a rung before, 3.2 cm now, 4.0 cm in the climber's own game; a hold at 1.05 stays within 1 frame. **NOT tried:** the running game, two copies, players 3 and 4 (`CFG.crew` draws them its own way: unchanged).
- **Read next** (`motion_banks.scripted_moves.counts`): `hold_followed` against `hold_alone`, `pace_jumps`, `pace_worst`, `lad_sent`, `lad_got`.

## 13.9996 (26 Dec, v0.13 alpha 71, the owner's word), by Claude A: up to 4 players over an IP address (Radmin VPN); Mia 125/125 for two

- **Host / Join is a lobby for up to 4 now.** Before, one `TcpTransport` held one joiner, and only Steam and local co-op had the lobby. New `src/ip_link.*`: an `ISteamApi` over TCP (as `local_link.hpp` is one in memory), so the lobby, Kick, Give host and players 3 and 4 are the same code as over Steam (`Config::ip_lobby`). Joiners type the host's IP; the host's "Allow only" box stays optional and takes several addresses (commas). The launcher shows the host's own Radmin address beside Host / Join. No "4 players" box to tick for it.
- **Everything goes through the host's PC**, joiner to joiner too. So Give host works, but if the first host's launcher or PC goes away, the others lose each other until it is back (over Steam they do not).
- **NOT compatible with older launchers over an IP address**: everybody needs this one. Both sides say so in the log. Steam is not affected.
- **SEEN** in `RE7MP_ONLY_IP=1 re7mp_tests` (real sockets, one PC, pretend games): four joined, the fifth told "full", a restarted joiner got the same place back, Kick, Give host, an old launcher turned away with the reason, the allow list. The private lobby simulator passes too.
- **NOT tried:** Radmin VPN itself, two PCs, RE7 running, the launcher window by eye.
- **Mia (all her fights) for "Two players": 125 % as tough, hits 125 %**, was 100/100 (the owner). Whoever had exactly that preset gets it once (`balance_rev=2` in re7mp.ini); own numbers stay. Not played.
- **Read next:** the launcher log's lines that begin with "IP:"; `re7mp_peers_in.json` on each PC.

## 13.9995 (26 Dec, v0.13 alpha 70, the owner's word), by Claude A: seven fixes from the owner's list; tried in two linked copies, no play session yet

Evidence: the owner's last session (26 Dec 03:04, 13.9994, the owner was the joiner), the bug report zips, the level files, re7.exe, then two linked copies.

- **Attic stairs button.** Every press turns the flag over (`InteractSwitch.setInteract` = successInteract, SetSwitch(not NowSwitchOn), FsmExecute). Tried before the fuse was in = "on"; the press with power = "off", equal to the other game's flag and dropped without a line. Now each message is one press (`P.is_press`) and the flag is written. SEEN: early press, power (set by hand, no fuse), second press: `SwitchOnEnd` in both.
- **Mia's stair throw for both** (`H.THROW`, letters "t" and "b" in HIT.MSG). It is her action 3, a hold, no scene. Each game has its own Mia throw its own player. SEEN: the host caught, the joiner at the other end of the basement; and the joiner alone on the stairs (asked with the game's own zone, `ThrowStairsTarget`): both thrown within 0.3 s, 7.5 s, same landing place, she goes on after it. NOT tried: players 3 and 4 (left out), one player down, how the two bodies look on one spot.
- **Mia's wall throw set off by the joiner.** `B1F2F05C -> StateCheck` skipped the step that starts the scene: row in `GS.VIA_STEP`. SEEN: the host starts c01e04_00, the wall's pieces swap in both. NOT seen to its end: the scene stood at frame 0 in BOTH copies (rooms forced on by hand; the joiner had begun it by itself). Read `Mia's wall, 3 s after the throw began`.
- **Mia's stabbing twitch on the floor.** The first guess (the clip runs past its end) was WRONG: wrap 0, it stops. SEEN: each time a player came within 3 m, the joiner's copy began the Finish hold anew and played 3/31 for a second. She is left lying now (`left_lying`). Before: 37 different frames in three walks; after: 1.
- **Fridge.** `P.run_swings` read `via.fsm.Fsm`; the four `interact_` states are in the parent's `via.motion.MotionFsm`. The door alone put the fridge's own logic (`Fsm_OpenClose`) out of step: both are set together, the first opening is one real press on the stand-in. SEEN: open, shut, open, shut from both sides, door 48 / 0 degrees, flag and logic equal every time.
- **Block while crouched.** `low_block` in `CFG.gmot.want`. SEEN with the other player's state put in by script: legs on `Hands_Crouch_Loop`, a standing block stays standing. Healing or aiming while crouched and still may have the same fault (a guess, untouched).
- **Bolt cutters.** The blades are read off the body's own clip (`P.cut_play`, `P.CUT`). MEASURED with a cut sent by script: open to 45 / 53 degrees, shut in 0.16 s (the game: 0.17). The look was not judged by eye.
- **Noticed, not fixed:** in the title's main menu both games say "Wait: ... is in the GUI_menu (nothing can be used until they close it)", and a chapter jump there is refused as "a game menu is open".
- **For the next two-copy test:** started from the Claude app the copies close after 6 s (the app has its own copy of HKCU, Steam's process number is 0 there): start them from the Terminal panel. Go in through Continue, not by a jump from the title. Load each room once (`Chapter/...`, not `LoadTemp_...` too).

## 13.9994 (26 Dec, v0.13 alpha 69; released without a game test, the owner's word), by Claude 2: the launcher tidied up

All asked for by the owner in one message. Launcher only, except one small reader in the script.

- **Log:** hidden unless `show_log=1`; "Show log" / "Hide log" at the bottom left makes the window taller / shorter (`set_log_shown`). While hidden, the newest line stands beside the button, so a problem is still seen.
- **Co-op saves:** the "Keep co-op saves separate" box is gone, always on; `separate_saves` is taken out of the ini, so a player who had it off gets separate saves too. The "Co-op saves..." button stays.
- **Your name:** beside the IP address, only for Host and Join. Over Steam the Steam name is used (`my_name`), also when a name of their own was typed before; the box counts only when Steam's name cannot be read.
- **Balancing:** the switch is on the main page too, with its button beside it. **ON by default for everybody:** new key `balance_on`, because every older launcher wrote `balance=0` for players who never touched it. Somebody who switched it off on purpose has to do that once more.
- **Speedrun mode:** a box on the main page, off by default (`re7mp_speedrun.json`, read by `H.update_speedrun` like the boss bar's). The launcher's box counts each time RE7 starts; the box in the F2 menu changes it until then. Only the host's counts.
- **Room:** the Ethan's friend row stands where the IP address was (that mode has no use for it), so its empty row is gone; `kLogUp`.
- **SEEN:** the window in Host, Join, Steam, local with 2 and 4 players and Ethan's friend mode, log shown and hidden, both balancing switches together, the speedrun file written. **NOT tried:** a session started with it, the script reading the file in the running game, light mode of the window, a small or scaled screen.

## 13.9993 (26 Dec, v0.13 alpha 68), by Claude 2: speedrun mode

- **New (`CFG.srun`, message kind 90; the owner approved the plan, then changed one point).** The host ticks "Speedrun" in the in-game menu; the next new game is timed, top left, the same in all games. The host's game keeps the clock.
  - **Start:** all players on their feet beside the car: chapter 2 was passed (no save stands there) and `c01_MainFlow` is 50 (25 = still in the car). **End:** chapter 17 (`EndingMovie`). Eight splits, read from each part's own end number (seen in nine saves).
  - **The owner:** "the splits should trigger when one person gets there so that one game falling behind wont punish them because of the mod quirks". So the FIRST one there makes the split, the ending too.
  - The clock stands while anybody loads. Retry changes nothing. A crash does not end a run: it goes on when both load their save, and the time the game was closed counts (`re7mp/speedrun.json`, which also has the best run for each number of players, difficulty and BioRand or not).
  - **Off during a run:** balancing with supplies and rules (`R.balancing`, comes back after it), the story pull and the guest house door's move (`R.shut_out`), F3 and F10. **F4** asks for a second press; only a teleport that really happened makes the run not valid. After a door shut one player out it is free for 60 s: without the pull they would have no other way in.
  - Not valid too: a save loaded from the title that is further on than the run.
- **SEEN in two copies:** start in both at the same moment; clock standing during loads; two splits; the joiner alone making a split and the ending, with the film starting; best time saved on both; balancing off and on again; F4's warning, and a refused teleport costing nothing; a run going on after a restart (by accident, in a new game: fixed).
- **Only simulated** (`tools/lua_1393_speedrun.py`, 33 checks): a teleport that happens, the save from further on, the free F4, the crash with its closed time. **NOT tried:** a whole run, an online session, three or four players.
- The moves to a cutscene that plays for both are still made during a run: without them the scenes break.

## 13.9992 (26 Dec, in v0.13 alpha 68), by Claude 2: Marguerite's stealth, and why she circled the other player

- **The owner: "marge is doing ringarounds of the other player when one person gets caught". Cause PROVEN (counted in two copies), fixed, SEEN fixed.** On Mia's tape her last question before the grab, `app.Em3100.Evaluator.IsRayCheckTarget`, throws a sphere at her target in which BODIES count (`IsPressCheck`). With the other player in the line it said no 1571 of 1572 times, 2.2 m from both, for over 80 s; the 13.13 rescue only looks within 1.6 m. `A.ff.ray`: a "no" is asked again with the game's sight ray, which only walls stop. After: she grabs as soon as she arrives, and both get the game over (host caught, joiner caught, both side by side).
- **"She always goes for me": the joiner was judged by our guesses, the host by her own senses. Fixed, SEEN level.** Her numbers are in `app.AI.AIVisionSensor._CurrentParam`, one set for each place and difficulty: tape 7 / 8 / 9 m, old house 10 / 12 / 15 m, 120 to 180 degrees, 2 / 1.6 or 1.5 / 1 s in sight before it counts. Ours: 12 m, 120 degrees, no time at all. `A.sense` reads the set she uses at that moment. Seven situations in the old house, host and joiner: the same answer in each, 1.4 to 2.0 s; behind her back neither is seen; a player who slips behind a wall is given up after 4.0 s (host) and 4.4 s (joiner; 10.2 s when `TargetLifeSec` was taken for it).
- **Hiding places of the tape, SEEN with a control:** crouching in the ring of boxes (joiner) or the indoor place (host) with a clear line, 2 to 3 m in front of her: ignored for 8 s. Standing up there: noticed, caught.
- **Old house:** no circling; she stops 3 m off and sends her insects (that grab is not used there).
- NOT seen: easy and hard, an online session, players 3 and 4, a whole walk through either place without the rig. House Jack still goes by the old guesses (`A.SEE_M`): his numbers can be read the same way.
- Asking `calcSensibleTimeSec` from Lua throws. `tools/lua_1320.py` stops at a missing `CFG.episodes` in its stand-in world, not at this change.
- **Rig:** `oldh.sh` (old house with her patrol), `parity.py A|B 0,1,..` (the situations), `loset.py`, `mrec.lua`, `mput.lua`, `mretry.sh`, `mclear.lua` (clear lines: check them first, a wall made my first hiding tests worthless), `msens.lua`.
- **Speedrun mode (the owner, 26 Dec):** noted in `ROADMAP.md`, "Special modes". Plan first, nothing built.

## 13.9991 (25 Dec, in v0.13 alpha 68), by Claude 2: the newest RE8 release notes on the RE8 page; the 21 merge prepared

- **New (launcher only, the owner's wish): the notes of the newest RE8 co-op release fill the empty space of the Resident Evil 8 page.** They come with the update check that was already made (`g_re8_check.notes`), no second request. `plain_release_notes` (`re8_coop.cpp`, tested) takes GitHub's markup out and joins hard-wrapped lines. With "Check for updates when this opens" off nothing is fetched and the box says to press Check now.
- **SEEN** with the real v0.6.5 notes: Windows and dark, the Linux page and light, and the box before any check. NOT seen: a failed check, a screen with scaling, a real Linux machine.
- **Trap:** the log starts one folder row (36) higher than `kLogTop` says since 13.15; the box covered the credit line at first.
- **21:** `docs/MERGE_21.md`: what to ask the modder who may merge a 21 mode, where it plugs in, what of ours gets in its way. Nothing built. Message kinds 85 to 89 are kept for it.
- The script itself is unchanged but for the build number. Launcher tests: all but the known `core_tests.cpp:1344`.

## 13.999 (25 Dec, v0.13 alpha 67), by Claude 2: the untried parts of alpha 66 and some older fixes, tried

- **Fixed: the cut-off hand grew back.** With one of the four new characters the whole hand was drawn while Ethan's was cut off. Now Ethan is back for that time, as for the hurt leg (`CFG.myself.want`, `CFG.armcut.read_mine`). SEEN with the state set by hand, not in the story.
- **Fixed: one missing character blocked all of them.** Without End of Zoe the infected Zoe's files never load; after 5 tries no character worked for the session. Now only that one is given up after 2 tries, said on screen, tried again when chosen anew (`S.bad`, `BAD_MAX`). SEEN with a file name that does not exist: no crash, Ethan in both games, Jack works afterwards.
- **Fixed: the two red lines of a downed player lay over each other;** the second one names F8 now. The new place itself was not looked at.
- **SEEN, no change (own body as the four characters):** healing (all four), a down, bleeding out, spectating (nothing left hanging), F8 revive, a shared Retry (back after 0.5 to 2 s), ladder (same picture as Ethan), crank, seven quits to the title and back in each copy. Still not seen: tapes, a headset.
- **SEEN for the first time: Ethan's friend (13.69, 13.70)** in one copy with `re7mp_cli --loopback`: he loads, follows, copies the gun, takes ammunition and medicine, shot a Molded dead (15 hits, 1 reload), heals at 40 % and below, helps up in 5 s with Molded around, gives things back, is hurt once per swing (32 while blocking, 80 otherwise).
- **SEEN: crank let go by a real Molded hit** (13.84): the joiner's crank stops with it and can be used again. **Shadow puzzle (13.65), the axe in the yard:** the camera 14 m under the ground, the body stays at the board for the other player.
- **A crash that is the rig's:** `giveid.lua` (an item made by script, then `Inventory.addItem`) crashes the copy at the next quit to the title, again on the first repeat. The mod has not done that since 9.33.
- **Rig:** `solo.py SLOT [CHARACTER]` (one copy with Ethan's friend), `qloop.py` (quit and continue, many times), `film.sh OUT N CMD`, `lad2.sh`, `limb.lua`, `healkey.lua`, `frs.lua` / `frh.lua` / `frq.lua`, `prw.lua`, `mturn.ps1` (turns the view sideways).

## 13.998 (25 Dec, v0.13 alpha 66), by Claude 2: six more balancing options, and chainsaw Jack's toughness counts for the chainsaw

- **Chainsaw Jack: "tougher" never counted where he dies** (the owner: "I also dont think jacks chainsaw fight health is increasing"). Read in re7.exe: with the core open his hits go to `app.Em8010.Em8010Core.calcDamage`, which gives back the plain damage: no AttackRate, no difficulty step. Only his stagger (on his feet) was scaled. `CFG.bal.core_install` scales the hit on its way in, in both games, by our part alone (`core_k`). SEEN in two copies with him awake and the core set open, a hit of 100: before / off 100, chainsaw 160 % with bosses 80 % = 50, 250 % = 32, the same on host and joiner. His health NUMBER does not change: hits take less of it. NOT tried: a whole fight, real chainsaw swings.
- **So the presets' 160 % for him is felt for the first time** and was only ever a guess: his core takes about twice the hits at "Two players". Ask how it feels before changing it.
- **Six options** (tab "Supplies, players"): ammunition / healing / crafting apart, each kind of ammunition on top, bleed-out and revive numbers, "both players get every item", friendly fire strength, the Molded's pause between grabs. Table and traps: BALANCING.md. New message kind 84 (supplies); next free 85.
- **SEEN in two copies:** supplies as set in both games; grabs 7 -> 21 s and back; "both": the item stays for the other player; friendly fire 40 % took 40, 100 % took 100, 0 % nothing; a down with 90 s, up again after 5 s with 60 % health; the player's own numbers come back when it is off.
- **Friendly fire never takes the last point of health** (since 9.31): it cannot put anybody down by itself. Left so.
- **Launcher checks:** all but the known unsteady one (`core_tests.cpp:1344`, reconnecting over TCP).
- **Rig:** `saw2.lua` (wakes chainsaw Jack in front of me after the folder "Em8000" was activated), `saw7.lua` (core open, a hit of 100 through the game's own sums, `T.sum`).

## 13.997 (25 Dec, in v0.13 alpha 66), by Claude 2: Jack, Marguerite, infected Zoe and Grandma Eveline to play as, my own hands too, the ammo line

All seen in two running copies, all from the game's own files.
- **Four new characters** (`CFG.who.LIST`, `files = true`: never copied from the enemy in the scene; `CFG.load.KNOWN`, `MDF_OWN`; launcher `character.hpp`, `bot_logic.hpp`). Infected Zoe is `CH9/.../em6800`, head `em6850`: End of Zoe's files; NOT tried on a PC without that DLC (the script falls back to Ethan when a body does not load).
- **Hair** (the owner: "The hair looks strange"): the cloth hair has a helper material "lambert1", switched off (`CFG.body.no_helpers`).
- **No gun in the hand** (the owner) was a bug for every character: the three tries were used up in one moment while the body was still loading and had no joints, then never again. Waited for now (`body_wait`).
- **My own body as that character** (the owner's idea): `CFG.myself`. Ethan stays, only his skin is off (`via.render.Mesh.set_Enabled`); a body without a head hangs on his joints (156 of 156 fit). `IgnoreDepth` puts it in the first-person layer, else gun and watch lie over the hands (the owner saw it when blocking). Made twice the first time (files, textures). SEEN: blocking, looking down, a chapter load and the car opening in both games, back to Ethan for a cutscene (forced by hand) and with "Automatic". Built, NOT seen: spectating, a headset, a hurt leg, the cut hand, tapes, healing, ladders, a long session. Only these four; Mia, Clancy, Chris, Zoe, Joe, Pete and Andre still change only what the other player sees. Switch: in-game menu, "Who I am" (`re7mp_myself.json`); `my_own_body` in the debug file.
- **The ammo multiplier works** (the owner was not sure): 160 % gave 6 for 4 shells, 16 for 10 bullets, 3 for 2 grenades, 1 then 2 for single bullets, in both games. Said on screen now ("Handgun ammo: 16 instead of 10 (supplies 160%)"). It does nothing while nobody is connected; that is said once at a pickup. A full small stack (5 grenades, 5 herbs) cannot grow; burner fuel is left out on purpose.
- **More balancing options:** proposed, not built, the owner picks. Cheap and safe: ammo / healing / crafting apart, each kind of ammo apart, bleed-out and revive numbers in the launcher, "both get it" as a host rule, friendly fire strength, pause between Molded grabs. Traps when adding: `balance_values_from` must also accept today's 23 values or everybody's presets are lost; only 7 control ids are free; kind 59 is cut at 180 bytes.
- **Rig:** `addch.lua`, `dropn.lua` + `pickdn.lua` (a box with N in it, taken), `cnt2.lua`, `mewatch.lua`, `mlook.ps1` (turns the view), `vst.py`.

## 13.996 (25 Dec, v0.13 alpha 65), by Claude 2: the script costs less than half (the owner: 60 fps is the standard)

- **Measured, quiet play in the old house, same place before and after:** two copies 5.8 -> 2.4 ms of script a frame, no limit 92 / 101 -> 119 / 127 fps. Limit 60, Light mode: four games 46 to 51 -> 55 to 58, three 54 to 57 -> 57 to 58. The rest is spread over many parts below 0.6 ms.
- **Bridge files stay open for writing** (`FILES.put`, over the short `FILES.bwrite`): opening took 2.73 ms, writing 0.03. Written over in one piece, filled up with blanks, opened anew every 10 s. `Bridge::read_changed` reads again when the file changed while it was read. Windows shows the new time stamp of an open file at once (200 of 200).
- **"root" (where the body stands) is told 3 times a second while standing still**, not 20: it was 21 of 25 messages a second. Full rate from the first movement and 0.4 s after the last (`ROOT_REST_S`, `ROOT_REST_GAP`). SEEN with a really walking host (stop and go three times): the shown body 0.2 cm off his path on average, 5.5 cm at worst, 0.17 s late.
- **`gpart.apply`** read the names of all joints of the body on every frame (0.75 ms): once for each body now.
- **Story flags and the round over all menus go by time, not by frame:** a pass over the 668 flags takes 0.2 s (0.09 at 60 fps before), all menus 0.45 s; the real menus are asked 20 times a second as before (inventory noticed in 0.01 s).
- **SEEN still working:** a flag in under 0.5 s, a nest burnt by the joiner (789 / 790), gun in hand, inventory, bodies of all four in place through the real launcher.
- **NOT tried:** a fight with four games, long sessions, two PCs. **Look at first if something is late or missing online:** `write_opens` against `writes` in the debug file, and `CFG.low.nr` (`rested`).
- **Rig:** `twin/fprof.lua` (every module timed on its own, run it three times), `twin/whosends.py SECONDS`, `twin/wrec.lua` + `walkcmp.py` (the shown body against the real walk).

## 13.995 (25 Dec, in v0.13 alpha 65), by Claude 2: four on one PC: equal quarters, bodies hidden when close

- **Four games in a loaded save, for the first time** (started by the launcher, the owner's PC: 32 GB, 6 cores). Reserved 50.7 GB at most; the page file grew by about 13 GB. Frame limit and Light mode reach all of them, with 3 and with 4, also while playing; 120 is held at 60 with 3 or 4.
- **Four players: a quarter of the screen each** (the owner: "4 players must be equally divided amongst the screen"), 1 and 2 above, 3 and 4 below, vertical or horizontal split. Three as before (player 1 half). "A screen each" with a second screen is unchanged: player 1 has one alone. SEEN: 1280x720 each on 2560x1440.
- **A body that is too close is hidden for players 3 and 4 too** (the owner: "is the proximity hide working for 4 players??"; it was NOT: only the first other player's body had the rule, `CFG.mp.frame` used `close` for the stick figure alone). SEEN wrong and SEEN fixed in four games, and all back when apart. `p.close` keeps it hidden for 6 cm more, against flicker.
- **60 fps is what the owner wants** ("30 fps is not great", "60 is usually the standard"). At the limit of 60 with Light mode: 2 games 58 to 60, 3 games 54 to 57, 4 games 46 to 51. The processor is the limit, not the graphics card.
- **Where the script's time goes** (four games, standing still; `CFG.perf.marks` over 8 s, some parts counted twice): host about 9 ms a frame, joiners about 6, of 16.7. Largest that look avoidable: "flush messages" 1.25 ms in every game (`flush_messages` writes a 3 KB file up to 20 times a second, about 3 ms each time, in quiet play too: find who sends all the time), "phase: weapon mesh" 1.0 ms on the host against 0.08 elsewhere, "world modules" 0.8 to 1.0, "menu" 0.4. NOT changed: the message file is what online co-op runs on too.
- **Rig:** `private-tests/local`: `four.py OUT` (all four windows in one picture), `pf.lua` (run twice: cost per part), `load3.py SLOT PLAYERS`.

## 13.994 (25 Dec, in v0.13 alpha 65), by Claude 2: splitscreen frame limit and Light mode

- **Launcher, Local / split screen page:** "Frame limit" (30, 40, 60, 120; starts at 60) and "Light mode", on the row of the name (`IDC_LOC_FPS`, `IDC_LOC_LIGHT`; ini `local_fps`, `local_light`). Sent in `re7mp_local.json` as `fps` and `light`; without them the script keeps its old rule.
- **Script (`CFG.localcoop`):** `calm` keeps the chosen limit (never below 20; 3 and 4 players at most 60), `lighten` sets the game's upscaler to Performance and puts the earlier value back. That value is kept in `re7mp_light.json`, in case RE7 writes the changed one into its own settings. Both looked at once a second.
- **SEEN, games started by the real launcher:** 60, 30, 120, 40 reached both games within 5 s, real frame rate the same; Light mode on and off while playing; both held after Stop, Start and a loaded save; 1280x1440 each without a frame; the normal game's `re7_config.ini` unchanged. Light mode saved 18 % of the graphics work there (17 to 19), 25 % in the first measurement.
- **NOT tried:** two real players, other graphics cards. (3 and 4 games: 13.995.)
- **Rig:** `private-tests/local`: `tick1.py ID` (a real click on a box), `lim.lua`, `gp.ps1`, `shut.ps1`. A first Start there writes `re7mp_ready.txt` into the splitscreen save folders: take it out afterwards.
- **Launcher tests on Windows:** one check fails now and then here (4 runs of 5 on 25 Dec, passed on 13.996), `core_tests.cpp:1344` (TCP: the joiner after the host went and came back), also in the version before this change (3 runs). Not looked into.
- Design and numbers: `docs/superpowers/specs/2026-12-25-splitscreen-light-design.md`. Plan for the non-RT game: `docs/NON_RT_PLAN.md`.

## 13.993 (25 Dec, in v0.13 alpha 65), by Claude 2: burnt nests, the fall from the breaking ladder; guest house and Andre checked

All in two running copies.
- **A burnt nest stayed at the joiner with 1 health (SEEN 2 of 2, fixed, SEEN fixed for a fire of the joiner and for both at once).** The copy was killed when the host's died, but its own fire (slip damage) wrote the old health back 2 ms later (`setHealth`). `CFG.molded.put_out` before the kill; `CFG.deadhide.update` looks for 2 s and kills again (`came_back` in the debug file: 1 in the test). Molded end by the same function, so their "stuck on 1 hp" may be this too: NOT shown.
- **"Destroyed" was never told by the host:** `CFG.burn.step` asked a made-up record without a health part. `nests_told` counts now, and a destroyed nest stays destroyed in both. Nests Marguerite lays have no spawn id (`_n1`) and are not touched.
- **The fall from the breaking ladder (SEEN wrong, fixed, SEEN fixed):** the event has two active banks, both number 0 (`Ladder.motlist`, on top `sm0089_PL.motlist`: 1, 10, 11). Only the first was read, so the 818 frames of the fall went out as an ordinary last rung. `CFG.jack.OVER` / `over_list`; `J.s.told` is what is told. A list on top that is not in the table is written in the journal ("a second list lies on top of"): look for that line in reports. Left: about 0.5 to 1 s of a standing pose when the lists change.
- **Guest house after the mine (`c04_3_Main` 40): no change needed.** Host first and joiner first, the other one on the stairs or in the hall: Mia, Eveline, living room, fight, upstairs run in both within 0.1 s; `c04_3_Main_EvelynAngerEventEnd` is shared; who comes up later gets Eveline's scene then. Not shared on purpose: `40_Earthquake_ON`, `40_FbBGM_P2_Stop` (sound and shaking where you walk). The living room scene was 14 s for the host and 31 s for the joiner; I had moved the host during it, so that is probably the test.
- **Andre: no change needed.** Set off by the joiner he rises at the same spot on the host (21.3, 24.0), by the joiner and not in front of the host. His trigger zone is dead in a jumped-to room, so it was fired by hand; the walk itself is not shown.
- **Rig, new:** `nfire.lua`, `nfst.lua`, `hprec.lua`, `gh40.sh`, `gh41.sh WHO "x y z"...`, `g.sh`, `andfresh.sh`, `fall2.sh WHO`, `keyhold.ps1` (holds a real key), `clipinfo.lua`, `load.ps1`. `via.Application.set_MaxFps(0)` stops the game for good: 600 is "no limit".
- **Splitscreen, measured only** (two copies, old house, 1280x720, low): no limit 85 fps = 5.6 of 12 CPU threads and 42 % GPU; 60 = 3.6 and 27 %; 40 = 2.3 and 19 %; 30 = 2.3 and 14 %. About 8 GB reserved and 2.2 GB in use per copy, 3.3 GB of graphics memory. `FramerateSetting=FIX60` is already written into player 2's copy (`src/local_coop.cpp`). Nothing built, the owner picks.
- **NOT tried:** Bedroom's last visit, `21` beyond its start (the owner's), the joiner's finishing grapple on the swamp man.

## 13.992 (25 Dec, v0.13 alpha 64), by Claude 2: the Versus line on the recorder

- **The owner: "versus disappears when moving the tape", "it also says new game when you load up but when you move it fixes it". Both SEEN, fixed, SEEN fixed.** `set_ItemMax(8)` puts the list back to row 0 with NEW GAME in every slot and moves the choice from Continue to New Game: the choice is put back now. A scroll writes the row's message id over our words while `get_Message` still answers them. `CFG.versus.slots` runs just before the recorder is drawn and goes by each slot's `ListIndex` (the way described in the co-op playbook for coop-re7): ours gets its words, every other slot its own row's id.
- Tried on the title: a full round down, back up fast, Options and back, OK by a real key. (`press.sh Decide` does not reach the hook on `isSatisfy`: use `keyb.sh 13 28` for that line.)

## 13.991 (called 14.01 and 14.00 in the comments and commits; 25 Dec, v0.13 alpha 63), by Claude 2: every DLC looked through in two copies, Marguerite's runaway body

- **Ethan Must Die is always shared fate** (the owner: "one person being downed should always kill both since this is meant to be super hard mode"). `death.now()` is the rule that counts right now: 2 in chapter 34, else the host's choice (`death.mode`). Every check of the rule asks it; the settings keep `death.mode`.
- **"Try again" (SEEN on 14.00):** the host's Yes works, but the joiner's level started again BEHIND their own "Try again?", which stayed, with the blurred death picture under it. `requestRestart` alone does not end the results (`Cp7GameEndControl`). While they are up the other player's Yes is now a Yes in my own box (`CFG.retry.tape_*`).
- **The host was thrown out of the level (SEEN):** the joiner's opening scene started while their game loaded, told from (0, 0, 0), and the host was "moved 32 m" there. A scene told from (0, 0, 0) moves and plays nothing now (`CFG.story.receive`).
- **Nightmare's workbench (the owner: "it can freeze one person's game"; SEEN):** the player at it had `GameManager.get_IsPause` on, the other game ran on. The pause note has a new word, "bench": both games wait.
- A results page (`Cp7ResultBack`) no longer counts as a menu that holds the other player.
- **Scissors Jack (`Em8001`) followed nobody (SEEN, fixed, SEEN fixed):** his status part is `app.Em8001.Em8001Status` (the only enemy with that long name), so the host sent him as "no Status component" and the joiner never drove him. Now same moves and places in both, hits of both count, he dies in both.
- **0 health and not dead (SEEN):** `addManualDamage` (the host's enemies' blows on the joiner) takes the health but starts no death. `pstat.zero_tick` ends the game after 1 s when nobody is held at 1.
- **Two episodes (SEEN):** `CFG.episodes`: deaths and Retry count only in the same one; a line says where the other is.
- **Daughters (SEEN):** a save made while being caught kept `c07_4_GameOverEvent`; every load ran into the scene. Switched off while loading (`CFG.daughters.clear_caught`).
- **The flags of Not a Hero and End of Zoe live in a second hub** (`GlobalUserData.get_DynamicVariablesHub`), never read before. `FG.DLC_SETS` names what is shared (145 and 54 flags); read anew after each load (`FG.take_dynamic`). "A battle is on" flags are left out: one was kept in a save and handed on. `c08_Main_BossRoomEnter` brings the other player in.
- **Not a Hero:** `Em4460` never sets `isStarted` (shown by body now); Lucas's scene by `KickPreBattleEvent` in both; his gas = kind 83 `1`/`0`; the ending = kind 83 `e|chapter` (`CFG.ending`; the step itself got through when it was tried, so the message path is NOT seen).
- **End of Zoe:** `Em6400CH92Battle` / `CH94Battle` are roots now. Scene scripts: rows in `GS.RUN_ON` (cure, camp, Zoe's cure, chase, coffin, tunnel, last fight, its end, ending) and `BY_SCRIPT`. SEEN: cure, Zoe's cure, chase, coffin, last fight, its end, ending. NOT seen: `200_BetEvent`, the tunnel; Not a Hero's `300_ReleaseBomb_Proc`, `100_Kick_c08e20_0x`.
- **The swamp man never dies by health** (`get_isEnableDie` is a constant false): a grapple ends him. Whether the joiner can do it is NOT known.
- **Marguerite's runaway body (SEEN, fixed, SEEN fixed):** after her throw on the joiner `app.Humanoid` kept her feet and hips at the old spot; `mtree.shift` then moved her further each frame without a limit (4500 m). Limit in `shift`, the part is off when it pulls more than 1 m (`mtree.feet`). Most likely the cause of 13.96 too. Four throws after it: 0.5 m at the most.
- **NOT tried:** Bedroom's last visit (`300_Mother_Appear_Last`), burning nests, guest house after the mine, Andre's walk, a real fall from the breaking ladder, `21` beyond its start (the owner's).
- **Rig, new:** `dst.sh`, `dno.sh A|B FLOW NO`, `nahgo.sh 1|2`, `nk.sh KIND NTH WHO`, `setf.lua`, `b64.sh`, `zcure.sh`, `tools/pakread/dlc/{evs,fid,uvar}.py`, `chain.sh`. A part jumped to with `sendNo` no longer moves on by itself.
- **Rig:** code 53 is Steam's "start me through Steam". It came at a start with next to no memory left to promise; `twin.py` now looks at that number too. AppXSvc had let go of its 27 GB by itself in the morning, no restart was needed.

## 14.00 (25 Dec, pushed, NOT released, not run in a game), by Claude 2: Try again in the tapes, enemy names of Not a Hero

- **"Try again" after dying in Nightmare was a softlock (SEEN on 13.99).** The game's restart calls `newGameRequest_Chapter7` itself; the mod held it as a new episode and made it again 3 s later, with the tape loaded: flags wiped, both stood in the opening scene, wave 5's scripts ran on. The call passes now while a shared restart runs. NOT seen after the change.
- **Not a Hero:** `Em4000Blade` is known by name, `Em4400`, `Em4450`, `Em4460`, `Em4600` are no bosses, `Em4400` has a fall. Read in its level files, NOT run.
- **Nightmare on 13.99, SEEN:** waves 1 to 5 in step in both, wave 2's Jack dies in both, an oil can and a gas trap built and set off by the joiner go off in both, the scissors Jack executes the host and both get the same results page.
- **OPEN, scissors Jack (`Em8001`):** the joiner's stood up to 2 m off the host's once he fought. With him called out on the host alone the joiner had none. The log never says the joiner took him over (that line is capped, so this is no proof). Next: `requestSpawn` in both, then read the joiner's record of him.
- **NOT reached:** Bedroom, 21, Daughters, Not a Hero, End of Zoe on this build; the main game's rest (13.97's list below).
- **Rig:** the `py` launcher very likely made Windows' AppXSvc grow (27 GB, 117,000 handles) until both copies died; `private-tests/bin` calls Python directly. The service still holds the memory until a PC restart. Copy A then quit with code 53 and the installed game started 7 s later: find out why before the next start. `GameFlowActiveControl.sendNo(600)` on the host jumps to a wave (`twin/sendno.lua`), the joiner follows. Level files of Not a Hero and End of Zoe are extracted (`tools/pakread/dlc/v3`, `v4`).

## 13.99 (25 Dec, v0.13 alpha 62), by Claude 2: Ethan Must Die, Jack's 55th Birthday, a Versus line on the title's recorder

- **Ethan Must Die (`CFG.imd`, chapter 34, message 81). Played from start to "ETHAN SURVIVED" in two linked copies, both ending with the same time.**
  - The player is `Pl0000_IMD` and was never recognised: no body, no health, nothing. Now in `is_player_name`, `CFG.who.of_object`, `CFG.who.in_dlc`. Its Molded are `Em4200_EMD_BIG` and so on.
  - The 57 box spots were drawn by each game for itself (38 against 39 used, other kinds). The host's draw is sent (`b|seed|one sign a spot`), the joiner's differing boxes are thrown away and made again; what is in a box comes from the seed and the spot (`getDropItemInstance`, `getRandF`), so both find the same. What falls out is each player's own (`items.crate_note`).
  - Shared: broken boxes, bombs that look like boxes, the legendary chest, gas traps, wire bombs, turrets. A trap used up while the other game has not loaded that room is put away there later, without a blast.
  - Seen by itself, with no work: level scripts 0 to 600, enemies, their health and kills, the greenhouse key, Marguerite, both dying, Retry (a new draw, the same for both).
  - Known: the fat Molded on the hall's balcony can not be killed before it wakes (the game's own rule, the host's own hits neither).
- **Jack's 55th Birthday (`CFG.party`, chapters 20 to 29, message 82).** The player is `Pl2000_Birthday`, the Molded `Em4000Extra`: neither was known.
  - The other player's menu follows into the same stage (its own OK, asked for it; a stage not won yet is open while following), the party starts for both when one crosses the line, gates let Molded out for both, a time bonus stops both clocks, the joiner's clock is moved to the host's when it is off by more than 0.7 s (`LimitTime`).
  - Food is there once (`items.name_shared`: food + digits). A meal needs nothing: the item use sync repeats it. Told a second time it counted twice, so `DeliverPoint` and `Em3090` are in `GS.SKIP_NAMES`.
- **Versus mode (`CFG.versus`):** an entry with step 0 in the title list's own `_StepParam`; the game does nothing for step 0. Its words are written on the recorder, OK shows UNDER CONSTRUCTION for 3 s. Seen.

## 13.98 (25 Dec, v0.13 alpha 61), by Claude 2: the garage car's key for both, Resident Evil 8's bug report, more of the untested fixes tried

- **The car key (the owner: "Make the car key a shared item too").** One pick-up, a key for both. Each needs their own: WaitPlayerInCar asks the bag of the one in the seat, PlayerStartEngine takes the key out of it. `items.COPY_NAMES` / `items.take_mine`: the other game runs the game's own pick-up (`InteractObjectBase.insertInventry`) on its own lying key; no room = it stays lying there. A key left over is taken out when the fight is over (`items.copy_over`). A BioRand seed: each player's own, as before. SEEN: host picks up, the joiner has one 0.04 s later, gets in, starts the engine, drives; the host stays free. Seen by hand only: the left-over key taken out.
- **Two steps with one name (found on the way, older than this).** Fsm_GarageBattle has two `CheckPlayerGetInto`. The host's was copied by name and found the wrong one: the joiner's car started without a key and without getting in, Ethan stood beside it with his hands on the wheel. Now each player's own step (`GS.OWN_STEPS`). Look for other scripts with doubled state names when a copied step does something odd.
- **A player drives, the other watches:** SEEN both ways round, the watcher is not moved and gets none of the driver's steps.
- **Resident Evil 8, "Report a bug" (the owner gave the text):** the note, the whole re2_framework_log.txt, reframework\data\coopnet_status.txt and reframework_crash.dmp go in AS THEY ARE (names and Steam IDs stay in); the window says so before anything is made (`kRe8ReportNotice`), the note lists every file with its age. Resident Evil 7's report still takes names out.

- **Tried in two copies (from save 5, rooms loaded by hand):** the burning straw doll is the real one, in the other body's hand, in both games at the same spot to 1 cm (`CFG.anchor.pin`); the candle on the cake brings the other player over 10 m within a second and both cakes run in step (`CFG.bday.bring_tick`); the crawler's wall goes in both games (`40_EmGen4100_Bossbeyamae00`).
- **Rig:** `use.lua` uses an item on a lock as the item menu does (`app.ItemSelectReaction.tryUseItem`): what README_PLAYTEST calls "not possible yet".

- **Fuse cabinet (BROKEN in 13.97, repaired, seen):** the joiner cut the chain, the host's log said "its drawer: free", but InteractDrawer was still off. It is switched on directly now (`CFG.house.cabinet`), the host opens it, the other game follows.
- **VR Reloaded 1.0.3, read against `addons/vr.lua` (nothing of it copied; its author's permission is still awaited; NOT run together):** it picks things up with the game's own calls (startInteract, never insertInventry), so item sharing should hold; its holster zones are at the body, none over the head, so the left hand's keys (hand up + grip) are free; it blocks PlayerGun.tryReload and reloads by hand, so the other player sees no reload clip (looks only, open); both hook HitController.addManualRequest for blows as before. ONE CLASH, changed: a magazine, slide or item in a hand is held with the grip, which could begin a revive or the left hand's keys: `V.hand_full` reads its globals (`__vr_ammo_in_left_hand` ...), never writes them.
- `tools/lua_1355_vr.py` compared the route lists word for word; it asks for kind 65 only now.

- **Pete in the tape (seen):** the host's Pete takes the kitchen walk, the joiner's follows with the joiner more than 20 m away outside (`CFG.house.pete`). `GS.state` can not read his script's Japanese step names (nil); H.pete reads them itself. Joining the tape by the question works.
- **NOT tried of 13.97:** Marguerite's throw on the joiner at 1 health, burning nests, the guest house after the mine (visions), Andre's walk, a real fall from the breaking ladder, the DLC bosses, anything with a headset. Mia's opening is the owner's.

## 13.97 (24 and 25 Dec, v0.13 alpha 60), by Claude A, three helpers and Claude 2: the open lines of the owner's bug list, Not a Hero, End of Zoe, balancing checked in the game

The owner stopped Claude A here so that Claude 2 goes on. All of it is on `alpha` (build 13.97, ALPHA still 59); `w-house`, `w-old`, `w-ship` are merged and nothing is left in them. The helpers are finished; what they reported is below in full. **Seen** = seen in two linked copies. Everything else has NOT run in a game: do not call it fixed.

### Seen in two copies

- **Balancing works.** The game's own damage call, the owner's "Two players" file: a player loses 140 -> 175 of a hit of 200 (125 %), a hit of 100 on a Molded does 130 -> 97.5 (75 %), greenhouse Marguerite 85 -> 68 (80 %) and 34 with toughness 200; the joiner's hit comes off once; stagger, speed, attackers at once (host) as set; switched off = the game's own numbers exactly. Not tried: supplies picked up, pausing while one is dead, a whole fight.
- **Not a Hero** (title > Extra Content, chapter 35): the first one in waits (9 s) for the other; each sees the other's Chris. Found and changed:
  - Its enemies were NEVER shown to the joiner: they carry `app.CH8Em4000Status`, the script looked for `app.Em####Status`, so every one was sent as "a placeholder" (flags 5). All such patterns are `[CH89]*Em` now. Seen after: the Molded in both games within about 0.1 m, both players' hits count, dead in both. End of Zoe has the same names (`CH9Em`).
  - Chris stood with his arms down: only Ethan, Mia and Clancy were read (`CFG.mbank.OWN_BANK`, `motion_of_player`, `CFG.gmot.capture`). Seen after: walks in his own clips, gun up.
  - Balancing did nothing to damage there: it asks `app.CH8BattleRankManager` (`CFG.bal.set`). NOT seen after the change.
  - What the joiner sets off is told to the host (`CH8EnemyGenerate` in `CFG.spawns.install`). NOT seen.
- **The table in ROADMAP "which hooks the DLC skips" is too dark** (read in re7.exe): `CH8PlayerGun.shoot` / `tryAttack`, both `doDie` and `CH9PlayerGun.tryAttack` call the main game's, so our hooks run. Really left out: `CH8PlayerGun.tryAimStart`, `CH9PlayerSequenceManager.updateActionTrack`, `CH9PauseMenu.updateStepRestart`: hooked now, NOT run. Not a Hero's own Retry (`CH8PauseMenu.CH8updateStepRestart`, `CH8SaveManager`) is not shared.
- **End of Zoe** (chapter 37): started with New Game; both stood in it as Joe (Pl9000) at the same place (-20.8, -4.1, 204.0) with the other's body made. Stopped there: no enemy, fist, Retry or carrying looked at.

### 25 Dec, Claude 2: End of Zoe's enemies, VR Reloaded beside the launcher

- **End of Zoe's enemies were in one game only (seen, repaired, seen working).** The joiner walked onto the porch of the cabin (-102, -4, -323): Em7800 and Em7700 woke in the joiner's game, the host had none ("seen 2, other 2, told 0"). Every test for "is this a Molded" asked for `Em4###` / `Em5###`; End of Zoe's are Em7500, 7700, 7700Blade, 7800, 7900 (all but 7500 have `app.CH9MoldedActionController` above their own). One helper now: `CFG.mold.molded` / `CFG.mold.small`, used in naming, spawns, copies, death, hand-over. Seen after: the host is told, both come out there, the joiner's are copies at the same place (0.1 m); the joiner's hit comes off once on both sides; one killed on the host dies at the joiner. The swamp man (Em6400) goes the bosses' way and was not seen. `Em7700Blade`, `Em7500`, `Em7900`: not seen.
- **Their dead copies stood up until they were hidden:** the fall is asked for them too (`CFG.mold.FALLS`).
- **End of Zoe's Retry is shared (seen):** the host's pause menu, Retry, Yes: the joiner's game restarts too, both at the checkpoint after about 8 s. The pause is shared as well. (Rig: that menu takes only real keys for up / down: `keyb.sh 87 17 A`.)
- **The joiner's kill was not passed on:** 2000 health or more counted as a boss (the 12.31j fault again): their four families are in `CFG.pool.NOT_BOSS` now. Seen after: the joiner kills an Em7700, the host's is dead 0.1 s later, both are asked for their fall.
- A downed Joe bleeds out as in the main game, the host sees the countdown; the enemies go for the joiner too (seen).
- Both players loaded on one spot: the other's body is hidden (nearer than 0.4 m to the camera). Not a fault.
- **VR Reloaded and the launcher:** "Install / update mod" asked to replace its `dinput8.dll` without saying that this breaks VR Reloaded. It is recognised now (`vr_reloaded_installed`: re7_vr_holster.lua and re7_vr_reload.lua) and left alone, nothing asked. All ten `re8vr` names our `addons/vr.lua` reads are in its `re8_vr.lua` as well. The two have NOT run together. The launcher compiles (Visual Studio), installer checks pass.

- **Garage, from save 3 (seen):** the host presses the shutter's switch with the joiner 11.6 m off: the press is shared, the joiner is brought, both shutters open within a second (the "open it anyway" step was not needed: "left alone"). Jack kicks the cop's body in the joiner's game too (`CFG.house.cop`: `AttackDavePL`), no crash. My own blood and water come off the other's clothes (`CFG.house.pictures`: 6 pictures). The whole fight then (`jfull.sh`): Jack takes the car, the joiner's game says at once 'I watch from outside' and follows; crash, Final and explosion in the same second in both, the wrecks 0.00 m apart, both get up. NOT looked at: a PLAYER driving while the other one watches.
- **No fault:** the joiner's "Em3000: over 2 m from the host's ... put back on it (400 times)" after a scene is a count of frames in which house Jack simply stays on the host's (13.51), at any distance. The line says so now, with the real distance.
- **Ship lift (seen):** host in the cage (24.2), joiner one floor above (29.4), B2F pressed: the joiner is in the cage 0.3 s later (`X.not_there`). The ride itself not (no fuse at that point).
- **Backpack (seen):** the host takes it, the joiner far away: free slots 15 -> 19 in both.
- **Mine lift (seen):** host in the cage, joiner outside: the door stays open there for the 20 s watched; nobody inside: it shuts by itself after 5 to 10 s in both.
- Not a Hero's Retry: `CH8PauseMenu.CH8updateStepRestart` ends in the same `loadFileAutoRequest` as the others (re7.exe, +038d): hooked now, and **seen**: host's pause menu, Retry, Yes: both at the checkpoint within 5 s.
- **Balancing in Not a Hero (seen):** the joiner's hit of 100 on an Em4000 takes 75 in both games, a hit of 100 on Chris 125. NOT seen: a spawn the joiner's own trigger sets off there (hooks in, `hooked_ch8` 2; no trigger ran where I stood), a downed Chris.

### VR Reloaded 1.0.3 (read only, from the owner's download; its author's permission is awaited: copy nothing, ship nothing)

- It REPLACES `dinput8.dll`, `re8_vr.lua`, `utility/RE7.lua`, `utility/RE8.lua` and `openxr_loader.dll`, and adds 18 `re7_*.lua` scripts and 4 plugins. So our launcher's install / update can overwrite its files and the other way round: look at that first (`installer.hpp`), then at whether `addons/vr.lua` still finds what it needs in their `re8_vr.lua`. **Neither was looked at yet.**
- It drives reloads, holsters and grabbing by hand itself (35 hooks; it blocks `PlayerGun.tryReload`), and shares its state in globals such as `_G.__vr_block_left_hand_ik`, `__vr_ammo_in_left_hand`, `__vr_pump_active`, `__vr_slide_hand_world_pos`. A first idea, not checked: read those, never write them.

### The bug list, line by line (highlighted lines were left alone)

**Guest house.** Gate button: 13.49, code read. Walk-pasts: Mia changed (`X.AUTO_RUN`, a walk-in also needs `FsmExecute`), Jack 13.51. Fridge: 13.59 / 13.67, code read. Pete in the tape: changed (`CFG.house.pete*`). Ladder top: the other body was hidden as "both in a cutscene" with both on a ladder, changed (`CFG.scene_hide.check`). Broken ladder for both: OPEN, owner decides. Clothes wet together: both bodies share one picture, changed (`CFG.house.pictures`). Andre on my player: changed (`CFG.house.reroot`). Bolt cutters: changed (`P.cut_go`). Mia on the couch, doll sound: changed (rows `400_Event_MiaSittingTalkInSafeRoom`, `400_WalkIntoNextRoom`). Knocking: changed, cause likely (`CFG.house.knock_stop`). Mia on the stairs / axe: PARTLY, a player more than 6 m off is brought there (`CFG.house.hold`), not held by her. Fuse cabinet: changed (`CFG.house.cabinet`). Attic after the ladder: changed (`CFG.house.story`). Door cut by the chainsaw: changed (`CFG.house.break_attic`). Mia idle, saw floating: changed (`snapshot_one` sends `em2000_WallBreak_*`).

**Main house.** Jack's table: changed (`@em3000_*_EM` sent). Leg put back: OPEN, needs the WATCHER's report. Hatch: worked in the 13.95 report. Sitting until the explosion: changed (`GS.OWN_STEPS`, the car's step instead of the button). Shutter: changed (`CFG.house.shutter`). Car scene: the rows above. Strange Molded: OPEN, no evidence. Molded late at the grate: OPEN. Dissection room: works as built (one key for both). Dog head: 12.148, code read. Cop not kicked: changed (`CFG.house.cop`).

**Old house.** Spiders and flames: changed (`HIT.my_fire`, burning after the flame stops). Tunnel freeze: 13.94. Phone force: 13.54, fine in the 13.95 report. Spider door: 13.94, fine in the 13.95 report. Her insects for the joiner: changed (`CFG.spawns.near`). Window grab: changed for `FallDownGrapple` in the old house (`enemy.GRABBERS.em3100`); that this is the owner's grab is a guess.

**Testing area.** Crawler's wall: changed (row `40_EmGen4100_Bossbeyamae00`). Stands up too early: changed (`CFG.unstick.at_the_tv`). Winding key: 13.93. Straw doll: changed (`CFG.anchor.pin`). Tap: the water valve arrives in the files, else unclear. Candle teleport: changed (`CFG.bday.bring_tick`). LOSER option and "option to sit" (both TVs): OPEN, questions below.

**Ship.** Exploding guy: 13.51, code read. Lift button: changed (`X.not_there` counts the height). Finding Ethan: changed (`SET_PIECES`).
**Mine.** Lift door: changed (`X.cage_tick`). Flashback filter: changed (`F.look_own`). Eveline's words: mostly changed (rows), OPEN: `40_EvelynVoice1_Mes`, `900_EVDownEveline_Message`, `200_Eveline_500_Stairs`. Mia's chainsaw memory: changed (rows `40_P0_MiaBorn` ..., `enemy.vision_step`).

**General.** Teleport / force delay: shorter (`force_after_settle`). Inventory upgrade: changed (row `sm1857_InventoryExpansionItem_Get`). Watch: right in the 13.95 report. Animation repeats when near: changed for the known ones, the rest is listed in `story.played_again`. Shadow puzzles: 13.65, code read. Bomb hold: 13.74, OPEN (hand through its end). Model slow: 13.95. Slow walk stuck: put back after 3 s. Crates: changed (`P.poll`). Phones: worked in the 13.95 report. Props: tyres flew up, changed (`P.check_moves`). Ragdolls: changed (`CFG.deadhide.falling`). Player animation, enemy overhaul: nothing concrete found. Cutscene skip: not built, owner decides.

**Banned Footage.** Daughters' rope: 13.94, not seen. Bedroom's visit, catch, one failed check: 13.94 / 13.95. Bedroom's end: OPEN, in the last part she runs on her own AI in each game while `CFG.bedroom.own` keeps the joiner's its own: run it first.

### To try in two copies, from saves, best first

1. Not a Hero: balancing again; the joiner walks into a spawn; a downed Chris cannot aim. End of Zoe: an enemy in both, fists, a downed Joe, Retry.
2. Garage: joiner more than 10 m from the switch, host presses it (shutter opens for the joiner); the cop is kicked; host drives, joiner stays free; then swapped.
3. Attic fight: host climbs, joiner stays down (brought up after about 3 s); Mia saws through a door.
4. Guest house after the mine (`c04_3_Main` step 40): one walks into the hall, the other stays behind; then swapped. Mine lift: one stands in it, the other outside for 20 s. A backpack: count both bags.
5. Ship lift: joiner one floor above the cage, host in it presses B2F.
6. Old house Marguerite: joiner shoots her down to 1 health within 1.5 m, host 5 m off. Hallway `c03_RightAreaB1FHallway4`: the crawler. Lucas's TV: 130 s in the chair. Birthday: doll on the stove, candle on the cake.
7. Fuse cabinet cut by the joiner, opened by the host. Basement: Andre rises in front of the one who walks in; couch, doll. Dinner: Jack breaks the table. Tape: one by Pete, one behind.

**After a crash look first at:** `CFG.house.cop`, `break_attic`, `reroot`, `pictures`, `CFG.anchor.pin`, Marguerite's ordered throw, the car's get-in, then the 13.97 rows of `GS.RUN_ON`. Noted, not checked: scripts with `app.TriggerInAction` do not run until their trigger fires, so older rows on such scripts may do nothing (`before` with `setExecute`); `600_3F_FatGenerate` (ship) is probably unshared too.

### The owner's answers, 25 Dec, and what was built

1. **Breaking ladder:** the ladder stays as it is, but the fall has to be seen on the other player. The fall has a list of its own (`SetModel/sm0089/motlist/sm0089_PL.motlist`, clip 1, 312 frames), and the "both in a cutscene" rule hid the body. Shown now, except when both fall in one spot (`CFG.scene_hide.check`). SEEN: that list, told by hand, plays on the joiner's body. Not seen: the real fall (the rig could not climb).
2. **Mia at the beginning (stairs, axe):** leave alone, the owner comes back to it themself.
3. **Dissection room:** one key for both is right.
4. **Lucas's TV (`CFG.tvask`):** whoever sits goes on at once; the other is asked, Y / N, 15 s. Y: brought there and the chair is pressed for them. N or nothing: the TV runs on the other player's body, nobody is moved. The backyard TV fetches nobody since 13.65: unchanged. SEEN: asked while the host watched, a real Y, the joiner sat in their own game (the chair's machine put in StartEvent; it has no press of its own) and had the video from its start; both videos ran to their own end (89 and 101 s), nobody stood up early. N was only run outside the game.
5. **LOSER:** on the arm of the one it wrote on (13.42). New: the other one's clown is ready again afterwards (`CFG.bday.clown_again`), so they can turn the key and get their own; then it writes on them in the first one's game too. SEEN both ways. Not seen: the word on the arm (the room was loaded by hand, without the level script that draws it).
6. **Films (`CFG.vsync`):** Y in both games. The film and its sound are stopped, as the game's own skip does it, so the level action (`app.fsm.VideoDisp`) ends by itself. SEEN with the drive at the start: Y at the host, 'waiting', Y at the joiner, the film ended for both within about a second (after 23 of 45 s) and both sat in the car. Not seen: the endings, Not a Hero's and End of Zoe's films. No button for a controller yet. Mia's laptop video is a picture inside a played scene and is not offered. Played cutscenes: not touched.

Check outside the game: `tools/lua_1397_owner.py`.


## 13.96 (24 Dec, v0.13 alpha 59), by Claude A: greenhouse Marguerite gone for the joiner

The owner, joiner, 24 Dec 22:21, both on 13.95: "marge just disappeared halfway through the fight". Clocks: host = joiner - 126.5 s.

- **Found in the files:** the host's Marguerite lived on (7835 of health, attacking to the end). The joiner's copy was on her place and awake, but its hips stood 3 to 10 m beside it. All 104 far readings (one each 0.5 s) fit after 3733: at 3732.4 her mount (`MargMount`) was handed to the joiner's own game, ordered, never began, and she was taken back at 3733.6. The joiner's last hit on her: 3722.
- **The repair of 13.12 (`mtree.shift`) could not see it:** her clip's hips agreed with the host's, and her root was never pulled away.
- **Changed:** `CFG.mtree.beside` / `unbeside`: where her hips are in the world against where her own root and joints say; more than 2 m for 0.3 s: she is put that much to the other side, every frame, until it is gone. A body that does not come along is given up for 5 s. Test: `tools/lua_1396_beside.py` (stand-ins).
- **NOT proven:** what the hand-over leaves behind that moves the body, and why the mount did not begin (the choke, drag and ceiling pull did in 13.86). The mount on the joiner is still ordered. **Not run in a game.**
- **Read next:** `health.enemy_tree_numbers.beside` (times, frames, gave_up, worst_m) and its log: "her body stands N m beside its own place ...: holds, IsReservedToGrapple, ..., root motion, hangs on". "hips N m from the host's place (M m beside her own)": M near 0 with N large = this repair looks at the wrong thing. `enemy_clips.ordered_grabs` (told / began).

## 13.95 (24 Dec, v0.13 alpha 58), by Claude A: local co-op for 3 and 4, and fixes written without a game

**Local co-op for 3 and 4 players**
- Three and four are linked inside the launcher (`src/local_link.hpp`: an `ISteamApi` that hands messages over in memory, made-up ids, nothing reaches Steam); the lobby code runs on it unchanged. Two players keep the TCP link.
- Player 1 has the bigger window (the owner's wish): 3 = half and two quarters, 4 = two thirds and three small 16:9 ones (`local_rects`). A screen each: player 1 alone, the others share the rest.
- With 3 or 4 the games start one after the other, 60 fps at the most each. The `dlc` folder comes along as links (it was missing: no Extra Content). A new player gets a copy of player 1's local saves.
- **Memory, measured:** 6.6 GB reserved a copy at the title, 8.1 GB in a save, on the lowest settings (render scale 0.5 and `Capability=DirectX11` changed nothing). What runs out is memory + page file. On the owner's PC (32 GB, page file up to 30 GB, other programs 37 GB of it): two in a save fine, three at the edge, four not. `AppXSvc` held 12 GB there: after a restart four may fit.
- **Seen:** 3 games start, link, 60 fps to the main menu; one press finds both of two equal pads, each moves its own player; vertical to horizontal while running; Stop closes all; 2 players in a save at about 90 fps. Tests: `RE7MP_ONLY_LOCAL=1` (four engines over the link).
- The memory warning counts what the page file can still grow (`free_memory_gb`, `page_file_growth_gb`): built, tested. **NOT seen:** 3 players in a save, 4 games at all (the PC had room for about 25 GB more; it needs a restart first).
- The owner's local save folders are clean again (24 Dec): he is asked on his first start.

**Written without a game first (24 Dec), then tried the same evening: each line says what was SEEN. Checks: `tools/lua_1395_four.py`.**
- **Players 3 and 4, Banned Footage:** kinds 76 to 80 were on no route, so they heard nothing of it. Now `live` (76, 77, 79, 80) and `all` (78, 18). Load waiting and Bedroom's faults kept ONE other player: by name now (`CFG.mp.sign`). 18: the host's story steps reach them; theirs are not taken by the host.
- **Players 3 and 4 are held for real** (`A.rg.SLOTS`, false = as before): the hold goes to `re7mp_target3` / `4` and is told by name (`G|who|...` in HIT.MSG). SEEN with the launcher's 3-player link (host and player 3 real games, player 2 a script standing upstairs): Jack goes for player 3, two throws, both done by player 3's own game (told 2, began 2, refused 0), both over by themselves, the two Jacks 0.2 to 0.6 m apart after. Player 4 and other enemies not seen. Rig: `private-tests/local/three.sh`, then `hold3.sh 45`.
- **Burning Jack's last hold always comes** (`S.burn` in the car code). Why he was left standing: he walks up for 8 of the 10 s the car's timer gives him; too far, and it blows up first. The game that runs him now orders the hold itself (Em3000 action 19, type 12, `Chapter3Battle1FinalClimax`) on its own player 8 s after he got out. SEEN in two copies with the host behind the wall: ordered, the car's timer cuts it off after 2 s, the blast knocks him down and he lies there in both, the G17 to pick up. Ordered after the explosion instead (by hand): the whole scene, he lies there too.
- **Bedroom, a failed check, SEEN:** the bottle rack out of place in the joiner's game only: both were punished in the same scene (1000 to 667 health), and the rack was back in both. The game whose look failed also says so (`f|1`).
- **Marguerite was not there for the joiner (the owner, twice), two causes.** (1) Strapped to the bed (the start, after every punishment) the game says "a cutscene is playing": her visit was held back 30 s and dropped, and her body, moved with the host's, was never switched on. `in_scene` on the `300_Mother_CentralPoint` rule. SEEN fixed. (2) At her first entrance: she was driven with the host's clips until her scene began, and now and then the clip follower put the old clip back 0.1 s before she was let go. She is the joiner's own from the start now (`CFG.bedroom.own`); the host's only counts when his is up and mine is missing for 3 s.
- **The other player's body took up to 2 minutes** (Bedroom: loaded 20:20:36, begun 20:22:37): it waited for "no event, no cutscene". Only a load, the title and 3 s after a load hold it now (`CFG.real.LOADED_S`). And a body put together before its material file was loaded (0 materials: invisible) is made again after 0.5 s, not 8 (`CFG.settle.QUICK_S`). SEEN: up 4 s after the load, whole at once, in both.
- **Nightmare's scissors Jack (Em8001):** at 0 health he is asked to die like the roller Jack, later (`slow`); his saw holds (action 13, types 1 and 2, read in a running game) are in `enemy.GRABBERS`, so he can hold a joiner. Neither SEEN.
- **Still between the host and the first joiner:** giving items (5, 6, 10), the F2 vote (44), pause, menu and film holds (35, 38, 39), the car (19), tapes (30).

**Try first:** 3, then 4 local games in a save after a restart of the PC (`private-tests/local/go.sh 3 3`, then `load3.py 3 3`): the wait for the last one to load, Banned Footage with three.

## 13.94 (24 Dec, v0.13 alpha 57), by Claude A: Banned Footage, Jack's throw, the owner's list

Started the way a player does it (title, Extra Content, Banned Footage), never by a chapter jump.

- **Whoever is loaded first waits (`CFG.together`, kind 76), for every load of both.** The ready check only made both START together: Daughters' film began 23 s apart. Now my game stands still like for their pause until they are in (60 s at the most). Seen: Daughters (Play and Resume), Nightmare.
- **Daughters.** The news film is each game's own (`0_OpeningStart`). Zoe's lighter: whoever finished the kids' room first shut the script down in the other game before it handed the lighter over (`CFG.daughters`). The big scenes start from the level's own script in both (`GS.RUN_ON`, 13.94 rows), and the story sync gives that script 5 s before it forces the scene by name (`S.BY_SCRIPT`): forced in the same moment, the script hung. Jack (Em3002) can really grab the joiner (`enemy.GRABBERS`). Caught: the level's own drag scene and game over in both (`CFG.daughters.caught`). Played from the start to step 620 with both players at every step together; steps 640 to 800 by hand.
- **Follow-moves** wait until the other player's place stands still for 0.4 s.
- **Nightmare.** Traps built by one stand in both (`CFG.traps`, kind 77), scrap is paid by the builder only, a trap's hits count once (the host's). Oil cans and gas: written, NOT tried. The end of a wave (clock, light, scrap bonus) runs in both, the host decides (`CFG.waves`, kind 78). The Molded come from the host alone (`S.night_block`). A Molded that is only growing out of the wall reads as "all parts lost": no longer told (it left a living one as a trunk).
- **Nightmare's Jacks** (Em3001 roller, Em8001 scissors) come out of spawn points: they are named by their point (`Em3001_0396c7336aa2`), driven like any boss, and taken out of "MoldedPool" first (a place set on a pooled body is taken and does nothing). `CFG.waves.free_jack`: a grab left the host's Jack in the bed by the wall, where he only taunted: put back where the grab began. `CFG.waves.bury`: an enemy brought to 0 by the joiner's hit stood on: its own death action is asked for. Seen: the roller Jack followed within 0.4 m, grabbed each player, died in both. NOT seen: the scissors Jacks (wave 5), two Jacks at once.
- **Scrap is one count for both** (`CFG.scrap`, kind 79).
- **DLC step names** with spaces or Japanese in them can be set now (`GS.ODD`).
- **Jack's throw** (the owner: "he teleports after a grab and throw"), PROVEN: the host's Jack held the stand-in, which flies with the real joiner, and was pulled along (4.6 m); at the end the joiner's Jack was brought to him. While the joiner's game does the hold, their Jack tells his place ("p" in HIT.MSG, 20 a second) and the host's stands there (`enemy.hold.tell`, `their_place`, `host_place`). After it the two stood 0.2 m apart.
- **Bedroom** (`CFG.bedroom`, kind 80): one answer for both; her look finds the other player's faults; her scenes are started by each game's own level only (`SCENE_RULES` "own": started by hand they have nobody in them, she stood frozen and the scene never ended) and my game has her while one runs (`CFG.bedroom.own`). Both in bed: a whole visit in step. One out of bed: caught, game over in both. NOT seen: the punishment for a failed check, later questions, the clock, the end.
- **21:** nobody is moved (`CFG.tp.SEATED`); what a sync needs is in `DLC_PLAN.md`. The owner has his own plans: last, and not without him.
- **Jack at the wheel, the watcher's side:** his steering states travel with the car (17th field of `#car`, `S.hands`), and his weapon is hidden while he is in the car (`W.car_hands`: he is not in the list of bodies there, so nothing took it off).
- **The garage fight from start to fire, link never cut:** every car state in the same second in both, his last grab on the host, dead on the floor in both. OPEN: his last grab (Chapter3Battle1FinalClimax) is the level's and only works on the host's own player; with the host out of his reach for the 10 s before the explosion he is left walking on the spot (story step 1000 came all the same). To build: that grab on the joiner, or his own end when the fight ended without it.
- **Jack froze as he set off** (joiner only), PROVEN: 20/150, 151, 161 and 100 are trees of slow walk, walk and run; the copy played the walk, over at frame 125, and slid 1.3 to 2 s in its last frame. The clip that weighs 0.75 or more is sent instead (`enemy.leaf`, for the Molded since 13.49 at 0.99).
- **Jack's car shook: our prop sync, PROVEN.** A hook on `Transform.set_Position` with the caller written down: in 6 s the game set the car 553 times and the pushed-props sync (`P.follow_tick`) 379 times. The car and its door (`sm9104_EthanCar_Garage`, `sm9353_EthanCarDoor`) were on its list of loose objects; a joiner near the moving car counted as pushing it, and the host's car was glided back to the joiner's later copy. Off that list now (`P.n.car_skipped`). The way to find such a thing again: hook the setter, look at `debug.traceback`.
- Test: `py -3.12 tools/lua_1394_dlc.py`.

### If you take over from here (24 Dec, evening)

**Done and seen in two copies:**
- Nightmare: shared scrap (grinders too), neuro pads go off in both, the tripwire (it stayed rolled up and never watched: `CFG.traps.wires`).
- Grenade launcher: the round is seen flying (`S.FLY`, a model only: no damage, no second blast).
- **Models made by the script stood at 0, 0, 0 for the renderer** although their object was in place (`get_WorldAABB`): they need a `via.motion.Motion` on the object: `CFG.body.follows`. Used for the cut leg, the first aid bottle, the rounds and the other player's bombs. The bombs (13.74, 13.79) were NOT looked at again.
- Jack's leg scene for the one who watches (`CFG.legcut`): cut leg on the body, the leg and the bottle on the floor, no wrong clip when the victim crawls away. NOT seen: the healing part (state 2) and the leg being put back; the joiner as the victim does not exist (the order goes to the host's Jack).
- Marguerite's spider door: one scene (`GS.door_played`); her tunnel: she leaves, no frozen body (`G.event_own`); the doll house opens in both.

**Not seen yet:** Mia's tape (Marguerite's eyes: `A.eye.blocked`, the game's own cast; only tried by itself), Ethan's hand as a shared item (`handcutoff`), the scissors Jacks of wave 5, the later parts of Bedroom.

- **His rules:** start the DLCs through the menu, not by chapter jumps. For the main game continue a save and go to the place; no jump to chapter 3 (the dinner scene). Not many long tests. Ask before publishing (alpha 57 is not asked for yet).
- **Private rig** (`private-tests/twin`, never committed): `dlcmenu.sh N` (0 Nightmare, 1 Bedroom, 2 "21", 3 Daughters; `STOP=1` stops at the shelf), `dlcpick.sh GAP [resume]`, `play74.sh` (Daughters from the start to step 620), `nstart.sh` (Nightmare to step 100), `nplay2.sh` (to wave 2's Jacks), `both.sh` (one picture of both), `dstate.sh` / `nstate.sh`.

## 13.93 (24 Dec, v0.13 alpha 56), by Claude A: the owner's eight bugs (steroids, reload, power cable, ship flashbacks, Zoe's parts, birthday tape, winding key, shelf)

All run in two linked copies on the owner's PC; no real session yet.

- **Reload speed.** Stabilisers make the game reload faster (`PlayerMotionController.ReloadSpeedRate`); only the gun's parts followed. The rate goes out in the tens of the act's `rep`. Mine 1.40, the stand-in 1.01 before, 1.41 after. Players 3 and 4 (`CFG.crew`) have it too: NOT run.
- **Power cable.** The cable you see is a part of the cabinet (`sm2381_..._GetCode`), hidden by the cabinet's own script. That step is shared now. Seen.
- **Ship flashbacks.** `GS.RUN_ON` rows can have `start = {...}`: a second rule for the script's beginning. Flashbacks 100_ and 200_ ran in both games in the same second to their ends, nobody stuck. The view check was passed by hand in the test, always on the host. The salt mine's visions are not touched.
- **Zoe and the two parts.** 13.68's "one has them, both have them" works (first time tried). But the other player's script waited for its own player to look at her. Now it starts with theirs: with an empty bag on both sides and only the host at Zoe, both had the scene in the same second.
- **Birthday tape.** Who said yes waited up to 60 s for a "quiet moment" and then gave up, while the other was in the tape already. Now 5 s at most (`tapejoin.QUIET_S`), and the tape's own player waits for the other game's load, 8 s at most (`TOGETHER_S`). Both loaded together. The 5 s wait itself is only checked in `lua_1393_list.py`. All tapes that ask have this.
- **Winding key.** Init -> Rot (it turns out) -> pickup -> getCoilSpring; only the last step was told. Rot starts with theirs and is held 6 pictures before its end (`bday.rot_tick`), because the next step gives a second key. Seen in the script steps, not in a picture; the bags were not counted.
- **Garage shelf (sm2326).** The body copied the stand-in's joints but stood at the other player's streamed place: up to 0.2 m beside the shelf. `anchor.body_place` puts it on the stand-in while it copies: within 0.01 m. This is for EVERY move played on the stand-in (phones, van door, pots ...): look at those in the next report.
- **Steroids.** Shown in the other player's hand since 13.59; here the host's status said "on the hand" for a steroid the joiner held and then used. The hand itself was not in the picture. The game's names (stimulant, depressant) are in the word lists for sharing and BioRand now.
- **Test copies:** continue a save (`load.py 3`) and go to the place. A jump to chapter 3 starts the dinner scene every time.
- 11 older `tools/lua_13xx` tests fail the same way on 13.92 (their stand-ins for the game are out of date).
- Test: `py -3.12 tools/lua_1393_list.py`.

## 13.92 (24 Dec, v0.13 alpha 55), by Claude A: local co-op: real controller names, keyboard and mouse beside a controller, vertical / horizontal split

- **The owner: "should list the actual controllers connected like Xbox or ps4 or series x controller".** `src/local_pads_win.cpp` reads them with raw input (model from vendor and product number; a wired Xbox One / Series pad says 02FF, so its USB parent is asked), `src/local_pads.*` names them and is tested. Settings keep `local_p1/p2` = `keyboard` or `054C:09CC#1`, no longer a number.
- **Steam gives RE7 the pads in an order of its own and shows a PS4 pad as an Xbox one** (a PS4 pad plugged in second was RE7's device 16, the first). So the number in Windows says nothing. The copy's script counts presses per device (`re7mp_local_pads.json`), the launcher per real pad, `PadMatcher` pairs them: one press is enough, the last one left is paired by itself, a single pad at once. Until then the game shows "Player 2: press a button on your PS4 controller". If the launcher cannot read a pad: by the order, after three presses.
- **The owner: "one person with keyboard and mouse while one supports controller".** Measured: the keyboard and mouse only reach the game in front, controllers reach both. So the launcher keeps the keyboard player's game in front, and the other window is WS_EX_NOACTIVATE (a click on it does not take the keyboard). Windows refused SetForegroundWindow from the launcher while the other game was in front: Alt is tapped first (`front_local_game`), it is back within a second. Hooking `app.Keyboard.getDevice` / `app.Mouse.getDevice` does nothing (never called).
- **The owner: "option for horizontal and vertical split, with vertical being default".** Same list as before, renamed: Vertical split, Horizontal split, A screen each. Can be changed while the games run.
- **Seen in the game** (virtual Xbox 360 and PS4 pads): S and the mouse move only player 1, the PS4 pad only player 2, both at once, the Xbox pad nobody holds does nothing; button prompts are F / mouse on one half and A / B on the other; vertical to horizontal while playing.
- **NOT tried:** any real controller (above all PS4 / PS5 over Bluetooth: `sony_long_report_pressed` is from the known report layout; and Xbox One / Series: the name through the USB parent), Steam Input turned off, a pad unplugged while playing, two pads of the same model, a screen each.
- **Seen on the owner's PC:** other programs' windows (Opera, Discord) stood 1280 pixels too far left on the second screen, probably from a copy that went full screen before 13.91's `keep_window`; with it the screen setup did not change in a whole run.
- **In the next report:** `local_coop` has `keyboard`, `pad_name`, `presses` ("16:3;17:0") too.

## 13.91 (24 Dec, v0.13 alpha 55), by Claude A: local co-op, "Local / split screen" next to Steam invites (experimental, alpha channel only, 2 players)

**What it does.** Start brings a copy of the game for each player up to date (folders "RE7 Molded Together - player N" beside the RE7 folder; the .pak files, re7.exe and natives are hard links, about 250 MB is copied), links the two copies on this PC (port 27816, 127.0.0.1 only), starts them without Steam's own start, and gives each the full height of half the screen. The real RE7 folder, its settings and its saves are only read. Both players run from a copy, player 1 too.

- **Files:** `src/local_coop.*` (folders, layouts, the two json files; no Windows, tested), `src/local_games_win.*` (processes, windows, XInput list), `do_local_start` / `local_tick` / `stop_local` / `local_saves_ready` in `gui_win.cpp`, `CFG.localcoop` in the script. Folders and layouts count to 4; the link is still one TCP connection, so `kLocalPlayers` is 2.
- **Controllers.** Each copy sees every pad. Before `app.Pad.update` the pad's `Device` is set to the one with DeviceIndex 16 + XInput number (or the empty device). Seen with two virtual Xbox pads, in menus and walking: only the right player reacts. **Steam's overlay passes pads on only while a window of RE7 is in front** (either copy, it counts for both); with the launcher in front neither game sees a button. So the launcher puts one game in front and says so in the log when none is for 5 s.
- **Picture.** The owner: "see the full resolution of the screen and fit the copies side by side there, even if it will be a little bit stretched". RE7 draws 16:9 with bars inside the window: `via.SceneView` DisplayType 0 ("Fit") fills it.
- **Saved options ask for full screen, HDR and up to 600 fps** as RE7 loads them: player 2's picture went dim and half as wide. The three setters of `via.render.Renderer` are changed on their way in. **Never call them from the frame callback: that hung a copy.** At most 120 fps per copy.
- **Saves.** Each player has `win64_save_localN`. The first start asks which saves both begin with (copied from the co-op saves, else the single-player ones). A copy whose script says its folder is not its own is closed at once.
- **Seen in one run of the real launcher:** Start, both ready in 5 s, saves picked and loaded in both, about 118 fps each at 1280x1440 on the owner's PC, Stop closes only the two copies.
- **NOT tried:** real controllers and two real people; keyboard and mouse for one player; above each other and one screen each; PlayStation pads without Steam Input (only XInput pads are listed); a PC with 16 GB; saving in both and going on later; both games' sound together; the mod's own keys (F5, F8 ...) with a controller; a long session.
- **Known:** the core test at `sh.peer_active && sj.peer_active` (test_tcp_network, after the host comes back) fails now and then here, with and without this change (a later full run passed).
- **In the next report:** `local_coop` (player, pad, pad_found, picture_filled, window_kept, errors) and the launcher's "Local co-op:" lines.
- Tests: `RE7MP_ONLY_LOCAL=1 re7mp_tests`, `tools/lua_1391_local.py`.

## 13.90 (24 Dec, v0.13 alpha 55), by Claude A: Marguerite's feet, Andre's body in the basement, Lucas's bombs

- **The owner: "Marge would say it's targeting the joiner and she would face the joiner but be walking the direction of the host".** Seen in two linked copies by making the players change ends (33 of 51 looks while walking led to the wrong player). Her walking goals (`BattleNormal`, `DefaultMoveToTarget`, the wall ones) copy the target into an `AITarget` of their own once, when they begin. New `A.way`: whenever `MoveToTarget.processOwn` runs for an `app.Em3600` goal, its `AITarget` is made the one she is on and the way is asked for again; places she walks to that are no player (holes, ladders) are left alone. After: 0 of 42. Report: aim notes "Marguerite's walk still led to". Not looked at: Marguerite in the old house (Em3100), Jack and others with goals of this kind.
- **The owner: "andres dead body in the basement".** The room (`c01_B1c`) of the player who is not there is loaded but switched off, or not loaded: his machine does not run, the order froze or was only queued, "rises" was written and this game's own trigger was used up. `GS.corpse` now waits `CORPSE_ROOM_S` (20 s) for the room, then leaves this game's trigger whole. Seen: room off = waits, switched on = he rises, off for 21 s = left. His body floating in the other player's game was seen in a picture. **Not seen:** a normal walk through the basement (rooms, trigger and touch box were switched on by hand after a chapter jump).
- **`CFG.molded.machine_with(go, step)`**: the state machine of an object that has that step (an object can have two, 13.89). Used for Andre and for Lucas's trip-wire bombs (`CFG.bombs`). The bombs were not tried in the game.
- `tools/lua_1354_states.py` follows this; new `tools/lua_1390_walk.py`.

## 13.89 (24 Dec, v0.13 alpha 54), by Claude A: the keypad and spikes really work, ladder hands, moves / grabs / own characters for players 3 and 4

**Lucas's code door (the owner: "make sure it syncs and kicks the other player out once they guess a code and the wooden spikes come down")**

- **Why 13.68 and 13.73 did little: `CFG.molded.find_comp` gave the wrong machine.** The panel (sm1731) and the spikes (sm1733) have two: a `via.motion.MotionFsm` (which is a `via.fsm.Fsm` too) and the real `via.fsm.Fsm`. The first was taken, so the panel had no state and the spikes were always "Interact_PaneTrap_Dead_PoseStart". The exact class comes first now. **`getComponent(typeof via.fsm.Fsm)` has the same trap**: for an object that also moves, check the type.
- **Seen in two linked copies, typed on the real keypad:** wrong first code: the other player is let out after 0.4 s and the spikes fall in both games about 2 s later; the other player 4 m away: the spikes fall there too; right code (1408): let out, both panels in StateCheck_Success; wrong code at the last stage: let out. Whoever stays under the spikes dies, in their own game (the game's rule); stepping back saves them.
- **Not seen:** the room was loaded by hand from an earlier save, so its level scripts were not there: Lucas's scene (c03e41_00) before the spikes, and the door itself (`1000_BoxEmpty_DoorOpen`) opening.

**Ladder (the owner: "it doesn't alternate hands and feet")**

- The list has each rung twice, the second one marked as mirrored; the clip played in its place is a plain one. The mark is taken along (`CFG.jack.real`: the ladder entry before has the same name), and the layer's MirrorSymmetry is set. `MotionInfo.get_SymmetryMirror` is true only for plain clips, not for these trees. On a ladder the clip is read every 0.08 s (was 0.25), so no rung is missed.
- **Seen:** hands and feet change places on every rung (1.44 / 1.18 m), for the partner's body and player 3's. The rungs were fed by hand, not climbed by a second person.

**Players 3 and 4 (`CFG.crew`, message 75)**

- New parts: `m|id|frame|clip|turns|list` or `m|id|-` (a scripted move; an enemy's hold is one too), `r|id|x|y|z|yaw` (their player object, 10 a second in a move), `c|id|character`. An older build ignores them.
- The move's list goes on their body as bank 30 (`CFG.jack.put_bank`, shared with the partner's body); arms and gun pose are off during it.
- Their own character: from the model pack, else copied from the scene; if there is no model, the partner's body as before. Mia only with the pack.
- **Seen:** player 3 climbing, player 4 as Mia, both back to walking after; an enemy hold's clip plays on player 4 (read, the picture did not show it); the messages over a real link between two copies. **Not seen:** real players 3 and 4, a real enemy holding one of them, the other characters.

## 13.88 (24 Dec, v0.13 alpha 54), by Claude A: bodies for players 3 and 4, Steam picture and hours in the lobby, the DLC plan

**Bodies for players 3 and 4 (`CFG.crew`, message kind 75)**

- **The owner: "sort a body system for the 4 player lobby".** They were flat blue figures. Now each gets a body copied from the one the other player has already (mesh, head, hands: nothing is loaded by path), with its own animation from the game's clips: stand, walk and run each way, crouch, crawl when downed, arm actions, gun pose, and their weapon in the hand.
- **Kind 75**, sent only when somebody is in the peers file: `s|<4 hex of the name>|eye height cm|weapon set|act|act2|gun`, and `w|<hex>|<the weapon text of kind 17>`. In `ROUTES.live`. Two players with the same name would share one hex (not handled).
- When a body cannot be made (3 tries) the blue figure stays. A crash inside it turns it off for the next start (`crew_suspect`).
- **Seen in one copy with two made-up players:** both bodies up in 0.9 s, walking, crouching, holding and aiming the handgun; the pose the same as the normal partner's beside them; gone when they leave, back when they return; alive after a chapter jump. The second copy, a two-player game, made and sent nothing.
- **Not seen:** real players 3 and 4, shots, reloads, healing, downed crawl, other weapons than the handgun. **Not in it:** ladders and other scripted moves, enemy grabs, their own character (all wear the body of the first partner), VR hands.
- Read in a report: `crew_bodies` (stage, what each does, clip, layers, weapon, `failed`, `waits_for`).

**Launcher: the lobby list**

- Steam picture left of the name (`steam_avatar_now`, any player, friend or not), the first letter until it is there and over a direct IP link. Hours on RE7 on the right.
- **Hours:** Steam does not tell one player another's. Each launcher reads its own player's from Steam's file on that PC (`parse_app_playtime`) and tells the others in the lobby (`kMsgHours`, 65007, exe to exe). An older launcher sends none: nothing is shown. The number is Steam's last written one.
- **Fixed on the way:** joiners in a 4-player lobby read each other as "Not connected" (only the host has a link to each).
- The list is 26 higher, so the window is too. **Seen:** the window with made-up rows and pictures; the hours in the lobby simulator (115 of 115). **Not seen:** a real Steam picture in this list (the friend picker uses the same calls).
- `core_tests.cpp:1341` (direct IP: the joiner reconnects within 2.2 s after the host restarts) fails on the owner's PC, also without this change. Not looked into.

**DLC:** `docs/DLC_PLAN.md`, from files only. Most important: Nightmare and Not a Hero spawn enemies through actions of their own, which our hook does not see.

## 13.87 (24 Dec, v0.13 alpha 54), by Claude A: turning the stove on (Lucas's birthday room, tape and Ethan's)

- **The owner: turning it on did not sync, using things on it did.** Cause proven: `sm1790_StoveBurner01A_OnOff` has two machines and the first one found is its animation's (`Gimmick_Open_PauseStart`), so up to 13.83 no press was ever seen (the 23 Dec files, build 13.67: no stove line at all, the candle's are there). 13.84 (alpha 52) takes the level's own machine.
- **New:** the press was told once and could be lost (room not in, loaded again, a scene). Fields in `GS.RUN_ON`: `retell_s` (that it is lit is told every 5 s, nothing happens where it is lit already), `not_yet` (waits while mine is being set up), `in_scene`. The second stove row was never reached: removed.
- **Seen in two copies (Ethan's section):** the joiner's press lights the host's; the host's stove put back to unlit is lit again in a few seconds. The host's press was seen on 13.86. **Not seen:** the tape itself (no save there; same object name and place in the owner's tape log), the flame head-on.
- Read in a report: gimmick sync lines "turned the stove on", counter `retold`.

## 13.86 (24 Dec, v0.13 alpha 53): the car fight, Eveline's last battle, Marguerite in the greenhouse, the Molded's holds, nests, crates, 4 players

The owner: "make sure that Jack car fight goes down as natively as possible for both people", "the eveline final boss fight where she is completely unsynced and her health that shows is inaccurate". Both tried in two linked copies.

**The garage car (`CFG.carsync`)**

- **The hijack plays in the watcher's car too** (`S.hijack_step`): Jack on the roof, in the car, the beams, his climb out, then the fire and both explosions (`S.hijack_out_start` begins at `WaitEnemyGetOut`, where the game starts the fire). Before, the watcher's Jack was only moved about.
- **The stand-in's way into the car had never worked** (`S.point_scene`): the walk that looks for the scene's parts stops at 40 siblings, the car has about 90. Found by name now.
- **A second ride was not shared**: a car standing still 10 s (Jack had pulled the driver out) ended the sharing for good. Now 5 s.
- **The driver's steps stay in the driver's game** (`GS.OWN_STEPS`): copied, they sat the other player down in the car.
- **While the joiner drives, the host's Jack plays the joiner's clips** (`S.jack_play`).
- **Seen:** joiner drives, host watches: every step up to the wreck. Host drives, joiner watches: seen before the last three changes, not after. The car's steps were set by hand on the car's machine, not by real driving. **Not seen:** the falling grate.

**Eveline (`CFG.evbody`, kind 74)**

- **Cause:** the wall in the attic (Em8900) commands a face (Em8950, 6000) and tentacles (Em8910, 1000 each). The mod knew only the wall: the joiner's had no brain, so its face and tentacles stood still, and the bar showed the wall's own 1000, which no shot changes. The face was hurt 6000 -> 4400 on the host and stayed 6000 on the joiner.
- **Now:** each game runs its own wall (`enemy.OWN_RUN`), the joiner's stands where the host's does, and what each body loses is taken off in the other game too, both ways. **Seen:** same numbers on both sides, the wall 3 cm apart while it moves, killed by either player: both games start the next scene in the same second.
- **The giant (Em8940):** its 10000 decides nothing. What counts while she holds the player: 600 damage to the tentacle that holds the leg (part 13; the owner knew, "her face" was my wrong guess) is one round, two rounds and she lets go (`HangUpEndDamageCount`). Shared, and shown in the bar only while it counts.
- **Seen:** joiner 750 + host 450 (as counted) made the 1200, neither alone; both games let go in the same moment. In a run with nobody shooting both players died together.
- **By the game's code only, never seen:** the Albert's hits on her arms and face after the hold, shared both ways.
- **The watch on the ship's Mia:** the other player's body was always made of the flashback's Mia (Pl2000), whose left hand part is the watch. `CFG.who.which_mia` takes the one my own game plays; seen on the ship: Pl2100, no watch part. Not looked at: the flashback itself.
- **Balancing:** speeds up in every preset, Marguerite in the old house 150 % (docs/BALANCING.md). Not played.
- **The hits in these tests were the game's own damage calls, not shots fired by hand.**

**Marguerite in the greenhouse (`enemy.GRABBERS`, `enemy.grab_net`, `A.rg.marg_reach`, `HIT.marg_off`)**, tried from the save before that fight, not on the tape

- **Her holds on the joiner are the real ones**, played on the joiner's own player by the joiner's own copy of her. **Seen, ordered by hand:** choke, drag, pull to the ceiling. The mount and the throw were seen on the host only. Her reach becomes a hold when it lands; seen once by itself, on the host.
- **NOT SEEN: "the joiner shooting her while she makes a nest doesn't push her off the wall".** Coded (the joiner's hits count towards the host's own knock-down), but in 5 minutes she never climbed a wall. Read first: `marg_off` in the joiner's and host's report.

**Enemies that stand still in front of the joiner: the Molded's holds**

- **Cause:** a hold needs somebody of the host's own game to take hold of. At the joiner he reached, got nobody, and stood there.
- **Now (`A.rg.fill`, a hook on `EnemyGrappleBase.requestGrapple`; `CFG.molded.grab_step`):** the hold is played on the joiner's own player. **Seen:** the bite, with the prompt, the same health loss as the host gets (1100, 788, 647, 577), kicked off, both games carry on.
- **One request with an empty target breaks that Molded's holds for good**, so the hook must be in before the first one: `CFG.spare.update` installs it as soon as there is a player.
- **Not tried:** the blade arm's hold, the close bite, crawlers, the fat one.

**Nests, insects, fire**

- **"Bug nests disappear or don't show for both" (`CFG.spare`):** the old house has fewer bodies than places, so with two players apart one nest took the other's body. One more body for each kind (Em5511, Em5510, Em5520, Em5400), made by the game's own pool, one at a time after 20 quiet seconds. **Seen:** two nests at once, in both games, same health; all four bodies arrive in both. The spiders and flying insects themselves were not watched in play. Never add to the pool's list from Lua: both games hung for good.
- **A destroyed nest stays gone in both (`CFG.burn`)**, whoever broke it. Seen.
- **Fire on wood (`CFG.snd`, `j|`):** the jet's own particles make it where they land, and the other game's jet came from the copied hand, which does not tilt with the aim. The muzzle's place and direction are sent now. **Seen:** a jet from made-up aims comes out in the right direction and height. Not seen with the real flamethrower in a player's hand.

**Crates, stove, fridge**

- **A crate that was empty for the breaker** now gives them what the other game's table gave (`P.crate_back`, kind 27 `g|`). **A crate broken before the two met** is taken away for the other, its item left on the floor (`P.tell_old`, `o|`). Both seen, and the ordinary case.
- **Stove in Lucas's puzzle room:** no change, seen working (host presses, the joiner's lights at the same step). The object's name, "not verified" since 13.42, is right. The other direction was not tried after the story switched it on.
- **Fridge:** no change; both changes of the 23 Dec session arrived. If it still differs, a report right after it is needed.

**VR**

- **The other player's real hands were seen for the first time**, with made-up hands (`tools/vr_fake_hands.lua`): head and both arms move, sleeves and gun joint right, given back at the end. Never with a headset.
- **A headset without the launcher's "VR support" box sends no hands, and nobody knew why.** Both players are told now (`VH.look_missing`, kind 65 `n`). Seen with a pretended headset.

**Lobby of 3 or 4:** presses (26), the item box (37), puzzle steps (40) and burned nests (54) go to everyone, on the `live` route. Checked in the lobby simulator (new scenario `relay_presses`, 103 of 103), not with three games. Still between the host and the first joiner: flow (18), F2 (44), menu and cutscene holds (35, 38, 39), weapon and moves of the body (16, 17, 28, 51). Players 3 and 4 still have no real body.

**Tests:** 1316, 1319, 1325, 1326, 1328, 1349, 1351, 1354_mjack, 1359_looks and 1359_marg fail as they did on 13.85: they cut out pieces of the script that need newer parts.

## 13.85 (24 Dec, v0.13 alpha 52): what the longer list lets in

The owner: test more first, then release. Test: `lua_1385_own.py`.

- **All watched names read** in saves 2, 3, 8, 9, 11 and 13 (guest house, main house twice, testing area, ship, mine; 36 to 82 machines each), grouped by the rule that lets each in. The event, battle and Jack scripts come from rules made for earlier reports. Unnamed steps are only set from `GS.UNNAMED_OK`, as before.
- **Left to each game now (`GS.OWN`, `GS.own`):** save points (`*AutoSave*`) and three ship doors that shut behind whoever walked in (`25_EntranceDoorClose`, `300_VideoRoomLock`, `200_ValveDoorClosed`). By the level's files; no harm from them was seen.
- **Seen in two linked copies:** one player (main house also both) going round buttons and doors near the save: a handful of messages, nearly all "already there"; set: `1000_WaitSurprise_SE`, and one step in the testing area that was not looked at. No script errors. Frame time with the limit at 5000 and at 400: 13.6 and 13.8 ms, worst 41 and 38 ms.
- **Not covered:** real play through these areas, the yard and old house beyond 13.84's look, chapter 0, the tapes.

## 13.84 (24 Dec, v0.13 alpha 52): lists longer than 400, phones, the crow key, the crank

From the owner's bug list, tried in two linked copies. Test: `lua_1384_crank.py`.

- **A LIST STOPPED AT 400 WITHOUT A WORD (`CFG.mold.items`). The big one.** About 50 places read a list from the game through it. When the array has no `get_elements` it goes item by item, and that way ended at 400. Seen in the main hall: 640 state machines in the scene, exactly 400 looked at; which ones are left out depends on the order. Watched by the gimmick sync there: 12 before, 69 after. Now `ITEMS_MAX` = 5000, counts in `CFG.mold.items_n` (slow, most, cut).
  - **Watch for:** many more gimmicks are shared from now on than in any build before. Checked: yard and main house standing still, and one player alone through six rooms: one message, nothing moved by itself. Not checked: the rest of the game. A gimmick that suddenly plays for both where it should not: look here first (`GS.left_out`).
- **"Phone calls should start ringing at same time". SEEN BROKEN AND FIXED** in the main hall: the other phone rings 0.1 s later. Two causes: the 400 above (the call's script was not on the list), and every phone has two machines, the level's and the animation's (`via.motion.MotionFsm`, also found by a search for `via.fsm.Fsm`); the animation's was the one watched and never says `CallingPhone`. The scan now looks at the level's own machines first. The ring was started by hand (`CallingPhone` set on one phone); answered by the host: picked up, spoken and hung up at the same moment in both (by the log the pick-up is played on the stand-in; whether the joiner can walk about meanwhile was NOT checked). A ring set off by the story itself and walking away from a call are NOT tested.
- **"Crow key (still there)". SEEN BROKEN AND FIXED.** Taken by the host while it was still switched off in the joiner's game, it was "gone here too", and lay there for good once it was switched on. Now looked for again (`later = true`), also the lantern, the spider statue and the captain's key; only the crow key was tried, and it was switched on by hand.
- **"When getting hurt during crank it should cancel the stand-in's crank". SEEN WORKING BOTH WAYS** (solves 13.83's "still open"): `I.crank_look` tells it when my crank falls out of `SelectSuccess` before its end, `I.crank_cancel` puts the other one in the game's own `DamageCancel` 0.1 s later; bridge back in both, no item menu, can be turned again. The let-go was that step set by hand, not real damage.
- **"Grate falling" (`sm9435_DuctCover01A_FallwithEM`): the rule of 13.53 held the animation's machine too**, so it could not see the fall. It holds the right one now. THE FALL ITSELF IS NOT SEEN: no save of ours reaches that basement hallway, its folders stay off.
- **Noticed, not changed:** after a load the player who is behind (or the joiner when level) is moved to the other when more than 3 m apart (the owner's rule, 12.31i); seen moving somebody 4 m who already walked about.
- **Not mine, left alone:** each start of a copy writes 5 caught exceptions to the log while the stand-in's watch screen is made (`getMaterialTextureNum`, "Ethan's watch: no display of its own"). Same number before this build.

## 13.83 (24 Dec, v0.13 alpha 51): the insect cabinet opens for both

"Metal cabinet opening should sync". SEEN BROKEN AND SEEN FIXED in two linked copies, both ways (the joiner opens one, the host the next). Test: `lua_1383_cabinet.py`.

- **Cause:** the five insect cabinets (`sm1668_InsectLocker01A`, old house and greenhouse) never use the drawer switch the world sync reads: `NowDrawerOpen` stayed false in every frame of a real opening, so nothing was told. Their own machine does it.
- **Change:** `P.cab_read` / `P.cab_apply` read that machine and put it in `Gimmick_Open_start`. While the insects are still on it in the other game it waits. The player there is not moved.
- **Playtest before the release (two copies, 13.83):** the locked garden gate tried 3 times by the joiner: 3 texts there, 0 at the host. The ship switch pressed 3 times: never told. A real pause menu at the host: the joiner frozen and muted, both back afterwards.
- **Read next:** `world_sync` journal "insect cabinet: opened here too"; count `cabinets`.

**Seen working in the same two copies (no change made), so no longer "not run in a game":**
- 13.79, 13.74 remote bomb: a real one (made with the game's own `createBomb`, not placed by hand) is visible in the other game, its blast is shown there and the model goes away.
- 13.76: a smashed crate gives each player an item; one taking theirs leaves the other's.
- 13.75: the captain's key, picked up by one, is gone from the other's world. The locker itself was NOT tried (its machine is off in that save).
- 13.74: the ship's fuse box, fuse in and out, reaches the other game (box and the door's lock).
- 13.77, 13.54: the paintings solved by one, the safe opened by one: solved and swung open in both. The door did not get stuck, so the repair itself was not needed.
- Insects on a cabinet, burned off by the joiner, are gone at the host's.
- "3 second stand in load time delay": after a load the picture and the end of the loading flag come together. A body that stays the same model is there at once; one that changes (Mia to Ethan) starts about 0.3 s after the flag and takes 1 s. Nothing changed.

**Still open, looked at:** "When getting hurt during crank it should cancel the stand-in's crank". The crank's machine (`sm2059_CrankShaft01A_PlayTurn`) has steps for it, `DamageCancel` and `DamageCancelSE`, and nothing in the mod tells them. Not changed: the crank could not be used in the test copy, so what the other game does meanwhile was not seen.

## 13.82 (24 Dec, v0.13 alpha 51): texts for one player only, the pause's sound, the Steam overlay

From the owner's bug list, tried in two linked copies of the game (saves loaded through the game's own Continue, no chapter jump). Test: `lua_1382_texts.py`.

- **"It's locked from the other side" on both screens. SEEN AND FIXED IN THE GAME.** The gimmick sync set the lock's step `Message` (or `CheckDoor_Lock`, which runs into it) in the other game, and that step is the text. Now not set (`GS.TEXT_STEPS`, only machines named lock / door / gate / InteractTxt). Garden gate, four tries: 4 texts for the one who tries, 0 for the other; before, every time. Opening the gate still unlocks it for both.
- **"You better check the rest of this floor first":** the text of the switch in the ship's corridor of the past, shared as a button ("switch" in its name). That press and three more that only show a text (mine lift without power, opened recipe box, Lucas's sign) plus the ship lift's flashback panel are each player's own now (`X.NO_MESSAGE`). Read in the level files, NOT tried on the ship.
- **The other player's pause:** the freeze now mutes voices, music and effects (`CFG.pnote.sound`) and gives back what was on. The switches were seen going on and off; NOT HEARD: the copies made no sound at all on the test PC. It is a mute: a line being said goes on unheard.
- **Shift+Tab:** the Steam overlay stops its own game; now that is told like the pause menu. Seen told and cleared. On one PC the overlay opens in both copies, so one game freezing for the other's overlay was only seen with a made-up pause.
- **Remote bomb (13.79):** a told bomb is visible in front of the other copy. **Wrong load (13.81):** a copy that loaded a save while the other sat at the title stayed in its save.
- **All loads:** 12 saves from Guest House to salt mine, both copies linked: no crash, no new kind of error.
- **Read next:** `gimmick sync: ... the text they read (...) is not shown here`; `gimmick_sync` counts `texts_left`.

## 13.81 (23 Dec, v0.13 alpha 50): loaded into Mia's ship while the host was in the main menu

From the 18:46 files of both players (13.77). NOT RUN IN A GAME; test: `lua_1381_chapter_title.py`.

- **Cause (in both logs and the code):** the other player's chapter came only with the story numbers, and the title screen has none. The host left Chapter4 for the title at 45:12; the joiner believed "Chapter4" for up to 60 s more, loaded a Chapter3 save, and the load check asked for Chapter4 at 45:36.096 ("a save was loaded and the other player is in a later chapter").
- **Change:** each game tells its chapter by itself (kind 18, `c|<number>`, 3 = the title) when it changes and every 5 s (`CFG.chap.tell`); `CFG.story.their_chapter` believes that first. An automatic jump (the follow, both ways, and the load check) wants one heard in the last 12 s (`CFG.chap.their_now`). A refused jump looks again whether the other player is still ahead.
- **Side effects:** everything that asks `their_chapter` now knows the title too: no teleport or forced scene towards a player at the title, and a door that waits for them counts them as away (`K.away`). BOTH players need 13.81; an older script counts `c|` as a bad message and nothing else.
- **Unchanged:** two players who really are in different chapters are still brought together after a load.
- **Read next:** host at the title, joiner loads a save: "load check: chapters Chapter3 and Title are not both in the main order: left alone", and `chapter_follow.their_chapter` = 3.

## 13.80 (23 Dec, v0.13 alpha 50): Molded with a label and no body

From the 23:41 files of both players (13.77) and the joiner's screenshot: two "Em4000 HP 1200/1200" and nobody there. The owner said the HOST did not see them; the files show the JOINER without them, and the host's game had all six out (heads and arms shot off there). NOT RUN IN A GAME; test: `lua_1380_molded_pool.py`.

- **Cause:** the 13.59 insect fault, for Molded. A pool body is handed out only while it is asleep, and a dead one is put to sleep only through the spawn point that names it. All four copies were "its spawn point no longer names it", were killed, and stayed awake. The next two (3353a1c4639c, 865d27e1c3fa): "nothing came out in 20 s". That this pool holds exactly four is inferred. (`hasSpawanableInstance` says true all the same: it only compares the kind.)
- **Change:** `CFG.deadhide.free_molded`: when the dead copy is hidden (6 s after its kill), its parts are put back (`recoveryAll`), it is put to sleep and back in its pool.
- **Risk:** `recoveryAll` on an Em4000 was never called by the script before (on insects it was). A crash names the crumb "recoveryAll of a dead body".
- **Read next:** joiner: "its body is free again", `dead_copies.molded_freed`, then "is a copy of the host's now" for a fifth and sixth Molded; `molded_copies.counts.no_body` should stay away. A Molded that comes out without a head: `recoveryAll` did not do it.
- **Still open:** if the host really misses Molded, a host screenshot with the time is needed; nothing in these files shows it.

## 13.79 (23 Dec, v0.13 alpha 50): the placed remote bomb is not seen

"the bomb still doesnt show right and is invisible on my side" (23:41 files, both on 13.77, the first run with 13.74). NOT RUN IN A GAME; test: `lua_1353.py`.

- **Proven:** both games have the same two bombs at the same places, and the seeing game says "draws true, mesh ready true". So it is not the message, the place, the file or the folder: 13.74's guess was wrong.
- **Changed (a GUESS):** the model was placed while it was not drawn, and never again; every copy that is seen moves each frame. Now it is placed again after it is switched on, its box is made new, it is shifted by 0.5 mm every frame, and it is not culled when covered.
- **Read next:** `remote_bombs.log`, "the renderer had it at A, after placing it again at B". A far from the bomb: the guess was right. A at the bomb and still not seen: look at the material and the light, not at the place.
- **Left:** the bomb in the hand is carried low (13.74 works), but the bare hand goes through its end.

## 13.78 (23 Dec, v0.13 alpha 49): the endless black screen in Eveline's last fight

"infinite load during evelyn fight, like how the guest house transition used to work" (23:30 files, both on 13.67). NOT RUN IN A GAME; test: `lua_1370_flashback.py`.

- **Cause:** the host's level started `c04e81_00` (she blows the attic away); it was played by hand on the joiner (9195.4), went black at 9205.3 and never ended. The level's script `100_LastBossAtticBattleStart` waits for the end of the fight, asks for that scene, waits for the end of ITS request, then starts `c04e65_00`. The hand-played copy leaves its request empty: the same fault as c03e50 and Eveline's visions. (That the joiner's script really asked is read from the files, the report does not show it.)
- **Change:** `c04e81` and `c04e65` are in `CFG.story.LEVEL_ONLY`. Net: theirs began and mine has not after 10 s (25 s while a scene runs here): the script is put in its own step `WaitFadeOut` (`CFG.story.attic_tick`).
- **Read next:** "only the level may start this one", "c04e81_00: theirs began ... my level's script was in ...", and `c04e81_00` with `own: true` in `story.force.sequence.seen` of both.

## 13.77 (23 Dec, v0.13 alpha 48): the ship safe's door, and doors that stay shut with their flag open

"the safe doesnt swing open but you can collect the items for the puzzle with the paintings". NOT RUN IN A GAME, and no report from that room; test: `lua_1377_doors.py`.

- **Proven (code and level files):** the "did it really open" check for drawers, lockers and this safe (`P.run_checks`) looked for a state name ending in `PauseStart` in the level's machine. None of the eight door machines read has one, so a stuck door was always passed as fine. That name belongs to the animation's own machine (`via.motion.MotionFsm`).
- **Not proven:** why this door's swing gets lost in the first place.
- **Change:** `P.door_wrong` asks the animation. Stuck: the switch is thrown again, then the door's own `Open_Play`, then the animation is rested open (no swing). The safe is checked whoever opened it, the others when the other player opened them.
- **Read next:** `world_sync` journal: "sm2270... its door is open (logic / animation)", "thrown again (try n)", "could not move its door"; `rethrown`, `checks_ok`.

## 13.76 (23 Dec, v0.13 alpha 48): each player keeps their own crate item

"crates dont have any items for me". NOT RUN IN A GAME; tests: `lua_1315.py`, `lua_1354_fuel.py`.

- **Cause 1 (seen in the 23:00 files):** a broken crate makes an item in each game (13.15), but the pickup sync took the other one away: made 3234.5, "took ShotgunBullet: removed it here" 3234.8; the same at 3806.2 and 3807.5. Now each crate item is noted by name and place (`items.crate_note`) and the other player's pickup leaves it (`items.crate_own`). Coins and other things that are one for both, and discards, go as before.
- **Cause 2 (740.8):** the breaker's crate gave nothing, so the other one was kept empty though its own table had bullets. Now a crate that draws from a table asks its own game.
- **Effect:** more ammo in co-op than before: every crate gives both players an item.
- **Not covered:** after a restart of the game the notes are gone, so an item still lying there is first come, first served. Drawers and lockers are as before.
- **Read next:** `crate_items_made`, `crate_items_kept`; "out of a crate: yours stays".

## 13.75 (23 Dec, v0.13 alpha 48): the captain's key is one for both

"the captains key should be a shared item". NOT RUN IN A GAME; test: `py -3.12 tools/lua_1359_share.py`.

- **Change:** `CabinKey` is in `items.SHARE_NAMES`: whoever picks it up carries it, and it goes from the other player's world.
- **Its two locks (read in the level files):** the machine gun's locker in the captain's cabin (4F, scene 26850), and the door `sm1951_ShipDoor04B_GimmickOpen` in the B2 engine room (28902). What the holder opens is open for both (`CFG.twin`, the door sync).
- **Nobody is stuck:** both are in `CFG.sharedkey.LOCKS`. The player without the key gets the lock opened after a minute at it, or after about 5 s once the holder has left, is dead or is in another chapter. The pickup is remembered over a load (`KEEP`).
- **Read next:** `shared_keys.lines` with CabinKey; `fuse_and_locker`.

## 13.74 (23 Dec, v0.13 alpha 47): the mine's lift, the ship's fuse and locker, the remote bomb, Eveline's scare

From the joiner's 23:00 report (both on 13.67) and two things said in chat. NOT RUN IN A GAME; test: `py -3.12 tools/lua_1374_ship.py`.

| Asked | Cause and change | State |
|---|---|---|
| "the salt mine elevator button ... only works the first time" | `app.Elevator.openDoor(false)` does nothing while `IsMove` is on, and that flag stays on once the lift has come down (13.45). The report: the copied press ran its machine (host 7093.7) and the lift did nothing. The flag is taken off a cage that stands still, and the lift is looked at 5 s after a copied press: door opened, or lift called. The switch outside is also no longer dropped by "I pressed it myself too" | read in re7.exe; that the flag was on in that session is not in the file |
| "taking the fuse in the ship doesnt lock the door" | The door (`sm9249`) only watches its own box's `Gimmick` (On / Off). Putting in was shared, taking out never. `CFG.twin` tells both | read in the level's files; the report ends before it |
| "captain cabin key should sync for the locker" | The use is told once, dropped if the cabin is not loaded in time or another lock within 3 m was used just before. `CFG.twin` tells that the locker is open, kept for an hour, again when the other player returns | those gaps are read in the code; which one it was is not known |
| "evelyn jumpscare ... should be per person" | `c04e75_00` was played by hand on the joiner. Now "own" in `SCENE_RULES`: each game's own script starts it when its player gets there | proven (both files) |
| "remote bomb is held like a knife?" | Sets 230 and 240 have no hold pose; the game uses the item set's raised fist. Carried low now (`GUN.LOW`) until aimed | read; the look is not tried |
| "not visible when placed on the ground" | The log says the model was shown at the right place. It is made the way the visible hand copy is (no folder) | GUESS; `R.look` writes what the game says a second later |

- **Read next:** `fuse_and_locker` (new), the button lines "the lift is here" / "called" / "still counted as moving", `counts.lift_unstuck`, `lift_opened`, `lift_called`; remote bomb "a second later".

## 13.73 (23 Dec, v0.13 alpha 47): the trap room's keypad scene and spikes, the 30 s hitch

From the joiner's 22:47 report (both on 13.67). NOT RUN IN A GAME; test: `py -3.12 tools/lua_1373_keypad.py`.

- **The scene twice, PROVEN from both files:** the flag `c03_4_Main_AnsyouBangouInteract` (heard 6506.8) takes the story from 300 to 400, and step 400 starts `c03e41_00`. It was held as "not a quiet moment" until 6539.3 because the same scene had been played by hand meanwhile. It then arrived together with `LucasAppearEventEnd`: the level started the scene again and the story went 300 -> 500 (the host's went 300, 400, 500). Now the flag is in `SET_PIECES` (at once), and `LEVEL_FIRST` gives the level 3 s before the scene is played by hand.
- **The slow drag:** the scene draws its player to the keypad from wherever they stand. `CFG.story.keypad_first` puts them there just before the flag is written. That this is the whole of the drag is NOT proven.
- **The spikes:** `400_PanelFromDeadGimck` (step 400 only) arms the trap (`sm1733`) when the panel is in `InteractTest_AfterEvent`; the joiner's story had skipped that step. That this is why they stayed up fits everything read, but the report has no line of the trap itself. `CFG.bday.pad_trap`: spikes set off in one game are set off in the other (`trap`, on the keypad's own message; older builds ignore it), and my own first code arms them when no script did. Each game decides by itself whether its player is hit, so both can be hit now.
- **FPS:** the debug file cost the joiner 40 ms in one frame every 30 s (15 to build, 29 to write 1.8 MB). It is made in slices now (`CFG.dbgf.begin/step`, 1.5 ms a frame); collecting the report is still one frame. The six freezes of 0.3 to 0.9 s in this report line up with a scan of the game's files that Claude ran on the same PC, not with a part of the mod.
- **What to read next:** `birthday_room.lines` ("the spikes: ..."), `counts.spikes`; `story.recent_events` (one `c03e41_00` each); story flow `69442936` must show 300 -> 400 -> 500 in both; `perf.debug_file.most_in_one_frame_ms` and `slice_error`.

## 13.72 (v0.13 alpha 47), 23 Dec, by Claude A: the flamethrower's sound and small flame, the muzzle flash, the key cards

The 16:23 and 22:40 reports (both 13.67) and two things the owner said in chat. **Checked in a stand-in only (`tools/lua_1372_flame.py`, `lua_1354_cards.py`), not run in the game.**

| Asked | Cause and change | State |
|---|---|---|
| "Flamethrower audio won't stop" | The stop named the wrong object: read in re7.exe, `trigger(id, object)` files a sound under that object (their body), `stopTriggered(id, seconds)` only meets sounds of the container's own object. The report had 5 flames and 6 stops, all over, and still sound. The game's JET_OFF did end it, but was left out after they walked far away while firing, and nothing ran during a load. Loop and end now play on the sound object itself, which moves with the muzzle (`S.jet_sound`); a load stops it | read; which of the two ways it was in that session is not in the file |
| "the flamethrower doesnt have the flame at the tip" | The game burns effect 02 (FlameOff) at the joint vfx_muzzle2 while the gun is held; only firing was told. `f\|2` says so (an older build takes it for "off"), shown by `S.pilot_tick`. Effect 03 (while firing) moved to that joint too | read; the look is not tried |
| "sometimes when firing shotguns or submachine guns the muzzle flash doesnt come out of the guns muzzle" | The flash of the other player's gun stood 0.4 m before their body, 1.3 m up, never turned. It takes the joint vfx_muzzle of the gun in their hand now (`S.muzzle`) | the old place is certain; that every gun's model has the joint is not checked (`fx_guess` counts those without). My own gun's flash is the game's and not touched |
| "we didnt use up the keycards yet it putt them in anyway" | Each pressed the reader of the card the OTHER one had, and the press used it (13.54). A card is put in by its holder now while they are here (`holder`); gone, dead or in another chapter: as before; three minutes at the reader open it | proven. The card staying in the bag is the game's own (`_IsReduceItemWhenSucess=False` in fsm 17441 and 22106) |

- **Read next:** `weapon_sound.flame` (`sounding`, `pilot`), `counts.pilots`, `fx_muzzle` against `fx_guess`, `flame_errors`; shared_keys lines with "without LucasCardKey".

## 13.71 (v0.13 alpha 46), 23 Dec, by Claude A: house Jack in the garage, Ethan's voice at the backyard TV

The 22:26 report, both files 13.67 (host clock = joiner clock + 54.4 s; the owner is the joiner). **Checked in a stand-in only (`tools/lua_1371_garage.py`), not run in the game.**

| Asked | Cause and change | State |
|---|---|---|
| "teleporting jack in this report too" | host 5324.3: his knee grab on the host begins; 5325.9: in the middle of it he is given the joiner as target, so the hold is told as one on the joiner, whose own Jack does it again 2.8 m away. He keeps the one he holds now (`A.update`, `hold_kept`) | proven for one of the four grabs. The other three really were on the joiner; there the jump at the hand-back is what 13.70 slides |
| "jack when he explodes he then is sanding up and saying quotes while glitching out" | his last hold (Chapter3Battle1FinalClimax_EM) stood on its last frame after the explosion, as it should, and our rule for hung grabs (`A.grab_end`) ended it at 5459.6, 1.3 s after the fight was over: he got up. Only the grabs in `enemy.GRAB_KINDS` are ended now. The joiner's copy, put to sleep by the level at 5419.2, was woken again by `enemy.wake`: left asleep for 60 s after c03_1_Main_GarageBattleEnd (`enemy.garage_over`) | proven |
| "jack also doesnt turn the cars steering wheel" | read: `CarInGarage.applySteeringOnPlayerDriving` turns the joint `Handle` only as far as a player drives. The same turn is made for Jack in both games (`S.turn_wheel`). His hands do not follow it | read, the look is not tried |
| "lucas tv after the happy birthday section plays but doesnt play ethans audio" | only the one who presses plays c03e43_00, and Ethan's line is taken to be in that move (read: lines in clips go through `SequenceController.drawMessage`). It is told on the speech message as "EthanAtTV" and said there by the other's own Ethan (`V.at_tv`) | likely; both games need 13.71 |

- "jack park: ... back" was written every second (1300 lines in the host's file, which pushed older lines out): once per change now.
- **Read next:** `enemy_aim` counts `hold_kept`; `garage_car.counts.wheel_turns` and the line "the steering wheel is left alone"; `enemy_speech.counts.tv_lines` and "told: EthanAtTV" (0 = his line does not go through `drawMessage`).
- **Risk:** if the level does not put Jack away itself on the host after the explosion, he stays lying there.

## 13.70 (v0.13 alpha 46), 23 Dec, by Claude A and four helpers: the 22:09 report and Ethan's friend

Both files of that report are 13.67 (host clock = joiner clock + about 54.5 s). **Checked in stand-ins only, not run in the game.**

| Asked | Cause and change | State |
|---|---|---|
| "Didnt pull me out of the ship flashback" | Eveline's scene c04e76_00 was played by hand on the joiner before their own vision script asked for it; the game refuses a scene that is running, so the script never hears its end. The four vision scenes are left to the level now (`CFG.story.LEVEL_ONLY`); `GS.vision_tick` lets a ship vision out after 30 s when no scene has run for 5 s | the refusal is read in the game's code; that it happened that evening is likely, not logged |
| "Flashback filter inconsistency" | the vision's own story step (50 to 100) was taken for "the story went on" and the host's filter went off 11 s early. It stays while the vision's script is on (`F.running`) | proven in the logs |
| "Ethan doesn't have the right watch health screen" (the owner: "Wrong health level") | the health told was right (1090 and 359 of 1100 = 991 and 327) and the game itself sets nothing but that frame, but with every update; we set it once. It is read back every 0.25 s and put on again (`W.recheck`) | NOT proven |
| "Tight space animation cause other player to disappear" | the game runs a squeeze as an event; both in one counted as "both in a cutscene" and hid each from the other. `CFG.scene_hide.check` leaves squeezes and the low beam out | likely |
| "Jack grabbing teleporting sync issue" (the owner: house Jack) | no report has such a grab. After a hold he slides back to the host's place in 0.5 s, no longer in one frame (`enemy.hold.slide`); the rest is journal | NOT proven; jumps during the hold are not touched |
| Ethan's friend: "it should only get hurt when an enemy hits it" | an enemy within 1.6 m took health every 1.2 s. Now one hit per swing: `HitController.requestCollider` and `isNowAttacking` together, within 2 m and turned to him (`CFG.friend.fight.strikes`) | read in the game's code, not seen in the game |
| Ethan's friend: "when you pick up a gun then ethans friend unlocks it" | he says so, and the grenade launcher and the burner count too; launcher rounds no longer fit every gun | done |

- **Read next:** `gimmick_sync.lines` ("my vision waits", "let out of it"), `flashback_filter.counts.kept_on`, `ethan_watch.counts.drift` and `last_look`, `health.scene_hide`, `enemy_clips.holds`, `health.friend.fights.strikes` (`hooked`, `shapes_seen`, `last_error`).
- **Risks:** a joiner who does not walk into a vision's trigger no longer sees Eveline's scene; the mine visions have no way out of their own; a filter can stay up to 90 s too long; Jack may skate for 0.5 s; a friend who is never hurt means the swing was not recognised (`shapes_seen` = 0).
- `tools/lua_1349.py` fails since before this build: its stand-in has no `CFG.zoe`.

## 13.69 (v0.13 alpha 45), 23 Dec, by Claude A: Ethan's friend can be given things again

The owner: "lets check the ethans friend stuff ... check what I had done and continue on". `addons/friend.lua` had not been touched since 12.157. **Checked in a stand-in (`tools/lua_1369_friend.py`), not run in the game.**

| Found | Change |
|---|---|
| F7 was the only way to give him anything and is gone since 13.34, so he could get no gun, ammo or healing item; his texts still said F7 | ammo and healing items discarded within 3 m go to him (`CFG.friend.catch`, called where a discard is put on the ground). Everything else lies on the ground as before |
| A gun cannot lie on the ground, so one given away could never come back | he gets his own copy of each handgun, shotgun, machine gun or magnum you carry, you keep yours (`CFG.friend.guns`, a switch in his menu, `friend_copies_guns`). This changes the 10.8 rule "a gun you give him leaves your bag" |
| Nothing ever came back from him | "Give it back" in his menu: on the ground, up to 30 at a time, off his list only when it lies there |
| A discarded coin that cannot lie on the ground was sent as "id\|n\|c", which `bot_answer_gift` does not answer: the coin was lost | he carries it, his menu gives it back |
| A shot the game refuses (a grab, a cutscene, a pause after an exception) cost him a round | the round goes back, he looks again after 1 s (`fight.stats.held`) |

- **Read, no change needed:** his shots go through `HIT.apply`, which never makes the damage call on Em8000 / Em8100; the launcher refreshes an installed friend file; every function of the main script he uses still exists.
- **Still not proven in the game:** that `require("re7mp/friend")` loads him (12.157). The owner's game folder has no `autorun/re7mp` folder: he has not been installed there since the split.
- **To try him** the launcher has to carry the new file: an older launcher puts its own older friend.lua back.
- **Read next:** `health.friend` (`guns_copied`, `carries`, `fights.stats`, `fights.state`), and the log line "Ethan's friend is installed".
- **Known limits:** enemies hurt him only by distance (simulated); he does not open doors or press anything; chat is still echoed back ("echo: ...").

## 13.68 (v0.13 alpha 44), 23 Dec, by Claude D and two helpers: the trap room's door keypad, one set of Zoe's ingredients

| Asked | Cause and change | State |
|---|---|---|
| "Happy birthday correct code should sync keypad for both" | the other game got only the story flag, its door script waited for its own panel. The result is sent now (`CFG.bday.pad*`, on the gimmick sync message) and the other panel and door go on without moving a player who is away | cause from a report, fix not tried |
| "Happy birthday wrong code should exit both out of keypad after entering" | a wrong result was never sent. Now a player at the keypad is let out through the game's own exit; away = nothing happens. Right beats wrong | cause from the code, fix not tried |
| Zoe's ingredients: "the game should think both players have it when only one has it" | the presser carries it, the other's copy is taken out again; `app.fsm.ItemTest` for the two ids passes for both (`CFG.zoe`, message 63 "z|arms|heads"). In doubt both keep a copy | not tried |
| Build number in `defaults.json` | was left at 13.66 in alpha 43 (only `lua_defaults.py` compares it) | fixed |

- The owner means only the door keypad; the tape's picture and word locks are untouched.
- **Read next:** `zoe_items` (`test_seen` true for both ids, `copy`, `lines`).
- **Known gap:** Zoe's ingredients with 3 or 4 players were only reasoned through.

## 13.67 (v0.13 alpha 43), 23 Dec, by Claude D and three helpers: crates that burst for both, the guest house fridge, Jack's weapons, the watch, menus that are off

| Asked | Cause and change | State |
|---|---|---|
| Crates vanish when the other player breaks them | the copy was marked broken and hidden. Now the game's own `RigidBodyDestruct.setBreak`, in the game's own turn, the crate itself as the attacker (`P.break_now`); older news than 8 s is taken away as before | seen in two copies: host breaks, joiner's bursts (21 pieces, same item) |
| Some crates do not break | a crate smashed within seconds of a scene or event was taken as known and never told (`held_box` counts them now) | code and report counts, not tried |
| Prop sync | Lucas's balloons drift, counted as pushed, and used up the send budget and all follow places (39,000 sends held back in one session); they are left out. 16 props at once, not 8 | not tried with the balloons |
| "A menu is open" | a menu whose state cannot be read counted as open: 21 of them in one copy after Continue. Off or not drawn = not open (`CFG.menu.poll`, `switched_off_not_open`) | seen in two copies; whether real sessions had it is not known |
| Guest house fridge (sm0329) | `SetSwitch` set the flag, the door's machine never started. `P.run_swings` starts it on the stand-in | the fault and the repairing call seen in two copies, the finished automatic step not |
| Jack with two weapons | the deputy's scene hangs the shovel on another object; "has a parent" counted as in his hand (`W.on_body`, `W.clear_old`) | from reports and re7.exe, not tried |
| The other player's watch | a new display at every load, the old ones kept drawing old health (`W.after_load`) | likely cause, not seen on screen |
| Zoe's ingredients | nothing changed: one press runs the pickup in both games, so each player gets a copy (12.154). Zoe wants both in ONE bag | question to the owner |

- **Read next:** `world_sync.counts` broken_for_real, break_failed, held_box, swung; `prop_sync.counts.balloon_skipped`; host `ewpn.lines` "Shovel+^,Roller-,FireAxe+@"; `ethan_watch.counts` displays (1 or 2) and kept.
- **Risk to watch:** a crate with a bomb or insects now really breaks in the other game too.

## 13.66 (v0.13 alpha 42), 23 Dec, by Claude A (built) and Claude D (the review's fixes): the host's BioRand seed goes to the others, progress bars

**Launcher only; the game script has new words and nothing else.** The host adds a seed once, the others get it with one click (docs/BIORAND.md, "The host's seed for everybody"). Bars for that, for a bug report's files on both sides, and for the launcher's own downloads. A report's file over about 24 MB arrives now: the 3 minutes count without progress.

**A safety review found 13 faults, all confirmed in the code and changed:**

| Fault | Change |
|---|---|
| A host could show a harmless list and send another with the same 32-bit id | the whole list is compared, three times |
| Host leaves while the joiner's seed waits for RE7 to close: installed again and again, with message boxes | dropped when the host changes; one install for each yes |
| The old seed was taken out before the new one was found not to fit | checked first; linked files need no space |
| Closing or updating the launcher in the middle of an install | it waits |
| Hellos and 1-byte requests kept the host busy | limits |
| A peer could open Explorer windows again and again; "WAIT" for ever after Stop | only for the report filed here, one folder a report; Stop is an end |
| Smaller: power cut, Cancel against install, unreadable offer, leftovers of 1.5 GB, wrong offer after an error, everything read twice | see the comments marked 13.66 |

- **Checked:** `test_seed_review`, `test_seed_review_host` and the rest of `RE7MP_ONLY_BIORAND`, the installer checks, one full C++ run: one failure, `core_tests.cpp:1341` (a TCP host that comes back must be seen within 2.2 s). It is a timing check and older than this: 13.65's own tests fail it 13 times in 20, 13.66's 3 in 10. The window's own part (closing during an install, the report after Stop) was compiled and read, NOT clicked through.
- **NOT tried:** real Steam, a real BioRand seed, a game with one, the bars while they move.
- **Decided for now, the owner may say otherwise:** a seed with scripts the launcher does not know can be taken, with a warning and "No" ready.
- **Read next:** "BioRand:" lines in both launchers' logs; how long a transfer took over Steam (7 minutes for 100 MB is a guess).

## 13.65 (v0.13 alpha 41), 23 Dec, by Claude A and four helpers: more supplies, presets of your own, eight bugs

**Tried in two linked copies (host and joiner, no headset):** wounds, shower, lift button. The rest was only read and script-tested (`tools/lua_1365_*.py`). Reasons are in the comments marked 13.65.

| Asked | Cause and change | State |
|---|---|---|
| Supplies not felt | 125 % of a box of 2 to 12 was one bullet, 8 boxes in 28 minutes; now 130/160/140/115, healing and crafting too (they stack: herb 5, bottle 3, gunpowder 10) | page seen on screen |
| Presets of your own | `balance_saved`, `[balance_presets]` in re7mp.ini | seen on screen, saved and written |
| Scars | only a real contact paints; each `paintStamp(Scar)` on an enemy is told, held to a bone (`CFG.scars`, letter "m" on kind 9). A player's OWN shots do leave marks | pistol: 2 told / 2 shown, 3 / 3; knife not tried |
| Narrow gap | the clip from the far end is mirrored (`CFG.jack.mirrored`) | not tried |
| Shadow puzzles | the puzzle's camera is on a stage under the floor and 13.52 pulled the body there (`CFG.puzcam`) | not tried |
| Lucas's TV 2 | `sm1468_TV02A_Event`: the video is told, nobody is moved | not tried |
| Mia's vision, chainsaw | ThinkState 6 switches her drawing off and her AI, off on the copy, switches it on (`enemy.vision_step`) | not tried |
| Lift door button | `sm1909` out of BRING_NAMES and OWN_PRESS_NAMES, `X.DOOR_NAMES`; the panel `sm1874` still brings | both directions, the presser 20 m away: the same steps in both, nobody moved |
| Shower | a zone, not a press (`CFG.bday.rain`) | both directions: on and off in both |
| Clown | 13.59's step overtook the item use; it waits now | not tried |

- **OPEN, a host crash, the same in alpha 40:** both shot Jack in the house, then `CFG.chap.go` to the birthday tape: c0000005 at re7.exe+24246f1, called through REFramework's hook of the managed object release (`via.dti.finalize`), three times in three tries (13.65 twice, 13.64 once). Without Jack and the created weapons the same jump did not crash. Most likely the test's own items (`createItemInstance`) or the jump out of a fight; nobody has reported it from play. If a report has that address, start here.
- **Questions for the owner:** should Lucas's first TV (the chair) stop fetching the other player too? Should the host see the Mia only the joiner's vision brought?

## 13.64 (v0.13 alpha 40), 23 Dec, by Claude A: VR run for the first time, in a simulated headset

**Meta XR Simulator 210 in one of two linked copies (the VR player is the joiner, the other a flat host). No real headset yet: comfort, readability, real controllers, haptics and frame rate are still unknown.**

- **Seen working:** the game starts in VR (OpenXR); the hands are read at 0 cm from REFramework's own place; the other game shows them within about 3 cm, at rest and moved (heights and reach of both hands, forearm, head), and puts them back; `R_Wep` hangs on `R_Hand`; left hand up + grip: a short trigger pings, held 2 s teleports (4 m) with one black moment; the grip revive (3 s) got a downed player up with full health; the mod's messages show as subtitles; no errors on either side.
- **Changed (`addons/vr.lua`):** "Story" and "Model" chat lines (the debug callouts) no longer become subtitles.
- **Also seen:** one player got up from the dinner chair and the other followed (`CFG.chair`, 13.54).
- **Weapons (Jack in the house, the VR player is the joiner):** three pistol shots, 100 health each, the same in both games; two knife swings that touched him took 100 and 50, the same in both games (the 13.36 worry about a joiner's VR melee). The pistol and the knife sit in the real hand on the other screen; the arms and sleeves look natural.
- **Not tried:** F2 with the stick, spectating, holding hands (needs two VR players), the head's turn, kneeling, walking.
- How it is set up: private, `XR_RUNTIME_JSON` for one process; a pretend controller counts as idle, so `VR_MotionControlsInactivityTimer` is set very high in that copy.

## 13.63 (v0.13 alpha 40), 23 Dec, by Claude A: balancing for each boss

- **Asked:** "balance some bosses different to others ... the jack chainsaw fight being way too easy and molded being well adjusted on 2 player".
- **Changed:** `tough_` and `hard_` numbers for six bosses (`CFG.bal.WHO`, `pick`, `boss_near`; `balance_options.hpp`; a third tab in the launcher). Kind 59 carries the boss's name at the end; an older joiner ignores it but holds hits at x0.35 at least. An older launcher's saved numbers keep the preset's for the bosses.
- **Checked:** `tools/lua_1363_bosses.py`, `lua_1355_balance.py`; the launcher compiled, `RE7MP_ONLY_BALANCE` passed. **Not run in a game, and the new tab was not looked at.** 160/120 for chainsaw Jack is a guess.
- **Read next:** `health.balancing`: `in_use` begins with "(chainsaw)" in that fight, in both files; `written_now`; how long the fight took.

## 13.62 (v0.13 alpha 39), 23 Dec, by Claude C and helpers: balancing, BioRand 7 (stage R1) and VR, with 13.61

The branch `work-next` (13.55, reviewed as 13.60) merged. **Compiled as one launcher for the first time (MSVC, no errors); the full C++ run, the BioRand run and the installer run pass.** The launcher's new pages were not looked at. **Nothing was run in a game, with a real seed or with a headset.** Read BALANCING.md, BIORAND.md and VR_TEST.md. Balancing is off by default and pauses while one player spectates (10 s). Kinds: 59 balancing, 65 VR, 66 BioRand. Next report: `health.balancing`, `biorand`, `vr_addon`, `vr_hands`. Known gap: a save made on another seed is not noticed. The C++ test runs share one temp folder: never two at once.

## 13.61 (v0.13 alpha 39), 23 Dec, by Claude C: the review of the combined 13.59

No certain softlock was found. Fixed: (1) weapon changes from the script's frame (`aimfix.before_cut` at the chainsaw door, `aimfix.give`) now run in the game's own turn, the door's press behind them; (2) alone at a scorpion door or the spider puzzle with nothing known of the item: opens after 180 s; (3) a piece the other player placed no longer stops the net for good (600 s). Not run in a game. **Not reviewed:** item box calls, tool hiding at the chainsaw door, the map marker, the title screen, sewn hand and watch, mixed builds, frame rate.

## 13.59 (v0.13 alpha 38), 23 Dec, by Claude C and helpers: the owner's list of 23 Dec 07:30

**NOT run in a game. The review of the combined build had not reported when this was pushed: read "Unfinished" in WORKING_NOW.md.** Reports read: 06:29, 06:45 and 07:42 (one session, both on 13.57, joiner = host + 46.74 s). Details are in the comments marked 13.59 and in the commit messages; tests are `tools/lua_1359_*.py`.

| Asked | Found | Read next in the report |
|---|---|---|
| Crash 07:42 (joiner) | PROVEN: `reduceItem` from the script's frame freed the cake bomb while a worker thread walked the bag. **Bag changes only through `items.take_out` / `CFG.marg.jobs`** | - |
| Black goo | the swarm is stopped only in story step 800, which the host's game skipped (`G.hole`) | "the hole:" |
| Boards, fight 1 | our sync cut the step FloorOff off (`GS.serve`, `GS.LID`, `GS.MEND`) | "the floor over the pit:" |
| Boards, greenhouse | the whole boards are an object of their own (`P.ghw_swap`) | "the greenhouse window:" |
| Her insects | dead bodies were never free again (`CFG.deadhide.free_bug`); her death runs in the game's turn | `dead_copies` |
| Birthday room | one bomb, one press for the clown, one winding key, the watcher of the cake is not frozen (`CFG.bday`) | `birthday_room` |
| Shared: crow and scorpion key, statues, lantern | `items.SHARE_NAMES`, the net in `CFG.sharedkey` | `shared_keys` |
| Spider puzzle | the gap's player parts were the stand-in's; it opened too early | `player_anchor` |
| Fridge (which one is a GUESS) | the resting place is told (`CFG.tray`) | `morgue_coolers.events` |
| Steroids, cutters, corrosive | what is held is asked of the game (`W.held_kind`), tools of scripted moves (`W.MOVE_TOOLS`) | `weapon_models.things` |
| Chainsaw: slow, T pose | the saw left an aiming hand (`CFG.aimfix.before_cut`); the T pose is a GUESS | `aim_with_empty_hand` |
| One and two hands, candle, narrow gap | `gmot.want`, `CFG.jack.sidestep` | `game_motion.counts` |
| Watch | the health is a frame and was never sent (`wh|`) | `ethan_watch.health`, `.pictures` |
| Stitches, green man | the hand pl0021 (`CFG.armcut`), `CFG.body.on_title` | `cut_hand`, `body_lab` |
| Map | a second marker of the game's own (`CFG.mapmark`, kind 73) | `map_marker` |

**Riskiest:** the wall and bomb in Ethan's birthday room, `applyEquipWeapon`, the map marker's copy, Marguerite's death on the joiner, the shared-key net opening a lock early.

## 13.58 (v0.13 alpha 38), 23 Dec, by Claude C: the garage fight when Jack hijacks the car

The 23 Dec 05:36 report, both files, both on 13.56 (joiner time = host time + 33.9 s). Two fights in it: the host drove and Jack hijacked the car (joiner 1016 to 1131), then Jack's own drive (1272 to 1373; crash and explosions were played on the joiner there). **Nothing of this has run in a game.**

- **Jack frozen after the beam crash, and standing through the car's roof: PROVEN.** The scene moves him then (`InteractAction_EnemyHit`, `_PlayerAndEnemyCrash`, `_EnemyGetOutAfterHijack`, `_ExplosionBack_em3000`, the host's `jack_does.log`); the joiner was sent bank 0 (`bank0_skipped` 143). `snapshot_one` let only the wall break through, and that one did play on the copy in the same session. The garage's go too now, not `_EmGetInto`.
- **Through the roof for 5 s:** the host does not list him while he is under the car or on the roof; his copy is hidden at once then (`S.jack_gone`).
- **The car did not burn: PROVEN.** The fire is `CarInGarage.AfterCrashCommon`, run in the state `EnemyGetOutAfterHijack`. The joiner's car was a paused puppet until it was set to the wreck. It is put in that state with the runner's now (`S.hijack_out_start`); 4 s after the end it is set to the wreck as before if it did not get there.
- **The car jolts: NOT proven.** (a) `CFG.pieces`, a recorder from 12.31, stopped the game for about 0.1 s at each crash (`perf.frame_gaps`: 9 of them, "world modules"): off, and the saved switch is not read. (b) Gaps of up to 174 ms between packets with the car 126 ms behind: it stays behind the longest gap of late, and runs ahead 0.04 s at most (was 0.12). (c) A standing car was not put in its place again: it is now when something moved it.
- **Read next:** "Jack climbs out after the hijack: my car plays it too"; then "my car: EnemyGetOutAfterHijack -> Final -> AfterExplosion", or "did not get to the wreck by itself"; "the host's grab @InteractAction_... played here too"; `garage_car.counts.car_pushed`, `playback.pushed_most_m` (big = (c) was the jolting), `car_dry`, `delay_s`.
- **Riskiest:** `S.hijack_out_start` (crash marker "car"). While Jack rides the hijacked car the joiner does not see him (the host does not list him): open.

## 13.57 (v0.13 alpha 37), 23 Dec, by Claude C: Ethan's watch was hollow on the other player's arm

- **Asked (picture, joiner on 13.54):** "the watch is hollow for the other player". **PROVEN from the joiner's running file:** 424.8 s the first try at the watch's display threw ("Invoke threw an exception") and its screen was switched off, as meant; 471.1 s, after a load, the display was made, but nothing switched the screen on again.
- **Changed (`CFG.watch`):** the screen is switched on with the display; a failed try is made again every 5 s, five times (before: only after a load). Check: `tools/lua_1350.py`.
- **NOT known:** which call threw; it is written down now (`ethan_watch.last_error` begins with the step). **NOT tried in a game:** the fix, and whether the second picture (ui6010) really shows their health once the screen is on.
- **Read next:** `ethan_watch.log`: "its display is made (1 screen), the screen is on". A screen that is on but black or wrong = the picture, not this fault.

## 13.56 (v0.13 alpha 36), 23 Dec, by Claude C: the code review of 13.54, and the level scripts' step names

**NOT run in a game.** 13.54 went out as alpha 35 before its review was back. The review (one helper of Claude A, the whole diff read) and the step name audit (branch `work-states`, merged here) are both done now. 13.55 is the branch `work-next` and is not in this.

| Found | What it did in 13.54 | Now |
|---|---|---|
| **Slow walk (`CFG.slow`): a softlock** | the table's `back = 1` is a Lua integer; a game Single gets about 0 from it (known from the anchor code), and the game keeps max(0, rate). So "PUT BACK to 1.00" stopped the player for good, until a Retry or another speed script. Traced in the code and the exe, not seen | `+ 0.0` |
| Mia's laptop (`CFG.laptop`) | the net never ran: `GS.child` gives a `via.Transform`, not a GameObject | `get_GameObject` first |
| Shared keys (`CFG.sharedkey`) | up to five searches of the scene a second, all game long | a key that went at once is not looked for (but the blue card is); others every 5 s after a minute; a lock that is not loaded every 5 s |
| The grate (`spend`) | a host who came more than 90 s after the joiner had his trigger switched off although `CFG.spawns` had given up: no Molded for him | the host's trigger is spent only while the spawn is still asked for |
| A vision without a known name (`CFG.flash`) | begun a second time after 10 minutes | once |
| Body bags, chainsaw Jack's bubble open | the joiner's bag took his health twice | one health drop after a bag hit is left to the host |

- **Step names (`work-states`):** `pakread/fsm.py` lost the first state of 1,583 of 1,589 machines. It reads them by layout now, and `tools/research/check_states.py` checks every state the script names. Corrected rows: Andre (`200_Corpse_Appear`), the cop scene (Jack is switched on again when the host's scene ends second), the backyard TV, `600_AutoSend`, `100_FlashBack01`, the old house windows, the dinner table. Reasons are in commit 4895f11. The copy of `fsm.py` outside the repository is still the old one.
- **Found, NOT changed (forcing: the owner decides):** 57 of 173 told steps in the 23 Dec reports had passed over a state the look never saw, and the other game was put past that work. A `GS.VIA_STEP` row each would do it: `1WayOpen` (`Wait` -> set `InteractOff`: unlocks the door), `100_sm0287_LivingSecretDoorSlowOpen` (`StateEnd` -> `AdvancedEnd`: opens the secret door), `300_JackCutLeg` (`StateEnd` -> `CutLegOrder`), `200_Jack_Event_SpikeRollerEnterBathroom_AIOn_FFS` (`state02` -> `State00`: Jack and his AI on), `100_MapExObject_ShutterLock` (`StateEnd` -> `AdvancedEnd`). Seen only told: `500_BGM_StopJackBattle`, `400_Jack_BattleStart`, `900_ColliderOn_ShutterInBattle`. The state names are proven, the effect is not. `check_states.py steps` lists the rest.
- **Lesson for the script tests:** the stand-ins took any number and any object, which hid the first two. They refuse an integer for a Single and `getComponent` on a Transform now.
- **Read next in the report:** `slow_walk` ("PUT BACK to 1.00" and the rate after it), `mia_laptop.lines`, `shared_keys`, "switched off, it was done for the other player already", `bag_left_to_host`.

## 13.54 (v0.13 alpha 35), 23 Dec, by Claude A and nine helpers: the owner's playtest list

**NOT run in a game. The code review of the whole build was still running when this was pushed: read "Unfinished" in WORKING_NOW.md first.** Each part has a script test (`tools/lua_1354_*.py`), its reasons in the comments marked 13.54 and more in its commit message. Both players were on 13.48 in the playtest, so 13.49 to 13.53 are untried too.

| Asked | What changed | Read next in the report |
|---|---|---|
| Burner fuel in crates and lockers | the Burner owner's own table is rolled for a crate the partner broke; lockers: no fault found, only logged (guess: the story part that picks the drop table stayed behind) | `world_sync.burner_fuel` |
| Garage car fight | one clock, wreck dressed alike, hits told (`setupDamaged`), body in the car | `car_sync` |
| Cake fire | the burst flag waits for my own fire, 16 s at most (`CFG.cakefire`) | cake fire log |
| Wire bombs slow | the blast is told at once from a hook | `bombs` |
| Cooler, grate, hatch key, dissection room key | tray opens from its flag; grate falls once for both; both keys shared with a net at the lock (`CFG.sharedkey`) | `shared_keys` |
| Keycards, toy houses (bedroom, Lucas's attic) | team card at the reader; one card no longer lights both readers; the houses open for both | `puzzle_sync`, `shared_keys` |
| Body bags | the kick and swing on the stand-in, a joiner's kick can hit Jack | `bags` |
| Boathouse Jack freezes | NOT proven; his goals follow his new target, a dead host no longer ends his fight | `mutated_jack` |
| Jack's wall break | there are two walls; the solid one goes too; his way through is sent | world sync |
| Dinner chair, ship safe, Mia's laptop, camera PC | `CFG.chair`, the solve of the paintings is told, a net for the laptop, clicks counted (`CFG.pc`) | `dinner_chair`, `mia_laptop`, `ship_pc` |
| Flashback filter, ringing | `CFG.flash`; the ringing stops when its script was left behind | `flashback_filter`, `marguerite.ringing` |
| Slow walk that stays | `CFG.slow` puts the speed back when the level's own step was skipped | `slow_walk` |
| Phones | one rule at the phone (`CFG.phring`); the 13.38 rule never worked and is out | `phone_rings` |
| Stagger from the joiner | Jack, Mia, Marguerite in the pit; her greenhouse form only shares its totals | `staggers.jack` |
| "Press to start" after a restart | answered in both games after a shared restart only | `retry_together` |
| Body late after a new game | the 150 s timer ends with the opening; 1 s after a cutscene | "the opening is over" |
| Legs frozen while a new weapon is looked at | 2006/2007 no longer count as a melee swing | - |
| Mine: story stood still after an F4 in a scene (likely, not proven) | F4 waits 90 s in a cutscene both are in | teleport lines |

- **Riskiest, look here after a crash:** `setupDamaged` (car), `activateAttackCollider` on the host (bags), `M.follow_target` (boathouse), Mia's attic death still playing through.
- **Tool fault:** `tools/research/pakread/fsm.py` drops the first state of every machine and prints "root". Rows built on it may name a wrong state; an audit is under way (branch work-states, not merged).
- Message kinds: none taken. 65 (VR) and 66 (BioRand) belong to 13.55.

## 13.53 (v0.13 alpha 34), 23 Dec, by Claude B: placed remote bombs, coins on the ground, blasts on Molded, the fat Molded's burst, the morgue's cooler and grate, Mia's music, the ringing, small finds from the logs

Nothing of this was run in a game. `tools/lua_1353.py` covers the bombs and the coins against a small stand-in. Reports read: 23 Dec 02:03 (both sides) and the joiner's running session, all on 13.48.

- **"placed bombs dont show"** (`CFG.rbomb`). Nothing of a remote bomb (`app.Bomb`) was told. The one `activate` all three end in is hooked; place, blast and pick-up are told on kind 47 with the letters P, X, G (older builds ignore them). The other game shows the MODEL only (a real second bomb would hurt twice), moves it along when it sticks to an enemy, plays the bomb's own blast effect and sound. Report: `remote_bombs`.
- **"the coin should be able to go on the ground"** (`give.coin_ground`). Proven from the item list: `createDropItemInstance` takes `DropItemSetting.DropItemPrefab` first and falls back to the bare `ItemPrefab` (the 10.12 crash). The coin has one, the levels' own `sm2164_Coin01A_DetailSearchItem`. Made only when that file is there and `get_Ready`; else the old way (into the other player's inventory). `isCanDiscard` answers yes for a coin.
- **"molded dont react to the explosions".** 13.49 told staggers and throws. A hit that tears a part off goes to `requestLostPartsAction`, which was not listened to (`HIT.fl`, `lost_parts`). **Fat Molded's burst:** it is in his Dead action, which `CFG.molded.fall` never asked for on an Em4200 copy. **His vomit** was fixed in 13.49 (the players had 13.48).
- **Dissection room cooler** (`CFG.tray`): the key's tray waits half open in `OpenInteract`, not an end state, so the other player's OpenEnd was never carried out. **Falling grate** `sm9435_DuctCover01A_FallwithEM`: started by a trigger that asks for the walker's own MorgueKey; in `GS.RUN_ON` now.
- **The joiner's unlock rewards**: six `..._Got` flags came over with the host's first item box, so `RewardManager.storeReward` gave the joiner nothing. Not shared any more; a save that has them keeps them.
- **The same item for both players** (twice in the files): every missed pickup is looked for again now, not only examine items; a load forgets them, and a drop of that item takes them off the list.
- **Hitch of 50 to 70 ms every 2 s in cutscenes after a character change**: a scene walk whose answer was not used. Gone.
- **Rope crawl** (`sm0194`, not `sm9104` as the 13.37 note says: that is the car) starts without the 0.3 s delay. A guess.
- **Garage Jack:** `OUT_FOLLOW_S` 0. The 13.51 note about "Em3000" vs "Em3000_n2" is only half the story: seated he is in neither game's list, so the 25 s never counted. Do NOT make the names match; on a joiner-run car it would hand Jack over.
- **Mia's first fight music does not stop (joiner).** Proven from the clips: the music is the sound state `BATTLE_MIA`; `End` is set by the PLAYER's half of the knife fight's finish, which only the host's game runs. Set in both games now after her death (`G.snd` in `CFG.marg`, `WwiseManager.setStateWithSave`). That call was never made from this script before.
- **The ringing after Mia pulls Ethan out (host).** A best guess: `900_EngineRoomEvelineActive_BGM` stops the endless `SND_FSM_BGM_EVELINE_SIGN` in its last steps, and a game pulled from step 900 to 950 has it switched off first. The game's own stop is played after `c04_1_MainFlow` reaches 950 and again early in `c04_2_MainFlow` (150 to 299), outside scenes. The clips of `c04e20_00` have a second ringing of their own, stopped there too.
- **"Why the host's Jack is parked mid fight":** the mod does not do it. Best guess: the game's house director (`MansionAISetController`, Despawn / SpawnExecute) takes him away when he is out of the HOST's camera; the joiner is never asked. Named in the log now ("the game's own house director takes him away"). Whether he may vanish beside the joiner is the owner's decision. **The freeze after a knock-down** was not found in the files; the boathouse line "mutated jack does" now has his standing attack's timer too.
- **Proven, NOT changed:** Mia's walk machine (`300_WalkToNarrow`): three `M.fsm:call("setCurrentState"...)` in `CFG.miawalk.lead`, `N.after_walk` and the leg start set "newstate46851B8"; the real name is "new state 46851B8", so that step never ran. `CFG.gsync.put` would do it. It would run for the first time: try it in two linked copies first.
- **Open:** Pete in the tape (his unshared step is in the journal now), the porch swing (no code for it), two quick Molded that came back after their death (the host's report is needed), kills refused in the seconds after a cutscene, `sm1866_ShipFloorHatch01A_EventBefore` not read.
- **Next report:** "marguerite: sound:" lines (Mia: "state was 3981dbdc" = the music had been left on; the flashback sound: "6277173e" on the host proves the guess), `remote_bombs.counts` (told / drawn / blasts), a coin's "is on the ground here too", `staggers.counts.lost_parts`, "dead but no death action of its own" on an Em4200, "morgue cooler ... like the other player's", "made the duct cover fall", no "_Got switched on", "turned up here later: removed", drawer lines with "of <furniture>".

## 13.52 (23 Dec): spectating, the ship's paintings, the other player's body (v0.13 alpha 34, not run in a game)

From a play session on 13.48 (one live file, the joiner's; the host's report was not there).

**Spectating: their model flickered, no name tag.** PROVEN from code and log: `state.local_pos` is the parked body while flying, put exactly where the other player stands. Their model was "too close to your camera" (0.4 m) on and off, the tag (past 3 m only) never came. New `CFG.dw.eye()`: what is drawn or hidden goes by the flying camera (`remote_hidden`, the wall test, tags, players 3/4).
**Spectating: "the body reacts to turns and falls".** The parked body is a live player. Its gravity is off while spectating (`CFG.dw.float`, back on for scenes and when alive) and it follows closer (1.5 m, looked at every 0.3 s; it was 3 m and 0.6 s; also at once when 0.5 m above or below). LIKELY cause, not seen. The turning is NOT changed: the game limits the view to an angle from the body.
**Painting puzzle.** Not synced at all before. `app.InteractRotateArt` x 3; the number a painting is left at goes out on kind 23 as `a|x|y|z|number` (older builds ignore it), the other game turns its own with `initRotRight` and sets `IsReturn` / `ReturnSuccess`, which `RotateArtCheck` reads. Each game then opens the box by itself.
**The stand-in does not catch up.** Two parts. (1) PROVEN by reading and a check: after their game was closed and opened its clock is lower, and every "root" place was thrown away as old, so the body stood at an old place. (2) A net: more than 4 m from their camera for 0.7 s (no cutscene, no scripted move) = the body goes to the camera.
**My body was gone after the host died and retried.** CAUSE NOT KNOWN. Three nets: a "dead" mark goes after 3 s of packets with a position; their body is made again after a restart in which they were dead; `CFG.real.look` checks every second that the running body follows, is where it was put and is drawn, and makes it again if not.

Read in the next report: `health.dead_wait.ghost` (gravity_off / gravity_on), `health.low_body.root` (`clock_back`, `far_from_camera`, `far_last`), `health.real_body.looks` (`bad`, `last`, `made_again`), "painting at" lines, `health.puzzle_sync` (arts_told, arts_set, art_errors). The HOST's file is the one that matters for the missing body.
Checks: `tools/lua_1352.py`.

## 13.51 (v0.13 alpha 34), 23 Dec, by Claude A: the 23 Dec 02:03 report (13.48 in both games) and the ship's tape as it was played that night

**Nothing here was seen in a game yet.** The causes come from the two reports, the owner's running game (joiner, 13.48) and the game's own files; the code ran only in a made-up game (`tools/lua_1351.py`, `tools/lua_1350.py`). Check first: the garage car, then everything in FF050.

**Level script steps without a name** (the largest find). About 1,080 of the game's states are called "new state XXXX", with spaces; `GS` takes spaces out, and the game compares names letter for letter and says nothing when there is no such state. So every such step this mod ever "set" did nothing, the 13.50 walk-past fix too. `GS.full`, `GS.has` and `GS.put` use the real name now. Because the look misses steps that last one frame, setting all of them would skip work (doors that never open), so only the ones in `GS.UNNAMED_OK` are set (counter `unnamed_left` for the rest). The two DollRoomInteractON rules named a state that exists nowhere (it was the number of AdvancedEnd).

Garage (`CFG.carsync`):
- **The car exploded in the middle of Jack's grab.** The joiner's car ran its own 8 s + 2 s timer, which the last grab switches off only in the game that runs him. It ended the fight early and that end was put on the host mid grab. The joiner's timer follows the runner's (flag 512), the runner's explosions set it off (`S.blast_follow`), and `900_JackGarageBattleEnd` is not told by the player who does not run the car.
- **Weapons in his hands in the car**: his own game put the shovel away, 0.2 s later we showed it again. Left alone while he is in the car (`W.in_car`).
- **Face not on the wheel**: the car's crash animations have a space in their names too, so none ever played on the joiner (`S.REAL_NAME`), and his own half is started by a variable the car's brain sets on him (`S.jack_var`, `bFinalAccident`). That this is the face-on-the-wheel pose is a guess from its name.
- Open, proven, not changed: `S.crash_here_start` and `jack_held` look for "Em3000" while the enemy module calls him "Em3000_n2", so his 25 s on his own AI (13.39) never applied.

House Jack:
- **Stood, then teleported after the bathroom scene**: for 4 s after a scene he was put back at 2 m and let go a frame later. He stays on the host's as soon as the scene is over.
- **Walked off for ever / vanished**: when the host's Jack was parked, the joiner's copy walked on for 5 s on its own controller; put away after 0.5 s now. Why the host's Jack was parked in the middle of the fight (host 4086.4 to 4094.1) is NOT known: new lines "jack park: ...".
- **Freezes after you get up, until his eye is shot**: NOT settled. Best match is the last stage of Mutated Jack in the boathouse; new lines "mutated jack does: ...".

Ship and its tape:
- **Lift doors**, **Alan's calls** (three scripts), **the end of the slow flashbacks** (a guess: no line in either report): shared as `GS.RUN_ON` rules.
- **Her video plays but the laptop still shows its files**: the scene was forced by name, the laptop's own press never happened. The press is shared now and the scene is not forced (`c04f04_00`, as the ship's PC in 13.15).
- **Forced into the exploding scene from the door**: "_00 plays first" took the last scene of the group for its first. `c00e62` is level-only, and _00 is only played by hand when the other player's game really played it.
- **Lug wrench** (EvOpener) is one for both. The nut it opens was already opened in both games without the item (joiner 7095.0).
- **Corrosive**: a drawer, locker or switch I use is told at once instead of after the scene (`P.poll`, `told_early`); the bottle is in the stand-in's hand while it pours.

Stand-in and Molded:
- **Late interactions** (0.8 to 1.1 s on almost every one): the wait for the first clip ran after two other waits. They run side by side now; expected 0.4 to 0.5 s.
- **Still legs while a new weapon is looked at**: that clip (2006, 2007) went out as a whole-body one; arms only now.
- **Still legs while Mia blocks**: the block flag alone started the saved whole-body block; and Mia's and Clancy's clips and weapon set were never sent (`motion_of_player` answered for Ethan only). If the stand-in looks wrong on the ship, take that second part out first.
- **Molded standing without a head**: when three hits do not kill a copy that is dead at the host, the game's own `selfDie` is used.
- A walk-in that counts up all the time (Mia at the jail door, crows) is told once in 5 s; it made up most of the host's 685 told presses.

What to read in the next report: gimmick sync counts `unnamed_set`, `unnamed_left`; garage lines "my car's own explosion timer", "the runner's explosion", "Jack at the wheel"; "jack park"; "mutated jack does"; `story.force.sequence.last`, `not_first`; the gap between "their Ethan is in a scripted move" and `scripted_moves.entries[].at`; `guard_flag_only`; `auto_repeats`.

## 13.50 (v0.13 alpha 34), 23 Dec, by Claude A: thirteen things from the 23 Dec 01:12 and 01:23 reports (both 13.48 in both games, the owner the joiner)

**Nothing here was seen in a game yet.** The causes below come from the two reports and the game's own files; the code was only run in a made-up game (`tools/lua_1350.py`).

My own mistakes, put right:
- **Props not in sync** (`CFG.phys`): in 13.37 I put a comment in the middle of a settings line; the settings after it (FOLLOW_MAX, DRIFT_M ...) were part of the comment, the first prop to follow raised an error, and the sync switched itself off in both games. The garage car had the same since 13.39 (SEAT_NEAR, CARRY_DRIFT, CARRY_MAX). New check: `python tools/find_lost_settings.py lua/re7mp.lua`.
- **The wrong hand cut off** (`AC.hand_step`): pl0010 is the RIGHT hand, pl0020 the left.
- **Mia's chainsaw kept running** (`W.saw_tick`): the game's `WpChainSaw.dropChainSaw()` plays the stop sound only while `IsEngineOn` is still set; 13.38 cleared that by hand. It is called now, and the copy lets go of the saw with `EquipManager.dropWeapon()` when the host's Mia does ("ChainSaw~"), 5 s after her death at the latest.
- **The gun pose stuck on the right arm** (`CFG.jack.apply`): when the body got new motion banks (every scene) the notes of what plays on the upper layers were cleared without switching the layers off. Joiner's file: gun_played 48, gun_stopped 46; the host's 41 and 41. Now switched off first; `CFG.gmot.act_slot` also mutes a layer nobody asked for (`left_on` counts it).

Others:
- **Running** (`CFG.run`): walk or run was chosen from the speed with the line at 3.28 m/s, and a real run indoors is on that line, so the body flipped several times a second. The game's own `PlayerStatus.get_IsMoveRun()` is told now and the receiver goes by it alone. The gun arms' jog follows the same answer.
- **Jack through the hallway wall**: sm9048_BreakWallanim is a MotionDestruct and was missing from the shared list.
- **The dinner table**: there are two. The breakable one did break on the joiner; the whole one (Event_table, food, chairs) is taken away by the level script `200_TableChange` in the game of the player who walks in only. `P.table_change` puts it in its swap step.
- **Bolt cutters late**: a jail door cut counts as a cutscene for the cutting player, so the hand scan waited. The body holds the cutters exactly while their scripted move is a chain cut (sm0316) (`W.their_weapon`).
- **Andre**: his script looks for room around MY player and skips the rise when there is none. When the other player set him off, his player half is pointed at the stand-in and his machine starts at Start (`GS.corpse`); the journal says his state 0.5, 3 and 10 s later.
- **Ladder**: two entries of the ladder's list are the same clip here, so the body froze after one rung. Each rung is a new step now (`step`, `turns`).
- **Phone replayed**: an answered phone was held 5 s and then played from the beginning over the body's own talk. A phone waits only for loads, menus and cutscenes; an event that starts late does not take the body over (`A.late_start`).
- **Mia and Jack walking past**: Mia's walk is a shared walk-in now (`miashadow_interactautosendfsm`); Jack's script was put in the walk itself and skipped the step before it that switches him on (`GS.via_step`).
- **Ethan's watch** (new, `CFG.watch`, kind 63 "w|"): from the main house on the stand-in wears it (pl0023) with a display of its own, in the state theirs is in. If the second display cannot be made its screen is off, so it never shows the wrong player's health. Crash marker "watch".

What to read in the next report: `ethan_watch` (worn, display, missing_panel, last_error), `game_motion.counts.left_on`, `run_or_walk.game_says_i_run`, `ewpn.lines` ("she let go of it"), world sync lines "window sm9048" and "the dinner table", gimmick sync lines "Andre ... after".

## 13.49 (v0.13 alpha 33), 22-23 Dec, by Claude A: Jack's grabs hold the joiner, joiner's hits stagger Molded, flying insects, the crawler's wall, repeated presses; launcher: Report a bug for RE8, no personal info in reports

"Seen" = seen in two linked copies on one PC, both started through the title menu, not in a play session between two PCs.

- **Jack's grabs are real on the first joiner** (`CFG.aim.rg`, `enemy.order_grab`). 13.47 had stopped him from trying, since a grab only worked on the host's own player. Now the host tells the joiner "he has hold of you" (HIT.MSG `g|name|x|z|grab`), the joiner's own copy of Jack is ordered to do that hold on the joiner's own player, and the joiner answers `k|name|type` (he went on to another hold) or `o|name` (over, or refused). SEEN: turn, reach, knee, head butt, throws left and right, mount: damage on the joiner, the host sees the holds; 20 of 20 turn grabs took hold. The mount kills at once when it is not resisted, and an execution ends the game for both, as before. 12 s rest between two. Players 3 and 4 keep the 13.47 rule (no grabs).
  - NOT TRIED: a hold other than the mount that takes a joiner with little health down. The 25 s window for a long hold was only seen with the mount.
- **The joiner's hits stagger Molded on the host** (`HIT.fl`, HIT.MSG `f`). The joiner's game judged the hit and staggered its own copy only; the verdict is sent now and the host orders the same reaction. SEEN: the 4th knife stab: `Slow_DM-Large` on both, health the same on both (775). The joiner's own reaction runs on until the host's comes (0.7 s) instead of being cut and begun again. The small flinch over another clip still shows for the hitter only.
- **Molded clips** begin at 0 on the joiner when the host has just begun them (needed for the fat Molded's vomit: its effect hangs on early frames; SEEN on the joiner; the vomit's damage to the joiner is not proven), and for Em4xxx the clip that really plays is sent, not the first one of the tree (`enemy.leaf`).
- **"Invisible Molded": could NOT be reproduced.** Nothing was changed for it. A report with the time and the room would help.
- **"I cant do damage to the flying bugs".** Two things proven: (1) the copy kept its gravity towards the wall it had started on, was pulled up to 1.6 m away from its place between two updates and lay on its side. Both switches are off now while it is a copy (`CFG.molded.weightless`) and given back to one on a wall when it is let go (`weight_back`). SEEN: a resting one 0.00 m from the host's, flying ones 0.1 to 0.9 m with readings a moment apart, no drift. (2) the hit itself worked before too: real pistol shots of the joiner's killed one on the wall and one held still in the air, on both sides. So the jumping about was most likely what made them hard to hit. NOT TRIED: a real fight with a swarm.
- **The crawler's wall in the basement** (sm9451_RightArea_BreakableWall) breaks for both: it is a MotionDestruct and was missing from the shared list. SEEN: broken at the joiner, broken at the host. NOT TRIED: with the crawler itself. (13.45 and 13.41 below name sm9051 / sm9052 for it: wrong, those are the walls of the attic fight with Mia.)
- **Launcher: "Report a bug..." on the Resident Evil 8 page** (`re8_bug_files`, `on_re8_bug_button`): a zip with the player's note and `re2_framework_log.txt` from the folder with re8.exe, nothing else, the Windows user name taken out, in the same "bug reports" folder; nothing is asked of the other player. With no folder or no log it says so and makes no zip. SEEN in the built launcher with a stand-in folder and a sample log; NOT TRIED with the real game (not installed here). The log holds the players' Steam names and SteamIDs (village-coop's README says so): taken out, see the next point.
- **Launcher: personal info is taken out of both bug reports** (`report_clean.hpp`, `ReportCleaner`; the owner: they get posted on the Discord). Names become "(this player)", "(the other player)" or "(name N)"; Steam IDs, account numbers, lobby IDs, IP addresses, e-mails and Windows user folders go too. The zip is called "bug report <id> host|joiner.zip", with no player name. What the other player sends is cleaned at their end and again here, since they may have an older launcher. Kept: versions, times, places, object names. Cleaning copies of 110 earlier reports left none of the known names, Steam IDs or account numbers, and every JSON file still reads. The C++ checks pass. NOT SEEN: a finished zip out of the built launcher. A player's own words in the note are only cleaned of names the launcher knows. Reports made before this still hold everything: do not post those.
- **A press on anything that can be used again is played every time** (`X.reusable`; the owner: what 13.37 did for the iron gate, for any other interactable). Before: taking turns within 30 s, the second player's press was dropped ("I pressed it myself too"), and later ones when the counts differed ("pressed here already"). Stove burners, interphone, fridge, faucet, shower, valve and the like. No list of names: the game says whether the thing can be used now (`InteractObjectBase.IsEnable`, component and object on). A press waits while it cannot, 6 s at most, or while my own Ethan is at it. Both within 2 s with the same count is one use. Old rules kept for what happens once (`X.ONCE_NAMES`: garage shutter, phones, piano ...), locks, lifts, walk-ins and the forced ones. Script test only (`tools/lua_1349.py`), NOT TRIED in the game: whether `IsEnable` really goes off on a one-time thing after its use is not proven, so watch for a one-time scene that plays twice, and add its name to `X.ONCE_NAMES`.
- **Seen, not new:** when a story jump swaps one area for another, a burst of caught read errors (`via.GameObject.get_Name`, `getComponent`) is logged in the first second or two: things of the old area are still asked. None of the calls are new in 13.49.
- **Next report:** `enemy_aim.real_grabs.counts` (told, reaches, holds_ordered, missed, let_go), `ordered_grabs` in the enemy clips' part (told, ordered, began, refused), `enemy_hits` flinch counters (told, heard, ordered), `molded.n.weightless`, `button_sync.counts` repeat_played, repeat_waits.

## 13.48 (v0.13 alpha 32), 22 Dec, by Claude A: the boathouse Jack's dive, the ship's PC, the corrosive

"Seen" = seen in two linked copies on one PC, both started through the title menu, not in a play session between two PCs.

- **Boathouse: on the joiner Jack froze as he went under (the testers; open since 13.44).** Cause proven: the host's Jack plays `Death-and-Decay_Start` / `_End` (1300, 1301) from the scene's own list, which is reported as bank 0, and bank 0 is not followed (12.29). The joiner's copy stood about 13 s on the last frame of `Collapse_front`. The joiner has the same two clips in bank 30, so they are taken from there (`CFG.eanim.SAME_LIST`, only when the copy has the clip). SEEN: both clips about a second after the host's, both players thrown down in the same second. In the last run both games ended in the same pose and place, and his death played in step.
- **"Jack is still alive after his defeat".** He is beaten by his eyes, his health stays full, so the targeting went on and both screens said "Jack Baker (Mutated) -> ...". A dead Em8100 now gets no more targets, and a dead boss is left out of the list. SEEN: `setTarget` stands still, the screens say "none near either player" (that last line was put into the running game, the file has the same rule). A guess: that this is what the tester meant.
- **The ship's PC "froze controls".** Cause proven: the shared story flags `c04_1_PCChannel01..04` moved the other player's pictures on while their own scene still waited for its clicks; after the video they stood there with no prompt until they had clicked four times. `PCChannel` is not shared any more: each player clicks through alone. SEEN: the host clicked to the end, the joiner's PC stayed on its first picture, then the joiner did the same; both got out. The PC takes the `Decide` command only.
- **The corrosive forced the other player (testers: "corrosive double door shouldn't force").** Cause proven: its doors use the item SpareKey, so they went the way of door keys (13.12, `I.key_show`), whose GimmickOpen also starts the pouring on this game's own player: walked to the door, about 3 s of pouring. The pouring is pointed at the stand-in now; with nothing to point, the lock is not shown melting (the unlock is shared by itself). SEEN on the 2F cabin's single door, both ways round. NOT TRIED: the double door in Mia's tape (sm9274 too).
- **Seen working already, nothing changed:** the corrosive box opened, the lift's fuse, the lift door on 3F (the other player sees it pulled open), the 1F corridor door's fuse going in.
- **Left alone on purpose:** taking the fuse OUT of the 1F door is not shared. The other player's door stays open for them; shared, it could lock in a player who is behind it. The two agree again once the fuse is back in.
- **For whoever tests with two copies:** two copies at full graphics settings need about 9.5 GB of commit memory each. With under 1 GB left the host copy stopped with "Fatal D3D error (6)" (renderdevicedx12.cpp 266) while loading; Windows' limit was nearly used up, and the mod's last call had finished. On low settings (6 to 8 GB each) the same load went through. Probably memory, not proven.
- **Next report:** `lines` of the enemy clips for Em8100 (bank 30, 1300 / 1301), `enemy_aim.n.dead_left`, item use lines "the other player's corrosive is not shown here".

## 13.47 (v0.13 alpha 32), 22 Dec, by Claude A: enemies go for players 3 and 4, chat for everyone, Jack no longer wastes his attacks on joiners

"Seen" = seen on one PC with a real host game, a real game as player 3 and a simulated player 2, all through the real lobby code. Not in a session between several PCs.

- **Enemies on the host can now choose players 3 and 4** (`CFG.aim.mp`, problem 4 of the 4-player spec). For each enemy "them" is now the nearest of the others who is up (first joiner, player 3, player 4), kept unless another is clearly nearer (the old metres and seconds). Players 3 and 4 get an empty object at their feet (`re7mp_target3` / `4`), as the first joiner has when their body is hidden. SEEN with the roaming Jack: before, he stood 2.5 m from player 3 and never looked; now he notices, walks up, attacks, hurts them (200 a hit), goes over to player 2 when that one is nearer, and leaves a downed player 2 for player 3. NOT SEEN: Molded, Marguerite, insects, player 4 (same code). Kept for host and first joiner only: chainsaw Jack, Mutated Jack, Marguerite on Mia's tape.
- **Jack was hardly a danger to ANY joiner, player 2 included (new find, two-player games too).** At a joiner he nearly always chose the turn grab or the overhead swing that opens a grab (`em3000_Hands_AT_SwingDown_Mad`): 29 of those swings, no damage once, because a grab needs the host's own player. At the host in the same place: spear, backhand, left swings, 200 to 300 each. His goals ask `Em3000ActionController.isInEnemyExistArea("NoGrapple")` all the time (is he where he may not grab?); while he goes for a joiner the answer is now yes (`CFG.aim.ng`). SEEN: no grab at all, 18 to 21 real attacks in about two minutes, once 1000 to 200 health in 45 s, in another run only one hit in 18 (the down swing often misses somebody standing still). **He is harder on joiners from now on: ask how it feels.** Em3000 only.
- **After a grab on a joiner his choice went back and forth every 0.25 s** for up to 12 s: the stealth rule ("nobody on his mind, take the one you see") against the grab pause. The stealth rule now waits for the pause.
- **Chat and pings reach everybody in a lobby of 3 or 4,** with the right name: message kind 64, "c|name|text" / "p|name|x;y;z". The launcher writes the player's own name into the team file (`me`). SEEN from all three. Two players: kinds 1 and 2 as before. Everyone in the lobby needs 13.47.
- **A lobby list nobody refreshes is dropped after 10 s.** With the launcher closed in a lobby of 3 or 4, the game kept players 3 and 4, and the 4-player rules, in the two-player game after it.
- "Everyone ready" instead of "Both ready" with 3 or 4.
- **Players 3 and 4 still miss:** button presses (kind 26), story step numbers (18, 40), the item box (37), giving items (5, 6, 10), the F2 "stuck" vote (44), menu and cutscene holds (35, 38, 39), weapon and moves of the stand-in (16, 17, 28, 51). Most carry no sender, and the receiver takes them as the first joiner's.
- **Next report:** `enemy_aim.players_3_4` (`to_p3`, `to_p4`, `switched`), `enemy_aim.no_grab` (`hooked`, `yes`, `errors`), `enemy_aim.strikes.grabs_given_back` (should stay near 0 for Em3000).

## 13.46 (v0.13 alpha 31), 22 Dec, by Claude A: lockpicked drawers and toolboxes, Jack beside a dead host

"Seen" = seen in two linked copies on one PC, not in a play session between two PCs.

- **Lockpicked drawers, closets and toolboxes (owner: "it's unlocked for the other players too").** The press was shared since 12.147, but with holes, all found on 13.45: the other player more than 12 m away for 20 s dropped it for good; "pressed here already" refused it when they had tried that lock before without a lockpick; another lock within 3 m opened less than 20 s before refused it (from the code only); button messages (kind 26) never go to players 3 and 4. Now a lock that is OPEN is told as a state, not as a press: `l|key|1|chapter` on the world message (reaches everyone), again every 30 s while another player is within 15 m of it (`X.open_lock_tick`). The receiver looks at its own lock, waits until its player is within 12 m and not in a move at that object, then sets the lock's machine (`X.on_lock_open`, `CFG.prop.apply_lock`). SEEN: a toolbox the joiner had tried first, picked by the host with the joiner far away, unlocked within 3 s of the joiner coming back 135 s later; the same box again on the final script (not tried first, about 35 s away); a closet with the joiner near. Nobody was moved, lid and contents the same in both. What is inside stays under the item rules. NOT TRIED: players 3 and 4, two locks close together, a pick by the joiner with the host far away.
- **Jack stands still beside a dead, spectating host.** Cause proven: the ghost body still pushed. The game keeps characters apart with the Press shapes of `via.physics.RequestSetCollider` (`app.Collision.CalculatePress`). The dead host's hidden body between him and the joiner, a wall behind him: his path was right, he was pushed back every frame. Its CharacterController or Colliders off: no change. Now `CFG.dw.press` switches off that one layer (`DisableLayerBits`, bit 32 = Press) while I am dead and puts it back when I am back. SEEN, body between: 4 of 12 tries never reached the joiner before, 0 of 24 with the layer off (12 of them on this build). Damage shapes and the rest stay. It is for every dead player, not only the host.
- **A normal death and return was run too:** joiner down, bled out, host saves: back next to the host, camera with the body.
- **Seen, not touched:** with a LIVING host, a Jack who has not noticed anybody (goal Wander) can push against a dining chair (sm0686) in the main hall for 8 s and more. He had been put there by a test jump; whether it happens by itself, or in the game alone, is not known.
- **For whoever tests with two copies:** switching the player's CharacterController off and on makes `MovementController.warp` snap back until the next load. It spoiled several "body between" runs here. Print where the body really is.
- **Next report:** button lines "this lock is open here: told to the other players" and "unlocked here too, another player picked it"; `locks_told`, `locks_heard`, `locks_set`; ghost `press_off` / `press_on`, `press_error`.

## 13.45 (v0.13 alpha 30), 22 Dec, by Claude A: Jack's freeze, Retry for both, the table, the lifts, three presses

- **How it was found.** Two linked copies of the real game on one PC, both driven by script. "Seen" below means seen there on this build, not in a normal play session between two PCs.
- **Host: Jack froze for good after grabbing the stand-in (open since 12.127).** `app.EnemyGrappleBase.endProcess` calls `endCastRay`, which wants a movement part of the grabbed one. The stand-in has none, it threw, `isGrapple` stayed true (6 minutes in the test). `A.body_end` leaves out that one step while `TargetObj` is one of our bodies. SEEN: three grabs on the stand-in ended by themselves (3.7, 2.1, 3.8 s) and he walked on. NOT TRIED: any other enemy. It is the base class of all their grabs, so Mia, Marguerite, the Molded and chainsaw Jack should follow. `health.enemy_aim.grab_study.body_end`.
- **Joiner: Jack's copy stood still while the host's walked.** Its MovementController and CharacterController were on again and put him back each frame. `enemy.hold_off` switches them off again whenever the copy is moved. SEEN: off again the next frame, and it caught two cases nobody had provoked. What switches them on is not known. `health.enemy_wake.held_off`.
- **Retry left the other player behind.** After an execution the joiner's game over screen never opened, so the host's Continue had nothing to press there. Now, 8 s after the other's Continue with no screen (`get_IsOpen`; the component is ALWAYS there, step -1), the game over is made here and Continue pressed (`cont_forced`). SEEN: the joiner loaded and stood up at the checkpoint about 20 s after the host's Continue. The normal way (joiner presses Retry on a real screen, host follows) still works too and does not use it. Why the screen stays away after an execution is not known.
- **The table Jack breaks** (sm9075) stayed whole and solid on the joiner: `MotionDestruct` was shared for windows only. SEEN broken in both 4 s apart. Other things of that type are still each game's own.
- **Lifts.** A shared press only counted, the lift stayed. Now `FsmExecute` runs too, for lift buttons only. SEEN: the ship's lift from the outside switch and from the panel, pressed by either player, same floor in both; the salt mine's lift down with both on it. FOUND ON THE WAY: a press applied during the ride stopped the joiner's lift halfway in the shaft, so a lift press waits until the cage stands still. Judged by its place, not by `IsMove`, which stays true for good at the bottom of the salt mine. The game hides the panel's buttons during a ride, so a player cannot cause that alone. Counters `lifts`, `lift_waits`.
- **Three presses that never went across**, each blocked by a name rule: the power cable cabinet on the ship (sm2434; its second fastener sm2435 was fine), the salt mine cottage radio (sm2422), the body in the ship's locker (sm1344). SEEN pressed in both games; the other player's camera, place and controls were left alone for all three.
- **NOT FIXED, new: Jack can stand still next to a host who is dead and spectating.** The host's invisible body is kept near the joiner and stays solid. When it was put a few metres away he walked on and killed the joiner at once. Switching off only its CharacterController was not enough (he went through once, and stood there again later), so its Colliders or something else count too. Not proven further.
- **Not touched:** the Molded's flinch at the joiner's hits, the boathouse Jack, the other breakables (the crawler's wall sm9051/sm9052 of 13.41 is one of them), the fake door sm2144/sm9324, the hall book sm1707.
- **Next report:** `body_end.skipped` and `by` (a name other than Em3000's grapple = it works for that enemy too); `held_off.last`; retry lines "no game over screen came up here"; button lines ", its machine started" and `lift_waits`.

## 13.44 (not released), 22 Dec, by Claude B: the Mia/Zoe choice softlock, the backyard TV, the D-series ingredients

- **The report (22 Dec 04:12; both STILL on 13.38 / alpha 26: none of 13.39-13.43 was in it; the owner was the JOINER; joiner clock = host + 3.0 s).** The boathouse Jack to the Mia/Zoe choice.
- **The softlock (the owner: "the host instantly got teleported to the inject scene and it supersped through the motions, then ... it dragged me over to the mia/zoe choice and the host didnt sync, then I am stuck unable to make a choice").** At the end both games had ChoiceMenu showing (menus.guis_watched) and an event running 130 s+. Two things went wrong before it, both proven: (1) the event-ends sync marked event 43faffd1, which is c03_5_MainFlow itself, over on the host for the joiner's sake (7951.7, 0.1 s before his Ethan was in c03e64_01: his c03e64_00 never played; again 8000.5); (2) the story sync played pieces by hand out of order: the host started c03e52_03 and the joiner's game played c03e52_00 by hand ("its sequence has not started here"), the host's c03e64_01 made the joiner play c03e64_00. Now an event whose id is a story flow's is never marked over (`flow_skipped`; fights still are), and c03e52 and c03e64 are LEVEL_ONLY (13.1's lesson for this flow). NOT PROVEN: that this frees the choice itself; no choice machine (1200_MiaChoice / 1200_ZoiChoice) was seen in either file.
- **Backyard TV (the owner: "the lucas tv before the boat house should play like the tv before the lucas section").** c03e43_00 is an interact event of sm1468_TV02A (Fsm_Event, pak 12883), not a story event, so only its flag came across. GS.RUN_ON has it like sm1763: TV_Pic -> newstate6D3CD45A for both, the other player brought over, its player parts on the stand-in (tv_states per rule in GS.tv_tick).
- **D-series ingredients (the owner: "if one player has the d series ingredients then it should act as if both players have").** "serummaterial" is a SHARE_WORDS word: one for both; the handover at Zoe was already done in both games.
- **NOT CHANGED:** the boathouse Jack freezing as he goes under (host 7913.8 "he goes under for his last stage" to the fall at 7922.4; the joiner's copy logged nothing in that window; the copy's clip there is not known: read enemy clips for Em8100 between those times in the next file); the joiner got SerumComplete twice (7754.5).
- **Next report:** event_ends "is a story flow here: not marked over"; story "only the level may start" for c03e52/c03e64; gimmick sync "watched Lucas's video on the backyard TV"; GS left_out for any *Choice machine.

## 13.43 (not released), 22 Dec, by Claude B: the trap room code scene plays for both, nobody moved

- **The owner, answering about the keypad: "kick the player out should not force them to the keypad".** c03e41_00, _01 and _02 (the trap room code) are "play" in CFG.story.SCENE_RULES: forced for both where each player stands, nobody moved (the 03:49 joiner file was moved to the host's place for _00). With 13.42's "pinkey" skip, nothing pulls the other player to the keypad any more. NOT VERIFIED: _00 has a pl0000 clip of typing the code; it plays where the other player stands.

## 13.42 (not released), 22 Dec, by Claude B: the burned arm and LOSER, the winding key, the trap room keypad, the stove and shower, held puzzle items, the car battery

- **The report (22 Dec 03:49, same session again, both still on 13.38 / alpha 26; the owner was the JOINER; joiner clock = host + 3.0 s).** The birthday tape (FF040, 5184-5930) and then Ethan's own birthday room (6200-6830).
- **Burned arm and no LOSER (the owner: "what the fuck is up with ethans hand claude why am I burned?", "theres no loser on ethans arm").** Proven: 13.11 painted MY arm's numbers on THEIR body ("their body's Injury_Rate = 1.00, as on my own arm", joiner 5643.5, host 5671.0), right only when the clown wrote on both arms. Now each game sends its own six arm numbers ("a|..." on the weapon-model message, kind 17; zeros too; on change and every 3 s while set) and puts the other's on their body (CFG.bday.heard / apply_theirs). Older builds reject "a|" (weapon_models rejected).
- **Winding key (the owner: "winding key in the happy birthday tape gets interacted with it makes the liquid pour but doesnt take the key out").** Proven: getCoilSpring runs the oil but does not hide the key (joiner 5287.8); on the retry both took it (host 6304.1, joiner 6306.0). The key is now removed as an item 5 s after its machine ran (items.machine_later).
- **Trap room keypad (the owner: "when someone enters a password for the lucas door it should kick the other player out too", "the code enter for ethans happy birthday should sync when entered").** Proven in part: the first code (host 4757.7) moved and played c03e41_00/_01/_02 on the joiner at the host's place (story.recent_events). The second (joiner 6158.5) was pressed for them on the host's keypad (sm2110_PinKey01A_InputNumber): its number panel ran on the stand-in, the host was locked until the stuck guard (6188.1), and he typed the code himself (6192.3). "pinkey" is a skipped button word now; the code goes across as c03_objective_CorrectPasscordSet. NOT KNOWN: whether the host's door opens from the flag alone, and what "kick out" means (asked).
- **Stove knob and shower (the owner: "the oven switch in the happy birthday tape doesnt switch on for both players", "the oven stove should sync for ethans section too", "the shower ... should sync").** Neither object is in either file. GS.RUN_ON has sm1790_StoveBurner01A_OnOff: newstateA0E40440 (waiting for the press) -> Burner_On (prefab FSM_Gimmick.fsm, pak 33029); "shower" is a button word (sm1807_Shower01A_OutWater; its own machine has only ShowerOn/Stop, so the handle's name is a guess). NOT VERIFIED.
- **Held puzzle items (the owner: "the straw doll ... doesnt show when the other player is lighting it", the winding key at the clown).** "strawdoll", "coilspring", "dollfinger" are held tools (W.TOOLS).
- **Car battery (the owner: "the car battery should be shared").** "battery" is a SHARE_WORDS word: one for both.
- **NOT TRIED:** the room on fire for the host when the cake bursts (FF040_Main_BurstCakeEvent came across at 5857.9; the fire's script is not known); the fat Molded's vomit on copies (Em4200 has only onSlipAcidStart/End in the dump; the vomit is the copy's own action, which copies never run); the clown's moves on the stand-in (the item uses were applied "played on the stand-in body: 2 player part(s)").
- **Next report:** birthday room "my arm's numbers told" / "as on their own arm"; item sync "its own machine runs here, the item goes in 5 s"; button_sync skipped "pinkey"; gimmick sync "turned the stove on"; button sync for "Shower"; weapon_models held StrawDoll; item ring Battery taken in the other world.

## 13.41 (not released), 22 Dec, by Claude B: syringes and keys on the stand-in, quick weapon switches, burner fuel for each player, Molded copies that never fell, moved buttons, cards and toys shared, the TV prompt

- **The report (22 Dec 03:10, same session as 13.40's, both on 13.38; the owner was the JOINER).** Plus two messages during the work: the TV prompt (screenshot) and burner fuel.
- **Steroids and stabiliser (the owner: "steroids arent visible on the other player while they are using it", "stabiliser doesnt show").** Proven: the host's `weapon_models.not_a_weapon_last` = sm1928_Depressant_Item (a Props/ model, not a Weapon/ one). "depressant", "steroid" and "key" are held tools now (W.TOOLS), the syringes win over a drawn gun like the healing bottle, and pl0000_Hands_Injection counts as healing in W.i_heal.
- **Shotgun gone on quick switches (the owner: "shotgun went invisible when the other player switches quickly").** Proven: the joiner's `churn_held` 8803 with 313 copies made: every switch destroyed the copy and made a new one, and after 12 in a minute nothing was made. A copy on the hand is now kept hidden (W.spare, up to SPARE_MAX 4) and shown again when that weapon comes back (`reused`, `spared`).
- **Burner fuel (the owner: "burner fuel keeps getting skipped in crates and in cupboards so it doesnt show for me, the host has to pickup and give it to me").** The host's fuel pickups removed the joiner's ("took BurnerBullet: removed it here" 1970.7, 2115.6, 2154.4, 2189.7). BurnerBullet is each player's own now (items.is_personal), the only ammo that is: twice the fuel overall in co-op.
- **Molded that never fall (the owner: "when the head is blown off for the molded they are stuck on 1hp before disappearing on 1hp", "the crawler molded ... did an idle animation and went invisible but I sill hear him and he has collision").** Proven: all 19 Molded copies killed on the joiner (14 Em4000, 5 Em4100) were "dead here but still standing" 6 s later. 0.5 s after the kill one whose EmXXXXStatus.get_IsDeadAction is false gets its action controller's requestDeadAction (Em4000: type 0) in the game's turn (CFG.molded.fall: `fell_own`, `fall_asked`, `fall_failed`); a copy hidden at 6 s also has its colliders off. NOT VERIFIED: whether requestDeadAction plays the fall on a copy.
- **Lucas's puzzle (the owner: "the puzzle up the stairs for lucas's room doesnt sync completion").** Proven in part: the joiner pressed sm2146_TrophyLightStand01A's button at 13.8,5.2,-0.4; both games knew it at 13.8,5.3,-1.1, so the host never matched the press (not_loaded 40). A press with no exact match takes the one button of the same name within MOVED_M 2 m ("the same button ... is taken (it moves)"). Whether that press completes the puzzle there is not known.
- **Cards and toys (the owner: "the cards are not shared", "the toy axe and model shotgun should be shared").** LucasCardKey/LucasCardKey2, ToyShotgun and DummyAxe are SHARE_WORDS: one for both. The card readers were already pressed for both.
- **TV prompt (the owner: "the interact button is still there").** While GS.tv_tick points the TV chair at the stand-in, the chair's app.InteractObjectBase components are off here; they go back on when it is over.
- **NOT TRIED / not changed:** the wall the crawler comes through did not break on the host (no wall in either file; sm9051/sm9052_BreakableWall in level 12387 have rigid-body files, so probably world sync kind "k"; nothing about them was logged); the snake key going into the lock (ItemReaction ran on the joiner: "the other player's key goes into the lock here too"; a key in the hand is now shown, the lock's own key model is not looked at).
- **Next report:** weapon_models `spared`/`reused`, held tools with "depressant"; items "personal" for BurnerBullet; molded_copies `fall_asked`/`fell_own`/`fall_failed` and dead_copies `colliders_off`; button_sync `moved_match`; item ring LucasCardKey/ToyShotgun/DummyAxe taken in the other world; gimmick sync "the TV chair".

## 13.40 (not released), 22 Dec, by Claude B: the host's phone softlock, dropped bullets, coins, drawers and spider cabinets, the shadow puzzle gap, windows, bug hits, black screens

- **The reports (22 Dec 02:36 and 02:46, one session; both on 13.38 / alpha 26, so 13.39 was not in them; the owner was the JOINER; the joiner's clock = the host's + 3.0 s).** Chapter 3's old house to the start of c03_4.
- **The host's softlock (the owner: "the phone was forced for the host past a certain point leaving him softlocked").** Proven in part: the second old house call was forced on the host by its area script (`100_sm0113_CallingPhone_GobackToCourtYardDoor_FFS`, 2706.4, his Ethan in sm0113 with no press), the joiner's press arrived during it (2718.8, "4 player part(s) pointed at it"), and he stayed locked after the call (the joiner had the flag at 2727.1); three Retries and two F4s each ended in the same forced call; he was free once the joiner answered while he was not in a call (2928.6). Now a press of the other player's is not applied while my Ethan is in a scripted move of the same object (`X.n.mine_in_use`, "my Ethan is using it right now"). Whether the later forced calls would have ended by themselves is not known (retried after 10 and 14 s; the 120 s scene-part guard was never reached).
- **Dropped bullets (the owner: "bullets that the host dropped for me were picked up by me but didnt disappear for him").** Proven: the pickups at 199.9 and 2131.9 came 0.1 and 0.3 s after "took ChemicalS/Herb: removed it here", whose 1 s `items.suppress_until` window swallowed them. A script drop older than 0.5 s, or after a removal an item more than 1.5 m from it, goes through now; nothing under the player.
- **Coins (the owner: "antique coins should be droppable for both").** A key item is never made for the ground (10.12 crash); a discarded Coin now goes into the other player's inventory (`give.coin_out`, GIVE_MSG with "|c": any distance, answered as kind c; a failure puts it back in mine).
- **Drawers and spider cabinets (the owner: "when opening one of the spider cabinets it doesnt sync", "when one person opens the draw with an item in it, it doesnt appear for the other").** Proven for the cabinets: `sm1668_InsectLocker01A_OpenClose` opened 6 times, never told; `held_not_told` 7 and 6: a change seen while the story flags said "not now" (an event, a menu) was dropped for good. A drawer or switch within `MINE_M` 3 m of my player keeps its old state and is told when the hold ends (`held_mine`). The drawer-with-item case is a guess (every drawer that was told did open on the other side). The spider jumping out is NOT synced.
- **The gap (the owner: "I was unable to go through the gap despite it being open").** The old house shadow puzzle: the host's machine went SelectSuccess_End > StateCheck_Open_PauseEnd; the joiner's was pushed to Open > StateCheck_Open, which never plays the wall's motion (pak entry 26023). A shadow puzzle with `Open_PauseEnd` is pushed there. Not seen in a game.
- **Boards (the owner: "the boards are still visible").** A guess that these are the boarded windows (`sm9202_BreakWindow01A_*`, "broken here too" by TestBreak): 4 s later a window still reading whole gets `setBreakCommon(true, false)`; the journal says which.
- **Flying bugs (the owner: "I cant do damage to the flying bugs").** Proven that no joiner hit on an Em5400 reached the host (every kill was "150 of health"); why is NOT proven (the flame's hits on a nest were sent). `enemy_hits.records.n.not_after_attack_Em5400` counts the dropped falls by kind now; the joiner's own flame keeps `my_attack_at` fresh (a safety).
- **Black screen (the owner: "when the stay away from evelyn makes the screen black, it should trigger it for both").** Not in either journal. A measurement only: "black screen: mine went black / is clear again (state, my scripted move, guard)" in the journal.
- **NOT TRIED / not changed:** the note's call (`700_..._200_OldHouse2F_FFS`, 13.19's RUN_ON rule) logged nothing in either game though both read the note; the joiner's forced call (1437.5) was not told, so the host never heard it. Bugs freezing mid-air (a copy waits up to the enemy sync's silence time before it is parked), insects resyncing late, nests that persist (every nest the host destroyed was destroyed on the joiner here), the spider animation.
- **Next report:** button sync "my Ethan is using it right now"; item ring `window` ("a dropped item, picked up in the window"); give "you discarded Coin ... goes into"; world_sync `held_mine` and the cabinet's "told"; item use "pushed to Open_PauseEnd"; world "window ... still whole 4 s after" / "broken 4 s later"; `not_after_attack_Em5400`; "black screen:" lines on both sides; gimmick sync for `700_sm0113_CallingPhone`.

## 13.39 (not released), 22 Dec, by Claude B: Continue for both, garage Jack after the car, chainsaw Jack and the joiner, Marguerite's blind spots, body bags, shared keys, repair kit, treasure photos, the jet's loop

- **The report (22 Dec 01:45; both on 13.36 / alpha 25, so 13.37 and 13.38 were not in it; the owner was the JOINER; the joiner's clock = the host's + 95.5 s).** Journals cover the joiner's 4503 to 8177: the end of the garage, Mia's tape (4676 to 5600), chapter 3 part 2 (5799 to 6765, chainsaw Jack), part 3 from 7037 (Marguerite's house).
- **Retry and restart (the owner: "the restart force just puts a game over screen ... retry and menu retries should force the game to retry for both").** Mia's tape: six catches 20 to 25 s apart; each time both games went game over and each player pressed Continue alone, so the reloads came apart. `CFG.retry` now presses Continue for the other player: my Continue (`app.GameOverScreen.changeStepRestart`, hooked) is told as "cont"; a "cont", the other player's Retry and the forced game over each make `cont_tick` wait (up to `CONT_WAIT_S` 25 s) for my game over screen in step Main (0) or Ch9Main (7) for `CONT_OPEN_S`, then ask its `_Step` helper `changeStepNextUpdate(1)` (Restart, as a click). NOT TRIED in a game.
- **Garage Jack after the car (the owner: "jack splits off between the 2 games when he steps out of the car", "jack didnt hit his head in the car", "head disappears but he didnt fall over", the ladder).** Proven in the joiner's file: the joiner's car stayed in EnemyGetInto for the whole ride (`motion_follow` only ran in the runner phase), Jack was on his own AI for 13 s after getting out, and the end flags (`c03_1_PLGettingUp_AfterCarExploded`, `c03_1_StartJackSuicide`, `c03_1_JackDefectHead`) never arrived: `FG.garage_hold` held every `c03_1_` flag while `S.local_r` was at Final, after the fight. Now: the crash clips (`Car_Trafficaccident_front/back/end`, `em3000_Car_broke_Idling`) are in `S.MOTION_APPLY`, the car's motion follows as a bystander too (max 80), the crash sets the runner's car motion first, Jack follows the runner's Jack 2 s after `c03_1_JackGetOutOfCar` (`S.OUT_FOLLOW_S`), and `garage_hold` lets the flags through once the claim ended or `S.fight_done`. That the ladder came from the held flags is a guess. Jack's axe in his hand: both files have the Shovel drawn the whole fight; not changed.
- **Chainsaw Jack and the joiner (the owner: "he just doesnt recognise that I am in front of him and doesnt attack, hes fine when he gets the scissors").** Host's file: from 6436.5 he went for the joiner with the axe and nothing came for 97 s; with the scissors (6551.7 on) he fought. Besides the goal's `isTargetPlayer` (13.22), `app.Em8000.Evaluator.IsTargetPlayer.condition` reads the target's tag (re7.exe: `get_Tag` only) and was never answered: it says yes for the stand-in now (optional hook: its failure does not switch the chase off). A guess that the axe's attacks ask it.
- **Marguerite in Mia's tape (the owner: "marge spots me ... in the ring around the rosie of boxes by the hatch").** The joiner was caught crouching at -23.0, 95.5, 0.5 m from her `VisionThroughZone`; the joiner's copy has no AI, so `IsTargetVisionThrough` (zone AND her think state FF/FFLast) said no there. A crouching joiner inside the zone (`findPlayerExist`) counts as hidden now (`marguerite.zone_only`). The host's sight ray still ignores the boxes (not changed).
- **Marguerite's bugs (the owner: "marge isnt spawning bugs when angered").** The host's file: the joiner shot her 11 times (8017 to 8046), none of her own bugs came. Only a measurement: her summons (`app.Em3100SpawnManager.spawnEm`, four overloads) are counted, "she called for her bugs and none came" is noted (`marguerite.summons`).
- **Body bags (the owner: "body kick doesnt sync for the bodies in the basement", and the screenshot "pulls": both are sm1684_Corpsebag).** Neither file has a "swung here: told". re7.exe: the kick's push is the six-value `ChainHelper.setChainImpulseForce` (141fa6180), called from the bag's `lateUpdate`; 13.3 watched only the wrapper a shot goes through. The six-value one is watched too (`B.saw6`), one push per bag per `GAP_S`.
- **Keys (the owner: "the bolt moves but the key going in ... doesnt happen").** The host's EntranceHallKey set the door's ItemReaction on the joiner (same states), but the key machine ("Gimmick", 13.12) was only started for unshared keys. A shared key's use starts it too (`I.key_show`).
- **Phone (the owner: "it doesnt interact if the other person is too far").** The joiner's file at the main hall phone: "the game did not play it on the stand-in within 6 s": their phone was not ringing. 13.38 shares the ring (`_sm0113_PhoneRinging_`), not in this run; nothing new.
- **Items.** RepairKit (the host picked up the smashed box's copy after the joiner took theirs) and the treasure photos (`TreasureMap`) are one for both now (`SHARE_NAMES`, `SHARE_WORDS`).
- **Flamethrower (the owner: "host hears flamethrower infinitely").** No line in the file; from the code: the jet's loop was left on when its objects were remade after a load, when my folder could not be read, and when `S.part_for` dropped the old sound object. `S.jet_hush` stops it on the object it was started on, on every path. A guess.
- **NOT TRIED:** all of it, in a game. Marguerite "always goes for me" in her house: the host's lines show seen at 4.1 m standing, and after the joiner's shots; not changed.
- **Next report:** `retry_together` (`hooked_continue`, `cont_told`, `cont_pressed`, "pressed Continue on my game over", "Continue was not pressed for me"); `marguerite` `zone_only` and `summons`; garage "the crash: my car's animation set to", "Jack is out of my car", and the `c03_1_` end flags arriving on the joiner; `body_bags` "was kicked here: told" / "swings here too"; item use "the other player's key goes into the lock here too" at a shared key; `flames` `jet_hushed`.

## 13.38 (not released), 22 Dec, by Claude B: jail door, inventory and cutscenes, Jack's start, Andre's body, the cutters, axe legs, Mia's voice, phone rings, the cut hand, stale gun, both-in-a-cutscene, the kitchen fridge, Mia's saw

- **The report (22 Dec 00:31; both on 13.36 / alpha 25, so 13.37 was not in it; the owner was the JOINER; the joiner's clock = the host's + 95.5 s).** The owner's list: the ladder fall scene, the beam, Andre's body, invisible bolt cutters, the jail door slammed shut, Mia's "leave me alone" not heard by both, the inventory blocking a forced cutscene, phone rings joiner first, axe legs, the cutters on the fuse cupboard looked like the axe, the cut hand, Mia's chainsaw out of place, the stand-in holding an old gun, Jack not spawning, Clancy's legs, the fridge.
- **DESIGN CHANGE: an open inventory no longer locks the other player's interactions** (`CFG.mlock.INV_FREE = true`; false puts the old lock back). The owner: "when a cutscene is waiting to force it should close that persons inventory and force the cutscene": `CFG.story.close_inventory_for` calls `app.MenuManager.forceCloseInventoryMenu` (up to `INV_CLOSE_TRIES` 3) and the force waits for it.
- **Proven and changed.**
  - Jail door (basement, after the chain is cut): the friend's "unlocked" came before this game's own lock sequence, which then locked it for good. `CFG.door.ITEM_WAIT_S, ITEM_M = 12, 3.5`: a door within 3.5 m of a shared item use (`item_coming`, from the item-use sync) is held until this game's own sequence has unlocked it, or 12 s (`item_hold` / `item_release`).
  - Jack's start (`Jack_Start_StayCornerOfPassage`): the told Move -> StateEnd skipped ActiveOn, so the joiner's Jack never came (the health bar flashed). `GS.VIA` now goes through ActiveOn. `GS.END_GRACE_S` 1.5: a told end waits a moment after the work state.
  - Andre's body (and every "trigger template" of the same shape): the told CheckState -> StateEnd skipped AdvancedEnd. Now AdvancedEnd when the other player is within `GS.TRIG_NEAR_M` (8 m), else it stays in CheckState.
  - Bolt cutters invisible: the cut gimmick (`sm0316_CutChain01A`) holds its own cutter model, not under the player, so nothing was sent. While my move list is sm0316 (jail chain AND the fuse cupboard `sm0250_ChainLocker01A_DrawerChainLock`, where the host's evidence showed the axe), `W.scan_local` sends `wp1100_ChainCutter` (`W.CUTTER_MESH` / `CUTTER_MDF`, files checked in the pak).
  - Axe / knife carried: the legs used the weapon set only during a swing or with a gun. `CFG.gmot.MELEE_SETS` {10, 30}: idle / walk / run / crouch play in that set (bare hands when the clip is not in it).
  - Mia's "leave me alone" (`200_InteractAutoSendFsm_Mes10`, a walk-in trigger by the jail door): each game ran it by itself. It is in `X.AUTO_NAMES` and `X.ALLOW_NAMES` now (shared like the crows).
  - Phone (chapter 3, `Fsm_sm0113_PhoneRinging`: PhoneTimingCheck -> AdvancedEnd -> StateEnd on its own area trigger): the ring started per game. `GS.TRIGGERS` has `_sm0113_PhoneRinging_` and `GS.VIA` takes it to AdvancedEnd. The corridor call rang about together in this run; the answers were already shared.
  - Stale gun: after a load both rebuilt the stand-in's weapon from the word heard before it (host 2805.7, joiner 2900.8: the handgun). A load clears `W.got` now (`W.n.load_cleared`).
  - Ladder fall (c01e00_01): each game plays it with its own Ethan and the stand-in stood upright in it. New pose bit 15 `POSE_SCENE` ("my game is playing a cutscene", `CFG.guard.cutscene`; the launcher passes all 16 bits); `remote_hidden` hides the stand-in while both are in one ("you are both in a cutscene").
  - Kitchen fridge, chapter 3 (`sm0097_Refrigerator01A_HorrorEvent`): its machine (`Fsm_HorrorEvent`) plays only the fridge, no player part (retarget 0), and no scripted move or small action came from the presser. `X.reach`: a press applied with no player part, within `X.REACH_M` (3 m) of the stand-in, plays pl0000_Hands_TouchDoor_Start then _End (0/9010, 0/9012, layer 4, mask 110) on it. A guess at the look.
  - Mia's saw at her death: the stop looked for `app.WeaponChainSaw` (the PLAYER's saw); hers is `app.WpChainSaw` (Prefab/Weapon/ChainSaw.pfb: own Motion wp0060.motlist / motfsm, `IsEngineOn`, `setSawRotationOnOff`, `setPauseMotion`). It also fired 9 s BEFORE the attic fight (the host's list still had the dead Em2000 of the earlier fight). Now: only once `Tips_ChainsawMia` was seen this fight; engine and blade off and motion paused, its updates stopped one tick later, and updates back on if she is alive again.
  - Mia's saw in the fight: the host's was drawn with no parent ("ChainSaw+,ScrewDriver-@,GlassPiece-", key "-", nothing sent), so the joiner's copy kept the wood piece / screwdriver drawn. A drawn chainsaw counts now, sent as `ChainSaw~` (shown, not equipped).
  - Teleport lines say what moved the player (`teleport (<via>): ...`): the joiner's 1491.7 move is probably F4.
  - Two old comments and one old handoff line named a tester's account: now "<a player>" / "<the other player>".
- **The cut hand (unproven which call works).** The host's hand was cut after c01e05_02 (LArmDM stance from 2566.9); the joiner's Ethan kept both hands. `CFG.armcut`, message kind 63 (in `ROUTES.live`): each side sends `c|1|<mask>` / `c|0` (`get_isLArmCut` or `PlayerMeshController.IsLArmCut`, LArmMesh parts); the stand-in's left hand (`pl0010` kid) gets their parts mask; within 90 s and 30 m of their cut, at a quiet moment, my game runs `PlayerOrder.notifyLArmCut` then `notifyLArmCutChapter` inside doUpdate. Debug: `cut_hand`.
- **Measurements only (13.38).** `ewpn.saw_samples`: Mia's saw every 2 s in the fight (in her frame, parent, distance to her R_Wep, its own clip, engine). `scripted_moves.hip` + journal "their move X: the body's hip went up to N m": a beam or ladder clip that moves the stand-in off its spot shows well over 0.2 m. `game motion: my player is pl3000 now: its Motion has bank asset ... joint map ...`: Clancy's own banks in a tape (the stand-in is moved by Ethan's clips all session: one source line, pl0000).
- **Not done.** The beam (one clip, `pl0000_Interact_LowArea_CP1`, from `LowCeilingArea_PL.motfsm`: root -> InteractStart -> End): wait for the hip numbers. Mia's saw position on the joiner: wait for the saw samples (host: no parent; joiner: in her hand). Clancy's legs: wait for the bank line. Swing, rope crawl, Pete: as in 13.37. The fridge's real hand motion (if any) is unknown.
- **Checks:** `lua_defaults.py` all ok, `find_lost_locals.py` no lost locals. Nothing run in the game.
- **Next report:** doors "its own lock sequence is running here" / "this game's own lock sequence unlocked it" at the jail door; story "closed my inventory: the other player's cutscene ... was waiting"; gimmick "mine is put in AdvancedEnd" / "stays in CheckState" (Andre), Jack's ActiveOn; `wmesh` counts `cutters_sent`; `game_motion` counts `melee_legs`; button sync Mes10 shared; PhoneRinging steps; `cut_hand`; `load_cleared`; remote_hidden "you are both in a cutscene" in the fall; `button_sync` reach count (`X.REACH.n`); "her chainsaw's engine switched off (ok)" only after the fight; the three measurements above.

## 13.37 (not released), 22 Dec, by Claude B: the tape's camcorder screen is not a menu, the tape "no" blocks a late load, the cutscene message carries its chapter, the gate, the fly swat, prop send rate

- **The report (21 Dec 23:52, both on 13.36 / alpha 25; the joiner's clock = the host's + 95.5 s, from c01f01_00 started on both).** The owner's list: gate shake works once, flies' swat not seen, rope crawl jumps, porch swing not pushed, fridge, props not updating often enough, tape question placement and the "no" not blocking, Clancy's side steps / legs / interactions, the tape's positional scenes and the pipe scene with Andre not shared, Pete and Andre out of place for the joiner.
- **Proven and changed.**
  - `VideoCameraUI` (the tape's REC frame, up for the whole tape) was in `CFG.menu.KNOWN`, so on the joiner "a game menu is open" from the tape's start: `story: not playing c01f04_01 here: a game menu is open (MenuHolder_Chapter/VideoCameraUI)`, the load check, teleports; `world_sync.held_rounds` "tell: a game menu is open" 1507 and "set" 230 (the tape's fridge `...OpenCloseFF`, told at 1260, still waiting 115 s later); button sync and story flags held too. Taken out of KNOWN and put in SKIP. 12.106 had freed it for the interaction lock only. The tape is found by its chapter (`CFG.tapejoin`), not by this screen.
  - The tape "no" came before the game's load call (deck 945.6, question 948.9, no 950.9, load after): `install_hold` only caught a load while the question was unanswered (`hold.seen_tape_calls` 1 = only the second try). A load of the offered tape after a no / late / off / busy / failed is now skipped too (`hold.blocked_after_no`) and finished in `update` like a held load that was turned down (deck shut for both, `T.deny` dropped).
  - The cutscene message now ends with `|h<chapter>` (between `|w` and `|c`, so older scripts read it as before); `follow` checks the chapter the message came with first. The host who said no was "moved 2 m" to the joiner's tape scene because the joiner's chapter as the host knew it was still the old one.
  - The iron gate at the start (`sm0193_IronGate01A`, a button): count compare ("already") and the 12.95 "I pressed it myself within 30 s" rule dropped later shakes. `X.REPEAT_NAMES`: every fresh press (heard within 6 s) is played.
  - The fly swat `pl0000_Hands_Swept-Bug` is 0/850 on layer 1, under `ACT_MIN` (1000): `CFG.mbank.ACT_EXTRA` sends it as a small action.
  - Props: `SEND_GAP_S` 0.25 -> 0.12, `SENDS_PER_S` 8 -> 16, `FOLLOW_S` 0.25 -> 0.15.
  - The tape question and its toast are drawn at the top centre (`CFG.tapejoin.mid_text`).
- **Not done (with what was found).**
  - Porch swing: `sm2007_Porchswing02B` hangs on chains (`.chain`, a ragdoll copy in another scene); not a loose prop for `CFG.phys`, and it is in neither file. New work.
  - Rope crawl (`Animation/SetModel/sm9104`): the stand-in is stood on the other player's object (12.84); how that object moves during the crawl needs numbers from a run.
  - Pete (Em9200): host told DoorBreakWalk / KitchenWalk / CorridorWalk; the joiner set the first, counted the other two "already" (its own Pete was in them), and its own Pete started TableWalk by itself at 1281.6. Each game's level moves its own Pete, as Mia's did before 12.122. The story flags were held in the tape too (above), so look again with 13.37 before changing it.
  - Clancy's side steps, legs and interaction clips in the tape: not looked at.
  - The main game's kitchen fridge (`sm0329_Refrigerator01A_OpenClose`) WAS opened on the joiner ("opened here too, played on the stand-in body", 755.9); ask which fridge did not open.
- **Checks:** `lua_defaults.py` all ok, `find_lost_locals.py` no lost locals. Nothing run in the game.
- **Next report:** `menus.because_of` must not be VideoCameraUI; in a tape, `story` lines "played ... here" for c01f04_00 / c01f04_01; `world_sync.held_rounds` without "a game menu is open" in a tape; `tape_join.hold.blocked_after_no` after a quick no; `button_sync.counts.repeat_played` at the gate; the joiner's `motion_banks.small_actions` with 0/850; `npc_walk` in the tape.

## 13.36 (not released), 21 Dec, by Claude B: the VR add-on (its own file, the launcher's VR box), VR melee in co-op, the VR revive

- **What was found (read in `reframework/autorun/re8_vr.lua`, the only REFramework VR script that runs in RE7; nothing run with a headset).** A VR swing (right controller at 2.2 m/s or 20 rad/s) calls `app.Collision.HitController.addManualRequest(UInt32)` on the held weapon's hit controller every frame while the swing lasts, once per request set, and plays no clip. Our swing signals were the clip (`MeleeAttack` / `Pose_Attack` -> `HIT.melee_swing`) and `app.Weapon.IsAttacking` (the "w|" sound): neither fires in VR, and the joiner's health-drop damage path drops hits with no swing of mine in the last 1.5 s (`HIT.R.ATTACK_WIN_S`). `re8vr` is a global REFramework makes; the VR script keeps the held weapon in `re8vr.weapon` and the player's Transform in `re8vr.transform`. The arms are posed in REFramework's C++ (`re8vr:update_hand_ik()` just before PrepareRendering), so `L_Hand` / `R_Hand` read after PrepareRendering are the controllers. The testers' 20 Dec files give a real swing: `pl0000_MeleeAttackL` = bank 0 / motion 2400, weapon set 100, on layer 1 mask 120 and layer 2 mask 110, blend 0.
- **The owner's design:** VR in a separate file like Ethan's friend, installed and removed by the launcher's VR box, updated with the launcher; revive by holding grip over the downed player for 3 s, or holding hands when both are in VR; name tags stay on the stand-in, so the overlay may be fine.
- **Changed.** `addons/vr.lua` (new, `-- re7mp-addon: vr`): the swing hook (put in the first time a headset is on; counts only the held weapon's hit controller; a 0.3 s quiet gap ends a swing; `HIT.melee_swing` at once in the hook, then `CFG.snd.vr_swing` and the "act" / "actb" swing on the stand-in, the bank scan first, the numbers above as fallback, ended after the clip); the revive (`pstat.revive_other(3, "vr_grip")` while a grip holds the hand within 0.8 m across and -2.1..+0.5 m of the downed player's camera; `(1, "vr_hands")` while my gripping hand is within 0.3 m of a downed VR player's gripping hand; letting go cancels; a hand read more than 1.6 m from the head is not believed and the head is used instead; haptic ticks); a downed VR player sends its hands 8 a second (kind 62, route live) and a VR player close by sees two marks; a `vr_addon` debug section; switches itself off after 20 errors. `lua/re7mp.lua`: `S.vr_swing`, `pstat.revive_other(hold_s, how)` (F8 passes nothing, unchanged), `revive_tick` / `revive_finish` use the revive's own time and call `CFG.vr.on_revive_done`, `CFG.load_vr()`, `net_on` in `CFG.api`, 62 in `CFG.mp.ROUTES.live`. Launcher: resource 106, `ModFiles::vr_lua` / `vr_wanted`, `install_vr` / `remove_vr` / `vr_up_to_date`, `check_mod_files` and `install_mod` refresh it when it is there and put it in while the box is ticked; the box (`on_vr_box`) installs and shows what it does, unticking removes; the strip reads "Extras:" and "Adds the VR add-on (untested)". README and ROADMAP updated.
- **Not done / not tried:** nothing run with a headset or in the game. Unknown: whether `draw.filled_circle` marks line up in the headset; whether a joiner's VR blow now reaches the host (the hit-record path may have caught it before); End of Zoe's melee (`app.CH9WeaponMelee`, `re8vr.hit_controller`) is not counted; F8's other jobs, ping and pull have no controller way yet; two downed VR players' hands overwrite each other on kind 62 (fine for one); the other player's real hands and arms (V2) are not built.
- **Checks:** `tools/lua_1336.py` (36 checks, all good: hook only with a headset, one swing per burst, other hit controllers ignored, sound, both swing layers, the bank scan first, own clip left alone, grip 3 s, let go, hand off them, the head fallback, hands heard, marks, holding hands 1 s, grip becoming hands, broken messages, a downed player's hands sent 8 a second, buzz, report, headset off, switching off after errors, `S.vr_swing`, F8 still 3 s, a VR revive's own 1 s); lua_defaults; find_lost_locals; the launcher and tests build with Visual Studio 18; `RE7MP_ONLY_INSTALLER=1 re7mp_tests` passed (it now also runs `test_probe_install` and `test_future_ui`).
- **What to read in the next reports (health.vr_addon):** `headset_now`, `hooked`, `weapon_hit_controller_known`; counts `swings` / `calls` (calls far above swings = REFramework asks many times per swing, as expected), `sounds`, `clips`, `clip_by_name` / `clip_fallback`; `grip_starts`, `hands_starts`, `let_go`, `finished`; `bad_hands` and `head_used` above 0 = the hand joints are not where the controllers are (then the joint read needs another place or name); `hands_now` (hands vs head). On the joiner, `enemy_hits` `not_after_attack` should stop rising while swinging in VR.

## 13.35 (not released), 21 Dec, by Claude B: prop moves that hold (the receiver holds the other player's prop, the game's own way)

- **What the 76 reports of 20 Dec (13.14) show.** 57 different checked moves (health.prop_sync events): none failed to land (0 were back where they started), 12 stayed, 6 were under 0.3 m (counted as "moved" though nothing moved), and 39 were moved afterwards by the receiving game's own physics: fell up to 1.3 m (a free fall in the 0.5 s), rose about 0.5 m (every plastic case), once flew 4.6 m. All samples are tyres and plastic cases at one spot (x 34-36, y -0.7, z 0). The 0.5 s check also judged moves against a target that a newer message had already replaced. Six "stuck" in a row switched the writing off: 43 of 76 sessions. Likely causes (not proven): put down with no speed while the sender's prop was still flying; body 0 put on the object's pivot (a case rising 0.5 m looks like one put half into the floor); put into another prop.
- **The engine (dump + re7.exe, tools/dumpq.py and callq.py).** `RigidBodyController.disable()/enable()` only write one byte of its RigidBody (0x44, most likely Enabled) and were called in the same frame, so they did nothing; `HavokController`'s are empty. The game's breakables hold and free bodies with `RigidBodySet` LockStates (`via.dynamics.RigidBodyState` 0 Disable, 2 KeyFramed, 3 Dynamic, 5 Invalid = no lock): `RigidBodyDestruct.doStart / setBreak` write 0, 2, 3, 5; `resetLockStates` writes 5 to every body.
- **Changed (all in the CFG.phys block, comment "13.35, 21 Dec) WHAT WENT WRONG").** Receiver: on the first place heard the prop's bodies are locked KeyFramed (`P.lock`; old lock saved), each place heard is glided to in 0.25 s (`P.follow_to`, `P.follow_tick`), each body at its own offset from the pivot read from the game (`P.body_offsets`); 0.9 s after the last place it is put there with no speed and the old lock goes back (`P.settle`, inside 12.19's disable/enable). 1 s later (`P.check_moves`): within 0.3 m = stayed; else held and put back for 0.6 s, up to twice, unless I stand at it or push it (drifted). Not locked: no lock states, or a body the game switched off (lock 0); then it is put in place every update until let go. Everything held is let go when the other player leaves or the sync goes off. Writing stops only after 6 write errors in a row (the "6 stuck" stop is gone). Sender: once mine, every 5 cm is sent (was 15 cm), and the resting place (or a turn of about 4 degrees or more) once more after 0.4 s still. Message format unchanged.
- **Not done:** nothing run in the game; the lock is the game's mechanism but never used here on a loose prop. Not tried: `RigidBodySet.setStates`, `set_OverwritePosture`, `resetTransformQuery`. The stale `lua_smoke_1219.lua` still checks the 12.19 order (it stops in its sound part before the props anyway).
- **Checks:** `tools/lua_1335.py` (27 checks, all good: hold, glide, offsets with one and two bodies, let go, put back, fallbacks, the other player leaving, sender every 5 cm and the resting place and turn), lua_defaults, find_lost_locals.
- **What to read in the next reports (health.prop_sync):** counts held / not_held / no_offsets / lock_errors / lock_lost (lock_lost above 0 = the hold does not survive a placement: then try setStates); settled / stayed / replaced / drifted (stayed should be most); rest_sent on the sender. Events: "body 0 sits x y z from the object's pivot" (a big y for the plastic case would confirm the pivot cause), "let go at ... stayed / put back / left there". Players: a prop the other player pushes should glide in your game and stay where theirs stopped.

## 13.34 (not released), 21 Dec, by Claude B: deaths and revives with 3 or 4 players, F7 gone, what the prop sync does

- **The owner's rules (21 Dec):** a dead player 3 or 4 is handled as player 2; everyone revives everyone; F7 give is removed (discarding and the item box are the ways to share); a pull brings the others to the host. Built in the CFG.mp block right before THE BLEED-OUT, only in a lobby of 3 or 4 (`CFG.mp.lobby4()`: someone in the peers file and in the team file). Two players: unchanged.
- **Deaths.** Counted over the team file: a lethal hit is held while anyone else is up (`H.clamp_active`); bleeding out = spectating while anyone else is up, else game over for all (`pstat.bleed_out`); everyone dead for 3 s = game over for all (CFG.dw). Deaths (kind 4) now say who sent them, "|h" or "|j" (`CFG.mp.death_text`): 13.22's wipe by the host's death goes by the sender, so one joiner's game over does not wipe another joiner who is up.
- **Revives.** heal, use, revive, reviving and saved go on the new kind 61 instead of 7 in a lobby of 3 or 4 (players 3 and 4 never get the host's kind 7). The kind-61 handler finds the sender by place (`CFG.mp.name_near`), hands the event to the kind-7 handler under that name (`CFG.mp.who_override`), keeps a player 3 or 4's event off `pstat.remote`, and drops a revive meant for a downed player nearer the helper (the F8 revive counts up to 12.5 m: with two players it was always the right one). F8 picks the nearest downed teammate from the team file (`CFG.mp.downed_near`), the host included for players 3 and 4. "reviving" now carries its seconds: 13.31's echo guard passed the same text to a player 3 or 4 only once per 2 s, and the 2.5 s pause ran out between.
- **Shown.** A dead player 3 or 4 is not drawn (figure and tag). "X is down / died / is back up" comes from the team file (`CFG.mp.announce`); for the other player only when their kind 7 does not reach me (`CFG.mp.hears_partner`, the health tick's new `h_at`).
- **Routes.** New launcher route `live` (src/bridge.hpp, src/engine.cpp): passed on like fwd, never kept for a late player 3 or 4. In it: 4, 50, 61, 6 and 29. 34 (the pull) is in `all`.
- **F7 removed:** the key, its hint, the panel's Give list. The inventory note says to discard or use the item box. A gift (GIVE_MSG) is still received.
- **Prop sync, from the 76 reports of 20 Dec (13.14).** It runs in every report with no errors: 36,000 moves sent, 14,000 applied. The 0.5 s check: only 1 or 2 of the first 9 or 10 moves stayed in 54 reports, and writing switched itself off ("moves did not stay") in 43 (sm1253_PlasticCase stayed 1 time in 28, sm1196_Tire 11 in 26; a move under 0.3 m counts as stayed even when nothing moved). HandgunCartridge (the spent case a gun throws out) was the only name the other game never had: now never sent. Kind 29 moved from fwd to live: up to 8 a second, it filled the 200 changes kept for a late player 3 or 4 and pushed the doors and items out. NOT changed: the move method itself (the owner decides: off by default, or look for a method that holds).
- **Ladder (13.33's open line):** sm2331_Ladderr03A only unlocks after c03e03_00, the scene that starts when someone looks at Jack on the floor (the game's own step-1000 piece `1000_ActiveOn_DownLadder_ActiveOff_UpperLadder`). No sync needed.
- **Not done:** the F2 stuck vote is still between the host and the first joiner; enemies cannot pick players 3 or 4 (spec problem 4); two downed players at nearly the same distance from a helper (within 0.5 m) both get up.
- **Checks:** compiles, no lost locals; `tools/lua_1334.py` (new, 30 checks); every other script test passes (`lua_1316.py` and `lua_marg_tape.py` got a two-player `CFG.mp` stub; `lua_marg_pit.py`'s 2 failures were there before); `RE7MP_ONLY_LOBBY` passed; the exe builds. Private simulator: relay_live 12/12 (new), relay_late 10/10, quick 89/90 (two_drop is timing: 3 of 3 alone). Not run in the game.
- **Read in the next report:** health `prop_sync`. With 3 or 4 players: the "X is down" chat lines, whether a dead player's figure is hidden, `revive_stats`.

## 13.33 (not released), 21 Dec, by Claude B: the rest of the garage reports (20 Dec, 13.14)

- **Shutter button slow to force (3 reports, all 8 to 11 s after a Retry).** The press waited out FG.not_now's "a load just ended" (12 s); the story sync played c03e02_10 away from the switch meanwhile and the press came 7 to 9 s after the other player's. In `X.apply_pending` the shutter switch alone goes through that one hold (loading, menus, cutscenes still hold it). The press is still only seen when the presser's push ENDS (its count rises then): sending it at the start needs a signal not yet read.
- **Cop scene pulled instead of teleported.** c03e02_00 came 7 s after the shutter scene's move; "15 s between moves" refused it and the game pulled the host 2.5 m. `SCENE_RULES.c03e02_00 = "move"` (as c03e02_10).
- **Tape (not changed).** After a Retry the joiner's own checkpoint is before the taped door (sm2139), so its game plays the cut itself; the host's is past it. Changing it would mean moving the joiner after a shared Retry: the owner left it.
- **Ladder (not found).** No ladder line in either file; `em5600_B1Ladder_Set` (InteractAutoSendFsm, "each game's own") is listed. Needs a report taken AT the ladder.
- Almost every report of the session came after a Retry of the garage fight (story 900 -> 800, a dozen times): 13.32's car claim, the button hold and the tape are all Retry-only.
- Checks: compiles, no lost locals. Not run in the game.

## 13.32 (not released), 21 Dec, by Claude B: the garage fight, from 38 report pairs of two outside testers (13.14, 20 Dec)

Groups: Jack out of step (~20: "two separate Jack AI", "frozen", "walks into me without attacking", "invisible shovel"), the car (~12: "two different cars", "Jack driving unsynced", "still moving when Jack crashed for the other player"), the shutter button slow to force (4), tape forced when already open (1), ladder for the joiner (1), cop scene pulls instead of teleporting (1).
- **The car (cause proven in every host file).** The host claimed the car ONCE per launch (257.4, 175.5, 215.4 s), never in a later fight: 12.129's `fight_done` was cleared only by a load seen while watching alone (`S.watch`); connected, a Retry's load gives "loading" in `S.gate_why` and never cleared it. The joiner stayed outside with its own Jack driving its own car (203056: host's car crashed at 2752, the joiner's drove on until 2814). Any load clears it now (`CFG.carsync` update, journal line "a load: the next fight may be claimed again").
- **Jack on foot (cause proven in the joiner files).** 12.126 hands the host's Common grab to the joiner's own Jack for 8 s; across the files he began a grab of his own 2 times in 31 (both at once), the other 29 he ran his own AI beside the host's for 8 s. Now with no grab after `CFG.eanim.LOCAL_GRAB_START_S` (1.2 s) he follows the host's again, and that grab is not handed over again for `LOCAL_GRAB_AGAIN_S` (10 s).
- My first read (events giving the joiner's Jack its AI) was wrong: the releases there were the real get-in scene c03e02_00 and loads, as designed.
- NOT done: the shutter button, tape, ladder, cop scene (need the owner's view on forcing); "no animation layer on my copy yet" on Jack (202029, 40 tries) unexplained.
- Checks: compiles, no lost locals. Not run in the game. Read next: `garage_car.counts.claims` should rise with each fight; "started no grab" lines followed within 1.2 s by "follows the host's again".

## 13.31 (not released), 21 Dec, by Claude B: fixes to the 13.30 relay from a code review

- **Echoes:** the host's script may send again a change it was just told; each player 3/4 now skips a message identical to the LATEST one of the same kind sent to them within 2 s (`extra_recent`). Open, close, open still all go out.
- **Late joiners:** the host keeps the last 200 shared-world (`fwd`) changes (`world_log`: its own, the first joiner's and players 3/4's) and plays them again, in order, to a player 3/4 when they arrive (as the scripts replay their lists when the first joiner arrives).
- **Link down:** a player 3/4 queue now waits while nothing was heard from them for 6 s (`extra_heard`), as the first joiner's does; 180 s hard limit.
- **Limit:** messages passed on to the first joiner respect `kMaxPendingMessages`.
- Kind 60 (the host's "new game") is in the route list since 13.30, so players 3 and 4 should now be drawn in from the title screen like the first joiner: NOT checked.
- Tests: simulator `relay_late` (10 checks) and the quick set 78/78, `RE7MP_ONLY_LOBBY`. Not run in the game. Script: only the build number.

## 13.30 (not released), 21 Dec, by Claude B: 4-player step 4a, the script's messages reach players 3 and 4

- **Why:** until now players 3 and 4 got none of the script's messages and the host dropped theirs: they could not hurt enemies, shared no doors, items or story. A read-only sweep of all 59 `net_on` kinds (who sends, what the receiver does, what breaks with 3+ players) sorted them; the list is `CFG.mp.ROUTES` above `flush_messages`, with what was left out and why.
- **Script:** `CFG.mp.ROUTES` (all / fwd / up) goes out with every message file (`routes` in re7mp_msg_out.json). Nothing else changes in the script.
- **Exe (only with players 3 or 4 in, on the host):** the host's own messages of an `all` or `fwd` kind also go to each player 3/4, each with its own resend-until-confirmed queue (`extra_pending`, the same growing wait, dropped after 15 s); their confirmations clear it. A first joiner's `fwd` message is passed on to players 3 and 4. A player 3/4 message is taken once (`extra_seen`, they resend until confirmed): `up` goes to the host's script only, `fwd` to the host's script and on to the first joiner and the other extras; any other kind is confirmed and dropped as before. The bridge reads the list (`MessageRoutes`).
- **Left out (first joiner only, as before):** everything between two players (give/drop, death, health, version, the stand-in's moves, weapons and sounds, car, enemy hand-over, tape join, pull, menu/pause/movie holds, stuck vote) and the ones that double or loop with 3+ (chat and ping: wrong name; flow, presses, item box deltas, step numbers, retry, fire marks). Those are piece C and step 4b.
- **Known gap:** a player 3/4 who joins after something happened is not told it again (the script resends its lists only when the first joiner arrives). Players normally join at the title screen.
- **Tests:** private simulator, new scenario `relay` (14 checks: host's door to all three, the host's health to Ann only, Ben's door to everyone but Ben, Ann's flag to all, Cat's report to the host only, her gift to nobody, each message once) and the full set; `RE7MP_ONLY_LOBBY`. NOT run in the game: whether players 3 and 4 now really open doors, get flags and hurt enemies needs real players (or a fake player 3 that sends messages).

## 13.29 (not released), 21 Dec, by Claude B: black screen after a cancelled ready check; 4-player sweep

- **Found in the real game** (the owner's PC, private fake-player helper): the host pressed New Game, the ready check timed out after 120 s, and the game stayed black for good (Escape did nothing). Cause: the game's own `newGameRequest` is held ("block") and only our replay starts the game; `cancel_ready` (timeout, panel Cancel) just dropped it, and the title menu had already faded out. Old code: two-player games have it too. Never reported.
- **Changed:** `CFG.ready_alone`: a held New Game (or DLC) is started alone. While held, the timeout no longer cancels (the message adds "To play without them: Insert, RE7 Multiplayer, Start alone"); the panel's Cancel is "Start alone" (and no button in a held countdown); nobody connected for `CFG.ALONE_AFTER_S` (30 s) starts alone by itself. A start alone hides the others for the opening like a start together. Not held (panel "I'm ready"): unchanged, the timeout cancels.
- P3/P4 figures also hide while a game menu is open (as the main stand-in).
- **Seen in the game:** held, the bot stopped, 30 s later "is not connected. Starting alone on Normal." and the opening played. The figures-over-the-video bug was seen there and fixed after; the fix is only in `tools/lua_1329.py` (11 checks).
- **Sweep, plan in the 4-player spec ("Known problems and plan"):** players 3 and 4 get no script messages and theirs are dropped, so they cannot hurt enemies, are never hit, share no doors, items or story, and their deaths may never resolve. That is step 4 and piece C.
- Not tried: the panel's "Start alone" button by hand (the computer-use tool cannot send Insert); the 120 s message on screen.

## 13.28 = v0.13 alpha 20, 21 Dec, by Claude B: 4-player lobby step 3, pieces A and B

- **A: the new-game ready check waits for everyone.** In a lobby of 3 or 4 the host does not say "I see you are ready" (FLAG_SEES) nor start its countdown until players 3 and 4 are ready too (their FLAG_READY rides on their pose, in re7mp_peers_in.json). `CFG.mp.waiting_for`. A player in a load drops out of the peers list after 3 s and is not waited for. Players 3 and 4 are not drawn in from the title screen (they get none of the host's messages, so not the 13.25 "new" word): they press New Game themselves.
- **B: the team's health and state.** In a lobby of 3 or 4 each script writes `re7mp_team_out.json` {seq, hp, max, down, dead} twice a second (`CFG.team`); the exe sends it (PeerState packet 12), the host passes everyone's to everyone, each exe writes `re7mp_team_in.json`. The P3/P4 tags show [45%], [downed] or [dead]. `CFG.pstat = pstat` added so code above that local can read it.
- **NOT done: C, the death rules** (team wipe only when everyone is down or dead; who revives whom; a dead player 3 or 4). Waits for the owner. Today's pairwise death code is untouched, so in a lobby of 3 or 4 a death still acts as in a two-player game between the host and the first joiner, and players 3 and 4 die alone.
- Tests: `tools/lua_1328.py` (15), lua_1325/1326 still pass, script checks pass, `RE7MP_ONLY_LOBBY` passes, the private simulator 64 of 64 (one timing fluke in a check of its own, rerun 3 of 3). Not run in the game.

## 13.27 (not released), 21 Dec, by Claude B: two 4-player lobby bugs found by a simulator

Found with the owner's private lobby simulator (kept on the owner's PC, not in the repo: up to 5 real engines over the tests' fake Steam, with scenarios for joining, kicks, loads, leaving and the host leaving). Both proven there, both fixed in `src/engine.cpp` "13.27"; 56 of 56 simulator checks pass after the fix.
- **A doubled figure after a kick or a leave.** The peers list was kept per slot; slots are renumbered when someone goes, so the old entry stayed beside the new one for up to 3 s. Now kept per player (PeerPose carries the Steam ID; packet size changed, so alpha 18 and 13.27 exes do not read each other's PeerPose: everyone needs the same version anyway). The host's file also leaves out the first joiner and anyone its lobby dropped.
- **The next first joiner passed on under the kicked one's name** for up to 2 s: `lobby.set_name(lobby_peer_, st.remote_name)` wrote the old name onto the new first joiner until their Name packet came (it showed in the launcher's lobby list too; from 13.24). The old name is now cleared when the first joiner changes, and ours is sent at once.
- Players 3 and 4 get the host's name as soon as they connect (it came on the 2 s repeat).
- Not run with real Steam or in the game. `RE7MP_ONLY_LOBBY=1 re7mp_tests` passes.

## 13.26 (not released), 21 Dec, by Claude B: 4-player lobby step 2, players 3 and 4 seen

The owner: "lets start on step 2 ... as long as we keep this experimental and not touch too much of the original game it should be fine". Not tested with 3 or 4 people.
- **Exe (`src/engine.cpp` "13.26", `packet.hpp` PeerPose = 11, `bridge.hpp` publish_peers).** A hub with players 3 or 4 sends its own pose, name and enemy snapshot to them too (the host becomes their "other player", like the first joiner's), and passes each joiner's pose on to the other joiners (PeerPose: slot, name, pose). Every exe writes the players beyond its `re7mp_in.json` one into `re7mp_peers_in.json` (slot, name, pose, no Steam IDs); a player quiet for 3 s drops out. Two players: nothing new is sent and the file is never written.
- **Hub friends list read every 10 s (was 60):** a friend who signed in to Steam after the lobby opened waited up to a minute to get in (found by the new test).
- **Script (`CFG.mp`, after `CFG.tag.head_pos`).** Reads the peers file (once a second while empty, 20 times a second while it lists someone) and draws each as the shaded stand-in in blue with "Name (P3)"; grey with "(no signal)" after 2 s; hidden right at your camera and in the wait after a new game, like the other player. Report: `lobby_players_3_4`.
- Tests: `RE7MP_ONLY_LOBBY=1 re7mp_tests` now has `test_lobby4_engines` (three engines over the mock Steam: right slot, name and place in each file, empty after 3 s, no file in a two-player game) and passes; `py -3.12 tools/lua_1326.py` (10 checks); script checks pass; launcher builds.
- **NOT done (steps 3 and 4):** no real body for players 3 and 4 (the real body is one of a kind; the blue figure is the debug model's), no wall hiding for them (they show through walls), no health on their tag. Enemies never go for players 3 and 4: they have no object in the host's game, so "enemies pick the nearest player" waits for a body enemies can hit. Players 3 and 4 get the host's enemy snapshot but none of the messages (story flags, items, doors, hits): their worlds drift from the host's. Their hits on enemies do nothing for the host.
- **Read next:** players 3 and 4's reports: `lobby_players_3_4` (most_at_once, figures_drawn, errors) and the exe log ("joined your lobby"); whether the enemy copies in their games follow the host's.

## 13.25 = v0.13 alpha 17 (with 13.24), 21 Dec, by Claude B

The owner: "the difficulty is what the host picks and once the joiner is in the main menu then it will draw them in, until then the host will wait for the joiner like usual until it is confirmed that both games are ready".
- **`CFG.hostdiff` (just above `update_lobby`).** The joiner (`state.role == "join"`) follows the host's difficulty in the ready check: (1) idle, the host ready, the joiner on the title screen (`CFG.opening.title_now` or chapter 3) and the host's word says "new": drawn in (`start_ready` on the host's difficulty, `lobby.drawn_in`), whatever "Auto-join" says, and the game is started after the countdown even with auto_start off; (2) not on the title screen: not drawn in, told to go to the main menu (the host waits, its ready timeout as before, 120 s); (3) the joiner waiting on another difficulty (e.g. its own New Game held on Easy) takes the host's, and its held start is replayed on it; the host keeps its own and sees no "must match". `CFG.hostdiff.on = false` = the old rule.
- **Kind 60** (host to joiner, sent by `start_ready` on the host): "new" or "dlc". A joiner is drawn in only on "new" heard within READY_TIMEOUT, so a host starting a DLC (or an older host script that never sends it) draws nobody into a new game.
- The bug report has `host_difficulty` (on, following, drawn_in, switched, their_start, its age).
- Test: `py -3.12 tools/lua_1325.py` (15 checks, the real ready-check text under lupa). Script checks pass.
- **NOT tried / guesses:** not run in the game. The "freeze" hold (the New Game request not blocked) sets the host's difficulty with `RE7.apply_difficulty` after the request went through: unproven that it still counts. A locked difficulty (Madhouse not unlocked in the joiner's game) set by `RE7.start_new_game`: not checked. Four players: only the primary joiner takes part (lobby step 2).
- **Read next:** both reports' `host_difficulty`; the joiner's chat line "you are joining it"; the difficulty both games really started on.

## 13.24 (not released), 21 Dec, by Claude B

The owner: a lobby and invite system for up to 4 players, an experimental switch under Give host, kept to the alpha builds; Kick for the host (two players too); the Steam ID box shows the host and follows it; when the host leaves, a joiner picked at random hosts and the game goes on. Design: `docs/superpowers/specs/2026-12-21-four-player-lobby-design.md`. **This is step 1, the exe only. Unit-tested (`RE7MP_ONLY_LOBBY=1 re7mp_tests`: the new `test_lobby4`, the Steam link, two engines over the mock Steam), launcher built and looked at; not run with real Steam or in the game.** The script is unchanged but for its BUILD label.
- **The hub (`src/peers.hpp`, `SteamTransport::create_hub`).** The switch on and the Steam ID box empty: Start opens a lobby, the lobby's epoch 1 (so the one who opens it hosts, whatever the Steam IDs). The first friend who reaches it is the PRIMARY, the two-player partner of all the old code; game data goes only to and from it. Up to two more are EXTRAS: only the lobby's messages are read from them (step 2 gives them bodies). Friends who use Join Game are let in by accepting every online friend's session every 2 s while a slot is free (Steam drops a stranger's messages until then; the old code already relied on accepting again for a partner who started later). A fifth is told the lobby is full.
- **New exe-to-exe kinds:** 65004 roster (host -> joiners: members, host, NEXT host; a joiner answers `roster-hello|1` so the host knows its exe reads them) and 65005 kick. An older exe hands them to the script, which has no handler and drops them (`netmsg.handlers`).
- **Kick (everyone, two players too).** The host's lobby rows have a Kick box (owner-drawn list, a click inside the box asks first). The kicked exe stops its link and says so; the host refuses that Steam ID (or, over TCP, that address) until Stop. The link closes 1 s after the kick message, so the message gets out first.
- **The host leaving.** A joiner that hears nothing from the host for 30 s (`kHostGoneMs`) applies `Lobby::left(host)`: the NEXT host from the last roster (picked at random by the host, kept while that player is there), else the lowest id. Over Steam everyone then talks to the new host (`retarget` / `set_hub` / `expect`). **This changes the two-player game too:** the joiner becomes the host of a game of one after 30 s; if the old host comes back, the lobby's epochs make it the joiner. `Lobby::left` was never called before.
- **The Steam ID box** of a joiner shows the host's Steam ID and changes when the host is passed (not on the host itself, or the next Start would be refused as your own ID).
- NOT done: game data for players 3 and 4 (step 2); TCP lobbies of more than two; the script's difficulty rule (the owner: the host's difficulty, the joiner drawn in at the main menu; see the spec). Next free message kind (script): 60.
- Read next: the exe logs of three or four players over Steam ("joined your lobby", "now carries the game", "going over to", "you host the lobby now"); whether Join Game reaches a hub (the accept-every-friend rule is the guess); a 30 s drop in a two-player game (who hosts afterwards).

## 13.23 (for v0.13 alpha 16), 21 Dec, by Claude Code

The owner: "lets unlock the balancing settings on the exe but put an experimental warning", and a look at the DLCs and VR. **Script unit-tested (`tools/lua_1323.py`), launcher compiled; not run in the game.**
- **Balancing (`CFG.bal`, kind 59, `src/balance_options.hpp`).** Off by default; while off the game's rank manager is not even asked. Enemies and Boss fights work, Speed and Items stay greyed. `BALANCING.md` had two fields the wrong way round: AttackRate is the PLAYERS' hits, DamageRate what the players take.
- **DLC and VR:** reading only, nothing changed in the script. Findings and next steps in `ROADMAP.md`.
- Next free message kind: 60. Read next: `health.balancing` (level the same in both files; sets; put_back), and whether the joiner's hits on the host's enemies are scaled once, not twice.

## 13.22 (for v0.13 alpha 15), 21 Dec, by Claude Code

Four things a player reported from the chainsaw Jack fight. Causes read in the report of the two outside testers (both on 13.14, host on Independent) and in re7.exe. **Unit-tested (`tools/lua_1322.py`); not run in the game.**
- **Host dies, joiner does not restart.** In that report: Independent, nothing told (fixed by 13.17/13.21). Still open until now: a host's game over at health 1 or less is told as "died", which only took a joiner who was down. The host's "died" is a team wipe now, in modes 3 and 4 (the executions box off = the old way; `death.host_over`). The joiner's own plain death is unchanged.
- **Jack's kick (c03e22_00) not shown to the joiner after it.** A consequence: the joiner's story stood at 600 with `GetCrestInFreezerRoom` on, the host's went back to 500. When both reload, each level starts it again. Not seen yet.
- **Jack never goes for the joiner.** Was on purpose (12.130, a host crash). `A.cj` now lets him, by the usual distances, between his scripted moves: the host's while on his knees, core open, dying, in a grab, 6 s after the host hurt him, 3 s after any of these. Targets the game gives him itself (`Em8000ActionStartPoint`, `sm9358_Brokenpillar01A...`) are not overwritten. `Em8000ModeBase.isTargetPlayer` answers yes for the stand-in (his attacks ask it) and the eight `Em8000ScissorsGrapple*` preconditions no. RISK: that the 12.127 crash came from overwriting his targets is a GUESS. If the host crashes in this fight, set `A.cj.on = false` first.
- **Host stuck walking after the joiner saws the door (cause proven).** The door's machine takes the chainsaw out of the host's bag while the host aims with it; `PlayerMelee.tryAimEnd` gives up when the hand is empty, so the aim never ends. `CFG.aimfix`: a MeleeAim action with an empty hand for 1 s gets the knife (or another weapon of the bag) by `EquipManager.equipWeapon`. That the call frees the player is not seen yet.
- **The release builds of alpha 12 and 14 failed by chance.** The C++ tests read the `*_in.json` files while the engine rewrote them in place (12.135) and got an empty one. `read_text` in `tests/core_tests.cpp` reads an unfinished file again (up to 0.2 s), as the game script does in effect. No check was changed.
- Next free message kind: 59. Read next: `health.aim_with_empty_hand` (seen, given, freed), `enemy_aim.chainsaw_jack` (to_them, left_alone, kept, last_kept_because, target_player, grabs_refused), `re2_framework_log.txt` after any crash.

## 13.21 (for v0.13 alpha 14), 21 Dec, by Claude Code

The owner: "anybody that is still on independent ... should be automatically moved to downed and revive, the on death systems shall copy the hosts settings". **Compiled and unit-tested (`tools/lua_1321.py`); not run in the game.**
- **Independent.** The launcher (`death_options_clean`), its file and the saved settings already read a 1 as 4 since 13.17; now any mode that is not on offer becomes 4 while the game runs too.
- **The host's settings for both (`CFG.dsame`, kind 58).** Mode, autosave brings back, executions, bleed-out and its seconds, revive health, hold time and distance. The host tells them on a change and every 10 s. The joiner's own stay saved and are back when they host, or 20 s after the host is gone. Not swapped while the joiner is down or dead. The joiner's launcher still shows the joiner's own choice.
- Next free message kind: 59. Read next: `health.on_death_settings` (following_the_host true on the joiner, in_use the same in both files).

## 13.20 (for v0.13 alpha 14), 21 Dec, by Claude Code

Report of the two outside testers (NgSa = joiner, Alex = host, both on 13.14, so without 13.15 to 13.19; joiner's clock = host's + 30.7 s). **Compiled and unit-tested (`tools/lua_1320.py`); not run in the game.**
- **Marguerite has the joiner again right after the retry (cause proven).** The joiner's game reloaded four times (joiner 100, 125, 142, 161), the host's never: she stood within 1.6 m of the stand-in from 60 to 93 (host) and went on. Two reasons. (1) The host's "While dead" was Independent (mode 1), the joiner's 4: four "exec" sent, none taken. That choice is gone since 13.17. (2) `CFG.retry` hooked `OtherRestartControl.requestRestart`, which the main story never calls ("never used" in both files). The story's pause menu Retry (`PauseMenu.updateStepRestart`) and the game over's Continue load through `SaveDataManager.loadFileAutoRequest`. The pause menu's is told now ("save", kind 50); the other game goes game over (the F2 route) and its player presses Continue.
- **Host's black screen (likely the same).** Her death grab ran on the host to frame 735 and stood; the fade watchdog fired once after 25 s of black. The loading icon is not explained.
- **Seen in hiding (a flaw in the code, NOT proven to be this case).** `A.notices` said "close" within 1.8 m before it looked at walls. Crouched behind something solid now hides from Em3100 there too. The game's own rule (re7.exe): `IsTargetVisionThrough` = crouching AND in one of three small zones (about -21.4 / -22.5 / -29.2, y -2.6, z 96.1 / 95.3 / 86.7), only in think states 1 and 2. It was never true for the joiner in this report.
- **Joiner's stabs not told (proven).** The clip is `Knife_Pose_Attack`, only `MeleeAttack` counted; the chainsaw's `ChainSaw_PoseAttack` too. And the hit hook skipped every Molded (not in `enemy.driven`). 46 drops thrown away; three Molded died there with 2721, 2825 and 842 left on the host's.
- **Hits while the Molded bites the host (proven).** Eight refused in 4.3 s. Written to the health now, down to 1, no damage call. A kill asked for in a grab was answered "would not die", which was final; it is "not now" and asked again.
- NOT done: **a Molded does not flinch at the joiner's hits.** The exact damage only lowers the number. A reaction needs `Em4000ActionController.giveDamage` with a made-up `DamageInfo` (no weapon data in it): the kind of call that crashed the host on bosses.
- Read next: `health.retry_together` (hooked_story true, mine / told / heard / done), `marguerite_on_the_tape.lines` ("notices the other player: close|seen|heard", crouching or standing, where), `enemy_aim.n.behind_cover`, `enemy_hits.records.n` (not_after_attack should be near 0; in_grab_written on the host).

## 13.19 (for v0.13 alpha 13), 21 Dec, by Claude Code

Five things from the owner. **Unit-tested (`tools/lua_1319.py`); not run in the game.**
- **The note that starts the phone call (cause proven).** The script `700_sm0113_CallingPhone_PhoneMessage_200_OldHouse2F_FFS` waits for the note of its own game (an `app.InteractDetailSearch`, never shared). Its steps are shared now (`GS.RUN_ON`): read by one = read for both, and it rings in both.
- **Insects: damage (proven).** The host's game takes 0.7 of what it is handed; each insect was measured anew, so the first hit left 45 of 150. The kind's number is used now, and an insect dead on the joiner's side is asked for at once.
- **Insects: no burst (proven in the code).** Only `Em5400.Action.Dead.start` asks for the burst, and a copy's actions are off. They are on again once it is dead (`M.die`, Molded too); if its Dead action does not begin in 0.6 s the burst is made directly.
- **Insects: wall pose / Molded: T-pose (likely).** The host's clip is checked 10 times a second on both (`M.hold_clip`); before, only insects, once a second. An empty layer is the T-pose.
- **Molded limbs (proven).** The wrong `findLostPartsUnit` was read: head and left arm were stored as right arm and legs, and a lost right arm or leg was never told. The game's own table is read now. What the killing shot takes off is told too.
- **Marguerite in the greenhouse (not proven).** Her whole turn was already copied; her movement part now gets the host's "up" as well, and it is measured whether my game turns her back.
- Read next: `molded_copies.counts` (bug_other_clip, molded_empty_layer, molded_other_clip, clip_would_not_stay, bursts_own, bursts_made, host_sent_no_clip), `limb_sync.mesh` (five limbs) and `with_the_last_shot`, Marguerite's tree report (`turned_back`, `turned_back_worst_degrees`, `up_set`). If `turned_back` is 0 and she still looks wrong, her root is right and it is the clip or the hips.

## 13.18 (for v0.13 alpha 13), 21 Dec, by Claude Code

The owner: a heal on the other player's body has nothing in the hand and nothing is splashed. **Compiled and unit-tested (`tools/lua_1318.py`); not run in the game.**
- **Bottle (cause proven).** The arms' clip (`pl0000_Hands_Recovery`, 0/2790, 4 s) was already told and played. The bottle (`sm1852` / `sm1853_AntisepticSolution...`) hangs on `R_Wep` and is drawn during the heal, but the weapon scan only took `Weapon/` models (10.16): `not_a_weapon_last` names it. It is in `W.TOOLS` now. While I heal the scan runs every 0.1 s and the bottle comes before a gun.
- **Splash.** Two effects of the game, never told: `vfx_efd_bh7_sm0081_0001` at the player's root and `..._0000` at the bottle's mouth (files, places and labels read from `epvs_pl0000_prg_00.pfb` and `epvs_sm0081_prg_00.pfb`). `W.splash_tick` starts both when the arms of the body HERE begin the clip, and finishes them with it. Clip 2791 takes `_0100`; that 2791 is the one-armed heal is a guess.
- NOT done: the leg being put back on (clips 1000 / 1001, effects 0003, 0005, 0006 and the bottle's 0002, 0004). No bottle sound was added.
- Read next: `weapon_models.heal_splash` (ready, from = "the bottle", played, by_pose, last_error). If the liquid is beside the hand, the root effect is the one that depends on the body's stance.

## 13.17 (v0.13 alpha 12), 21 Dec, by Claude Code

The owner's list. **Compiled and unit-tested (`tools/lua_1317.py`), the launcher window opened and looked at; nothing run in the game.** Causes from 24 bug reports (12 to 19 Dec) and re7.exe.
- **Ethan missing in Mia's hallway scene (cause found in the code and the reports).** The scene itself (`c01e04_00`) was told and played in the 12 Dec report. Mia's grabs were not: no list an enemy brings for the player (`em2000..._PL`, `em3000Grapple_PL`, `em3600..._PL`) is in any report. `CFG.jack.read` only knew the level's events. Now, with no such event, it takes the object that plays layer 0 (`get_JackFrom`, `CFG.jack.from_layer`). It goes for EVERY enemy's grab: Mia, Jack, Marguerite, the Molded.
- **Prop moves not played (cause proven).** The prop's clip was matched to Ethan's by name, but Ethan's has the prop's number at the end (`pl0000_Interact_ValveDoor_Open_sm1858`). Refused in the reports: valve door, crank, valve, doll's hand, candle. The narrow gap's forward step (15 times) had another spelling: `CFG.jack.ALIAS`.
- **Items held in the hand.** The item set (200) was only let through for the candle (13.15); now for anything shown in their hand. If an arm looks odd with some item, `gun_wanted` is the place.
- **Minecart** (`sm1998_TramCar01A_MoveA`): shared like the van door and played on the stand-in; the press waits up to 600 s (`X.CART_PEND_S`). NOT known: whether its two halves (Push, PushEnd) are one press or two.
- **Launcher.** "While dead" row, "Independent" and "Copy my invite" are gone. A saved 1 (Independent) is read as 4, in the script too; mode numbers unchanged. The autosave box works in modes 3 and 4. The banner shows Steam's own library picture from the player's PC (`banner_art_win.cpp`; nothing of Capcom's is in the repository); without it, the old plain band. Balancing... opens a greyed-out page; plan in `BALANCING.md`.
- Still not told: clips "not in the list on the body" (cutscenes `c03e50_00`, `c03e31_00`, `c04e38_00` and others ask for entry 1, the list has only entry 0; harmless, they play entry 0 first).
- Read next: `scripted_moves.lists_seen_from_me` must have `em..._PL` lists, counts `grab_reads`; `entries` with "not played"; `button_sync` lines with sm1998.

## 13.16 (v0.13 alpha 11), 21 Dec, by Claude Code

Spectating (`CFG.dw`), the owner's list. **Compiled and unit-tested (`tools/lua_1316.py`); nothing run in the game.**
- **My own body in view.** It is parked with the other player so the map loads (kept). Now every object with a mesh on the player is off (`set_DrawSelf`, looked for again every 0.5 s) and on again when alive. The flashlight's light is left alone. Parked exactly where they stand (was 1.2 m behind them, which could be in a wall).
- **Tag.** `remote_dead` lapsed after 10 s without a health message, and the tag, body and targeting came back. That this is what the owner saw is a guess. Now dead until told otherwise, or gone.
- **No damage, no grabs (from re7.exe).** `PlayerDamageController.get_isEnableDamage` and `EnemyGrappleBase.requestGrapple` (target = my player) are answered "no" while spectating. `HitController.IsUseDamage` is useless: read once in doStart. Targeting was already `CFG.aim` (12.125).
- **Bleed-out = spectate** when the other player is up. Nobody up, or Ethan's friend: game over for both. Both dead for 3 s: game over for both.
- **Restart.** The shared restart is `CFG.retry` (12.166). New: it ends down / dead for BOTH at the start and end of its load (`D.whole`), then fills the health if I was down or dead.
- NOT tried: the pause menu while spectating (the controls are locked; F2 or the living player's Retry are the other ways). Hits by scripts that kill without the health. Chainsaw Jack or the mine's Jack with a dead HOST: the down rule sends them at the stand-in, now for much longer than 40 s (see 12.130, 12.169).
- Read next: `health.dead_wait.ghost` (both hooks must be true; counts hits_refused, grabs_refused), `restarts`, `body_parking`, and `health.retry_together`.

## 13.15 (v0.13 alpha 10), 21 Dec, by Claude Code

The owner's list. **Compiled and unit-tested (`tools/lua_1315.py`), the launcher window driven; nothing run in the game.** Causes from the 19 Dec reports (13.11) and re7.exe.
- **Crates: different items (cause proven).** `ItemDropDestruct.setItem` picks from each game's own help tables. The breaker now tells `SetItemID` and the number (message 27, two fields more; "-" = empty); the other game writes them and calls `setItemCore`, which does not pick. Each player still gets one. NOT done: drawers (`InteractDrawer.setFirstItem` picks the same way).
- **Candle: standing up straight (cause proven).** Its hold clips are in the item set (200) and `gun_wanted` refused that whole set. Allowed while they hold wp1250.
- **Candle: no flame.** The flame is an effect (`WeaponCandleAppend.light`), never told. Message 17 "c|1" / "c|0"; effect `vfx_efd_bh7_wp1250_etc_00.efx` at the copy's `vfx_muzzle`. That 00 is the steady flame is read from the order of the ids, not seen.
- **Ship PC.** `c04e70_00` was forced without the PC's own script (sm9233, waits for its first press), so no channel could be clicked. The scene is DENIED now; the press on `sm9233_InteractSendFsm_0` is shared by the player's own hand (FORCE_NAMES); _1 to _4 are each player's own. That _0 is the first press is a guess from its number: if wrong, each player uses the PC alone (no softlock expected).
- **Molded triggers.** On the joiner 17 triggers ran with no body coming out, and the host was told nothing. Told after 1 s now, by `UnitAlias`; the host keeps asking for 90 s (was 20).
- **Scripted moves (shelf) behind.** The clip began 0.7 to 0.9 s late, at frame 0. The frame is told with the clip and the body joins there (`J.join_tick`).
- **Launcher.** The gear in the banner opens the settings page (page 4): RE7 folder, RE7 saves, RE8 folder, Open data folder, a smaller Developer probe. "Installing..." / "Updating..." on the button and in the Game hook row. Reports carry `re2_framework_log.txt` and `.prev.txt` from both players (start 64 KB + end 960 KB, the Windows user name taken out).
- Read next: `health.world_sync` events "its contents made for me: <item> x<n>"; `weapon_models.candle_flame`; `button_sync` lines with sm9233; `spawn_triggers` "did not come out here when I walked in"; the `jack` counts joined / join_missed.

## 13.14 (for v0.13 alpha 9), 20 Dec, by Claude Code

LAUNCHER ONLY (the script only has a new BUILD). The owner: "make sure that after an update or install in the launcher the launcher will automatically install/update the scripts and check the framework". Since 10.1 only a launcher restarted by its own update (`--updated`) ran the install, so one swapped in by hand, a failed restart or a folder picked later left the old script, and Start only looked whether a script was there. Now `keep_mod_current` (gui_win.cpp) runs when the window opens, when a folder is picked and on Start: `check_mod_files` (installer.cpp) compares script, defaults and Ethan's friend with the exe's copies. Not the same = script in first, then the whole `install_mod` (REFramework check with its question). The first time a build meets a folder (re7mp.ini `scripts_for`) always runs the whole install. A HIGHER build in the folder is asked about once, then left alone. A script the player removed only comes back at Start. Nothing happens without re7.exe in the folder. `apply_update` waits while an install runs.
Checked: `RE7MP_ONLY_INSTALLER=1 re7mp_tests` passes; the built window was driven against a fake game folder (old, same, newer, removed script; REFramework missing / unknown). NOT tried: the Start button path, and a real update from GitHub.

**13.13 (20 Dec), part 2: the owner's settings are everybody's defaults.** The owner: "all of my script settings ... should be carried over, this includes forced gimmicks". `data/re7mp/defaults.json` was rebuilt from the owner's settings.json (53 keys became 136; now also Force gimmicks and enemy_drive_ai; NOT the owner's revive at 100 %, which is for testing, nor Slow disk mode, which is for the owner's own disk). Every setting is saved, so a changed default never reached anyone who had played before: `settings_rev` (SETTINGS_REV in tools/build_defaults.py, 1 now) is the number of the shipped set, and a settings file with a lower `defaults_rev` gets the shipped values put over it ONCE (`CFG.defaults.merge_settings`). Not touched: `CFG.defaults.PLAYERS_OWN` (what re7mp.exe decides, display options) and a load_by_path switched off by a crash. RAISE SETTINGS_REV only when a changed default must reach existing players: it undoes their own panel changes. The debug file's defaults block has settings_rev, carried_over and carried_over_from. Check: `py -3.12 tools/lua_defaults.py`.

## 13.13 (for v0.13 alpha 8), 20 Dec, by Claude Code

From the report of two other players (NgSa = joiner, Alex = host, both on 13.12; joiner's clock = host's + 11.6 s): Marguerite on Mia's tape. Nothing run in the game.

- **Slides in one pose (proven, our default).** "Play the host's enemy animations" was still the 9.41 experiment: off unless ticked in the developer's panel. The owner had it on, both testers `enemy_clips.state` = "off". The joiner's copy stood on 60/2520 frame 265 for 45 s while the host's ran. This hit EVERY enemy for everybody but the owner. On by default, new key `enemy_clips2` (the old one holds "off").
- **Never grabs, black screen on the host (proven).** `FFDeathGrapple` on the stand-in runs to frame 735 and stands (11 to 157 s). After the joiner's retry his copy had its AI back and grabbed him at once, game over 4.8 s later, each time. New `CFG.aim.ff`: the host tells (`ffgrab`), the joiner's own Marguerite gets her AI back and does the grab; not begun after 3 s = game over for both.
- **Circles without grabbing (seen at 1256 to 1296, why her AI does not start it is NOT known).** Within 1.6 m for 2 s the joiner is told the same way, without the forced end.
- **Sees you in hiding (cause from the game's code).** `Em3100Think.updateTarget` drops a player for whom `IsTargetVisionThrough` is true; `A.notices` never asked. The joiner's game asks for its own player and tells (`ffhide`); hidden = only running within 6 m is noticed.
- **Retry.** The 30 s in which a second death signal is ignored is cut to 2 s after a load.
- Read next: `health.enemy_aim.marguerite_on_the_tape` in BOTH files (`own_grab` against `forced`, `hidden_kept`, `hide_told`), `health.enemy_clips.state` ("playing" on the joiner).
- Open: `gimmick_force_all` is also on for the owner and off for the testers (an opt-in by design; left alone).

## 13.12 (for v0.13 alpha 7), 19 Dec, by Claude Code

From reports 20261219-065833 and 20261219-080150 (both players on 13.11 in the second) and one from two other players. Nothing run in the game.

- **Freeze at the injection (proven, our sync).** `700_Event_JackGrabLoopStart_..._FailFinishJack` was set CheckEventEnd -> WaitSelection on the joiner, skipping LoopEventStart (c03e64_01), so story step 750 and its injection machine never came; the joiner's 15 s ran out and its fail step ended both games. In `GS.SKIP_NAMES` now; the injection stays shared (`GS.RUN_ON`).
- **Reloads (proven, our code).** `CFG.gpart` set `dead` for the session after 20 errors; the errors were the gun object from before a load. Never dead now: rests, looks for the gun again. Read `health.gun_parts` (reads, errors, log).
- **Mutated Jack's eyes (proven).** `setWeakDamage` puts an eye back to 1 while he is in one of eight moves; `hit_eye` counted that as burst. Checked and asked for again every 0.7 s. Read `mutated_jack` ("he is busy", burst_refused).
- **Ethan's birthday room (proven).** Same scripts as the tape, numbered 1020_/1030_/1040_ (scene 29789); the 13.11 rules only knew 50_/100_/200_.
- **Stove (cause from the game's files).** FSM 33029: press -> Burner_On -> clicks -> Start_Timeline_On -> Burner_Loop. Presses no longer shared, "lit" is (`RUN_ON` with `again`).
- **Marguerite's place (NOT proven which cause).** Her hips were 3 to 10 m from where she was put, after vent moves also on floor clips. `CFG.mtree.shift`: hips compared inside the body (MSG 55 "H|"), body moved by the difference; parts that came on again are switched off again. Read `enemy_tree_numbers`: "pulled her" or "her clip stands" says which.
- **Insects and nests far apart.** Too few pool bodies (3 per kind in scene 5711). `CFG.molded.apart` (30 m / 22 m): each game runs its own; destroyed nests still told.
- **Marguerite in the doorway.** The joiner's level script woke the hidden copy; it was put to sleep but left drawn and solid. Now hidden and moved away.
- **Pit boards** `GS.MEND`. **Grate** `CFG.anchor` A.hold / A.held. **Key in the lock** MSG 57, `I.key_show`. Next free: MSG 58.
- **Versions.** The two other players ran 12.102 and 12.174. Different builds are now a chat warning every 5 minutes.

## 13.11 (for v0.13 alpha 6), 19 Dec, by Claude Code

From report 20261219-060857 (both still on 13.7). Lucas's birthday tape (scripts in scene 4861, objects in 27847). Nothing run in the game.

- **Wall softlock (cause proven).** `100_WallOff` and `100_DollRoomInteractON` wait for `50_CandleON` AdvancedEnd, which waits for its own player's pickup. Only the flag came across, which moved the story to 100 and switched `50_CandleON` off first. Now `GS.RUN_ON` shares that step; `flag_tick` (new: `wait`, `unless`, `flag_s`) opens the wall 2 s after the flag if it still stands.
- **One candle (owner's decision, reverses 12.155).** Not personal any more, lit at the stove for both. Balloonbomb, SpringCoil, SkinnyDoll, ScrewFinger, Quill and Valve are shared too. SpringCoil is not removed by hand (`items.BY_MACHINE`): the item is also the machine that starts the oil.
- **Locks (proven).** `State01` and the press on `sm1781` opened the lock's screen for the other player; the solved step was refused. Only "solved" is told now (state `Open`), an open lock screen is shut first (`ForcedTermination`).
- **Lever and stove knob (proven).** Skipped because the room's name has "puzzle" in it. In `X.ALLOW_NAMES` now.
- **`CFG.bday`.** (a) The second machines that put the finger / quill into MY hand after the other player's use are passed over. (b) LOSER: material numbers copied from my own arm to the other body (`Injury_Rate` etc. on `pl3*` materials, `Loser_Rate` etc. on Ethan's).
- **Telescope (likely).** `Hands_Glasses_Wear` stands still while held, and a still clip counted as over. Held as long as the layer has it.
- Read next: `health.birthday_room`, `gimmick_sync` ("picked the candle up", "its story flag is on but", "solved the"), `button_sync` (twist the lever, Interact_Burner).
- Open: the player without the candle may find the first corridor dark; "left in a scene's part for 120 s: ended it" on the joiner after the cake (both runs).

## 13.10 (for v0.13 alpha 6), 19 Dec, by Claude Code

From report 20261219-053834 (same run as the one before, both on 13.7). Nothing run in the game.

- **Attic shadow puzzle (proven).** `InteractShadowPuzzle` sits under the stand; the machine is on `sm9193_ShadowPuzzle03A_Up`. `CFG.puzzle` only looked at the puzzle's own object (`no_fsm` 2371). `stand_fsm` climbs up to 5 parents. This also makes the main hall stand (02A) watched; its item use path is unchanged.
- **Shotgun door (cause from the files).** `100_BronzeStatue_DoorSync` shuts the door while the statue's machine is in Empty; taking a gun was never told. New `CFG.statue`, MSG 56: Empty/Shotgun/ToyShotgun/BrokenShotgun/DoubleShotgun, told on my own change only.
- **Phone (proven).** The 13.9 "bring the player over" is taken OUT (the owner does not want it). The stand-in's `EventActionController` stayed active after the call: host's body frozen 1993.5 to 2077.9, and again 2919.5 to 3061.5 at the statue. Ended with `endForceActiveTask` 3 s after the other player's scripted move is over, at the 90 s limit, and after 30 s of playing with no event.
- Read next: `health.shotgun_statue`, `puzzle_sync` (stand with a machine at 11,11), `player_anchor` ("is let go", `forced_ends`, "would not let go").

## 13.9 (for v0.13 alpha 6), 19 Dec, by Claude Code

From report 20261219-052554 (both players' files, both on 13.7, so nothing of 13.8 was in it; host clock = joiner + 46.5 s). Nothing run in the game.

- **Marguerite at the wrong hole (cause from the game's files).** Clips 60/100, 60/200, 60/300 are motion trees (Hide/Appear/Sneak); `HideTypeNo`, `AppearTypeNo`, `SneakTypeNo` in em3600UserVariables pick the clip per hole. Never sent. New `CFG.mtree`, MSG 55. Read next: `health.enemy_tree_numbers` (told, set, not_taken, "hips N m from the host's place").
- **Greenhouse window (cause from the game's files).** `sm9313_GhBreakableWindow` is an `app.MotionDestruct`, no script. New kind "m" in `CFG.prop` (names with "window" only), broken with `TestBreak()` in a job.
- **Attic ladder (proven).** The button's key holds its place and it swings; flag `c03_4A_Main_LadderTakeDown` switches `0_TrophyInteractLadderDown` off. `GS.RUN_ON` now has `sm2145_AtticLadder`; `GS.flag_tick` repairs flag on + ladder up after 8 s.
- **Blue keycard (proven, our own 13.4 bug).** `I.menu_block` shut every item menu for 2 s (`menu_kept_shut` 1). Now only for the owner object of the machine being set. If `menu_owner_unread` is counted, the owner could not be read and the crank may open the menu again.
- **Toy axe (proven).** SelectSuccess on sm9398_ShadowPuzzle05A runs the puzzle itself. Only `Clear` is sent, when solved (`I.solve`). The stuck guard leaves a running puzzle alone.
- **Phone (replaced in 13.10).** Answered 5.5 s before it played on a far joiner's stand-in, never ended, given back after 90 s. A far player is brought over first; one who can't be moved in 20 s is left out.

## 13.8 (for v0.13 alpha 6), 19 Dec, by Claude Code

From report 20261219-044350 (joiner's file only, both on 13.6). Nothing run in the game.

- **Fps (proven).** `items.retry_tick` walked the whole scene every second (1349.7 to 1452 s, ~80 ms) for a Coin the joiner's game had not made yet. It asks for `app.Item` first now.
- **Gate bar (proven).** FSM 6581: `GimmickStart` (moves the bar) lasts an instant, so EndCheck was told and set. `GS.via_start` sets GimmickStart instead.
- **Bug report (proven).** `on_bug_button` asked only while `peer_active` (the other GAME sends positions). Asks whenever the session runs; the engine keeps the note and files until `reachable`.
- **Cabinet insects (proven).** `sm1668_InsectLocker01A` uses Em5552, not Em5540. `doorbugs` looks for both.
- **Insects on end (likely).** 51 times the copy's own action controller put 10/1000 (sitting) back over 20/200 (hover). `app.CommandActionController` is off on Em5400 copies, and `setRootAxisY` gets the host's up.
- **Insects invisible (not proven).** `recoveryAll` on take (re-used bodies), drawn checked 10 times a second; `insect_hidden` and "my game hid it (...)" say what hid them.
- **Nests (layers likely).** New `CFG.burn`, MSG 54: break state, destroyed nests by spawn id, flames (`onSlipFireStart` with its damage switched off). Fire effect calls run in `CFG.marg.jobs`.
- **Lantern scene (partly).** Held between c03e65_00 and _01; after c03e66 she is not woken and is hidden after 0.3 s. "Skipped" may have been the fps stalls too.
- Read next: `burning_and_nests`, `molded_copies` counts (`insects_reset`, `insect_hidden`, `insect_clip_fixes` should be near 0), `door_insects.counts.Em5552`, "mine is put in GimmickStart".

## 13.7 (for v0.13 alpha 5), 19 Dec, by Claude Code

Not run in the game.

- **Left hand idle with guns.** `pl0000_JointMap.jmap` (tools/pakread/jmap.py): mask 120 = chest + right arm + R_Wep, 110 = left arm + L_Wep, 125 = right fingers, 115 = left fingers. The gun pose played on layer 3 with 120 only. New slot `gunl` (layer 4, `CFG.gmot.gun_synth_left`): the same clip with 110, unless a small action with mask 110 is on.
- `rec.gun_key` was not cleared by a body rebuild, so the pose was not started again. Cleared now.
- Read: `game_motion.counts.gunl_*` and, on the player's own side, `motion_banks.small_actions.gun_pose.my_left_arm` ("0/2001 left 0/2001" = same clip on both arms; "left nothing" = the game leaves the left arm to layer 0, then 110 is a guess for that clip).

## 13.6 (for v0.13 alpha 4), 19 Dec, by Claude Code

From report 20261219-035552 (both on 13.4, boathouse Jack twice; host clock = joiner + 11.3 s). Nothing run in the game; causes read in the game's code and matched to the host's times.

- **He freezes on the joiner** (`CFG.aim.mj`). Every Em8100 goal but Follow/Discovery starts with `Goal.Base.hasTarget(true)`: target == this game's own Ethan. On the stand-in he could only follow; Tremors (last stage) waited 25 s and 13 s and began 0.1 s after he was put back on the host. Post-hooks answer hasTarget, IsTargetFront, IsAttackDirection, IsAttackBeam, isTargetBeam, isTargetGroundEnemyBeam and IsInEnemyExistAreaClimbAttack for the stand-in. Read: `enemy_aim.mutated_jack.counts` (has_target and changed should rise; errors 0). Not covered: IsSplashRay and IsTargetSupine still look at the host.
- **Fall 8.7 s early.** 13.3 went by `get_IsTremors`; the host is only thrown when `processTremors` calls `InteractEventAction.startInteract("em8100_Tremors_PL")`. That call is hooked now. If the walkway breaks with no fall told, the joiner falls then. The copy stays driven for 10 s from the fall (`enemy.n_fall_kept`).
- **Fire.** `weakCtrl` (own hits only) calls `changeBurn` and plays `em8100_Shout_PL`. changeBurn is told both ways (`a|burn|0/1`, `b`). The shout's reel is NOT played on the other player: it may move them.
- Read: `mutated_jack.log` "the fire", "he goes under", "the fall".

## 13.5 (for v0.13 alpha 4), 19 Dec, by Claude Code

From report 20261219-033302 (both on 13.4). Nothing run in the game. Host clock = joiner + 0.6 s.

- **Freeze (cause in the joiner's framework log, 03:32:25.98).** c0000005 inside `EnemyGenerator.spawn` from our `requestSpawn`: its lock was never released. Both calls now go through `CFG.marg.jobs` (`CFG.molded.spawn_later`).
- **Marguerite's insects and missing nests (cause in the host's file).** The 12.168 wake switched dead, pooled insects back on (330-403 s). `UseBugEnemysNumInfo.MaxNum` is the pool size, not a limit; 13.4's raising of it is removed. Only a living body its spawn point still holds is woken (`enemy.point_holds`, count `enemy.n_wake_refused`). A suspended one is brought back with `requestResume`, only when the joiner's own trigger tells the host (`S.serve`).
- **Nest at 0.** Dead and parked come together; parked was looked at first. Dead first now for Em551x. If a nest still stands: the host may drop it from the list before its death is sent; then tell the death by message (next free MSG 54).
- **Orientation.** `CFG.molded.warp` gives Em5 the full rotation.
- **c03e31.** Runs _01, _02, _00; now LEVEL_ONLY.
- **OPEN: the other player's left hand idle with guns.** Not started. Screenshot: shotgun held in the right hand, left arm hanging, while not aiming; aiming looks right. Gun pose clips are played on layer 1 with mask 120 only; layer 2 (mask 110) gets one only for actions. Check which arm each mask is first.
- Read next: `marguerite.insects` in the host's file should fall to 0 out after the insects die.

## 13.4 (for v0.13 alpha 3), 19 Dec, by Claude Code

From report 20261219-025214 (both on 13.2). Nothing run in the game. Test: `py -3.12 tools/lua_marg_pit.py`. Joiner clock = host + 104 s in that report.

- **Pit softlock (cause confirmed in re7.exe and both files).** `Em3100ActionController.requestDeadAction` only breaks the boards, drops her and redraws the house while `Em3100Think.CurrentThinkType` is 4 (BugHole). The host's scene was played for the joiner's sake and the step that sets it never ran, so she stayed type 6 (patrol) at 1 HP. `CFG.marg`: after c03e61_00 (or 25 s after InsectFallEventLineOn) a type other than 4/5 gets `Em3100Order.setThinkState(BugHole)`; a death outside it is asked for again as the pit's; `enemy.die_here` sets the type on the joiner's copy. `J.house_tick` now covers her fight too. Report key `marguerite`.
- **Door scene.** The host's aim code gave her the joiner as target mid-scene (3571.6): blocked during any scene of either player and 3 s after. The joiner's copy waits until the other player's same scene is over (6 s at most).
- **Insect limit (probable cause, not proven).** `AIBugEnemyCommonBoard` counts are in `marguerite.insects`; room is made at the limit.
- **Insects.** Wings are an effect started only by GroundToFly: asked for from the host's clip (`CFG.molded.wings`). `keep_playing` logs a clip that does not run (`insect_clip_fixes`). Em5520 keeps its own AI on a copy (its Think flies the insects). Nests are not hidden when the host stops listing them; the host's wake also draws. Em5* copies follow the host's health.
- **Door insects.** `CFG.doorbugs`, MSG 53 (next free 54), key `door_insects`. The insects that crawl on Ethan are not shown on the other body, only his sweeping clip.
- **Flame.** Its objects are remade after a load (`jet_remade`); the sound is restarted when the right loudness changes (`jet_regain`). Both causes are read from the code and counts, not seen.
- **Crank.** Its machine begins in InventorySelect: `InventoryItemSelect.start` is skipped for 2 s when applied for the other player (`menu_kept_shut`).

## 13.3 (for v0.13 alpha 3), 19 Dec, by Claude Code

From report 20261219-021319 (both on 13.2; the joiner's clock is 104 s ahead) and 4 screenshots. It also confirms 13.2: both players burst eyes with no crash, and 12.178: the joiner's 69 hits and last blow on chainsaw Jack counted. **Not run in the game.**

- **Boathouse fall** (`CFG.mjack`): goals do not run on a copy, so the joiner never got the event `em8100_Tremors_PL`. The host polls `get_IsTremors` and sends `a|fall|0`; the joiner is put on `TremorsPLBlowPoint` and calls `InteractEventAction.startInteract` inside doUpdate. 6 s later, at a quiet moment, a joiner over 6 m (or 1.5 m in height) away is teleported. Read: `mutated_jack.log` "the fall".
- **Ship wheel and chainsaw door** (`CFG.intr`): sm1858_InteractSendFsm and InteractSendFsm_Cut were "skipped: door"; now in SCRIPTED and NEAR_PART, so the press plays on the stand-in. The cut press waits up to 600 s and at any distance. 30 s after it was made here, a ChainSaw still in the bag is removed (`X.chainsaw_tick`), never before the door was pressed here.
- **Chainsaw Jack's burst** (`CFG.jackdo`, `CFG.jackvis`): 12.163 hid the whole body at deadBomb; the host's torn body stays 12.7 s. Now mesh part 2 on, 3 off, hidden when the host's "." is. Also: getPartsEnable was looked up with UInt32 (it is UInt64), so every mesh-part mask ever sent was 0. If he looks wrong at other times, suspect the masks, which work for the first time.
- **Body bags** (new `CFG.bags`, MSG 52): hook on ChainHelper.setChainImpulseForce, told with the bag's place, made on the same bag inside doUpdate. Read: `body_bags` (guessed > 0 = the vec3 arguments could not be read).
- **Gun pose**: the pose was let go after 12 s without firing while the gun stayed in the hand (525 of 1,136 s). It is kept while the weapon's own hold pose plays, and for 4 s between a shot and the next "gun" event.
- **Recoil**: a clip started again was never told. The "act" / "actb" events end in `x<n>` now, raised when the clip's frame goes back; arms are read every 0.08 s around a shot or arm action. Read: act_again / act2_again.
- **Gun parts** (new `CFG.gpart`, MSG 51, 12 a second at most): the gun's place relative to R_Hand, its moved joints and mesh parts go from the real gun to the copy. Read: `gun_parts.my_guns` (which joints moved). If no joint moves during a reload, the magazine is a separate object: look at the children of the player then.
- Tests: `py -3.12 tools/lua_mjack_eyes.py` (now with the fall), `tools/lua_jack_hits.py`.

## 13.2 (v0.13 alpha 2), 19 Dec, by Claude Code

From report 20261219-012135 plus the framework log and dump on the joiner's PC. The owner: "crash when the host broke jacks eye, the joiner broke the hosts arm eye without issues though". **Not run in the game.**

- **Joiner crash, boathouse Jack**: `CFG.mjack` copied the host's burst eye with setWeakDamage; inside it requestEffect -> createEffectAutoDestroy -> List.Add hit an access violation (caught by the framework), and the game died in its clean-up of short-lived objects. The call was made from the script's frame, outside a running game method. That the game's depth counter going back to 0 in a nested call frees the effect being built is read from the machine code, not proven. The call dates from 12.155.
- The joiner's copy no longer calls it (`M.burst_copy`: Health 0, IsWeakLostEnd, setWeakParts; **no splash effect**). The host's burst for the joiner's hits (requestLargeDamage, same function inside) and the walkway break run from a hook on GameManager.doUpdate (`M.step`, `M.inside`); without it they wait.
- **General rule**: do not call a game function that makes effects or objects from the script's frame; do it inside a game method.
- Read next: `mutated_jack` -> in_the_games_update (must be true), copy_bursts, eye_bursts, gave_up, waiting.
- `tools/cdump.py` (outside the repo, C:/Mods/re7mpresources/tools) reads reframework_crash.dmp; re2_framework_log.txt has the first exception's stack. Both are only on the PC that crashed.
- Test: `py -3.12 tools/lua_mjack_eyes.py`.

## 13.1 (v0.13 alpha 2), 19 Dec, by Claude Code

From report 20261219-011915 (both on v0.13 alpha 1; the joiner's clock is 74.6 s ahead). The owner: "the host loaded and it is frozen after jumping me here". Not caused by 12.178. **Not run in the game.**

- **Build numbers**: v0.13 uses 13.x (the owner: 12.x was v0.12). `release_alpha.py` refuses a build that does not fit the release, and a bump to a new release starts at X.1.
- **Frozen on Zoe at the cell**: the host started c03e50_01; the joiner's game had not started the sequence, so `seq_decide` played c03e50_00 by hand. It never ended (80 s), and the host's event end and c03e50_03 waited for it. The real order is 10, 01, 02, 00, 03, and each has its own starter object in the level that ends it and moves c03_5_MainFlow on. Report 005754 (v0.12) has the same hang on the host with c03e51_00. `CFG.story.LEVEL_ONLY` (c03e50, c03e51): never played by hand, the player is only moved there, 5 s after the last move at the soonest (was 15: the move was refused because of a 4 m step).
- **204 story flags of the joiner switched off**: the host's TITLE SCREEN counted as a finished load and its 5 flags went out as the master list. Nothing is sent from the title now (IsTitleDisp or chapter 3); the list waits for a loaded game.
- Read next: "only the level may start this one", "moved you N m ... c03e50_01" followed by "I started the cutscene c03e50_01"; "my flags are not sent from the title screen". If other scenes hang after "played X here", look for a starter of their own in the level and add their group to LEVEL_ONLY.

## 12.178 (v0.13 alpha 1), 19 Dec, by Claude Code

The owner: "we need it to a point where both players are doing damage and contributing" (chainsaw Jack and boathouse Jack). The start, the end and the stages are untouched. **Not run in the game.**

- **Chainsaw Jack on his feet (Em8000)**: he loses no health from anyone then; each hit is taken off five "Large" totals (upper body 800, lower body 700, head 600, whole body 1100, bubble 350, from Em8000ResistParameter.user) and the one that empties drops him to his knees, which opens the bubble. The joiner's hits never reached them. Now the joiner's copy is asked what its real hit is worth (`applyResistParts`, inside the addDamageCore hook, `CFG.jackdo.my_hit`) and "hit|part|side|stun|group|amounts" goes over message 45; the host takes it off the same totals (`their_hit`) and gives the game's own knee-down command (ActionCode 32, type 4 with scissors, else 10) when the game's conditions allow it (`fall_why`, `fall_tick`, 4 s of tries).
- **On his knees**: the host asks the bubble itself whether it takes damage (`bubble_takes`), the joiner's damage also counts in DamageCount / DamageNumCount (what makes him get up), and the joiner can land the last blow (`last_blow`: only when the bubble's own get_IsEnableDie says yes, health 0 + requestDeadAction(); if his death has not started after 3 s he gets 1 health back and the host's blow ends it).
- **Both Jacks**: the joiner's health drop on its copy also counts without a fresh swing when a hit record of its own is under 0.6 s old (a running chainsaw).
- **Boathouse Jack (Em8100)**: the blow that bursts an eye was refused while "a cutscene is playing" and given up after 12 s; that fight may run as an event. It now uses the same rule as every other hit since 12.170 (`HIT.quiet_why`, shared). That this was the cause is suspected, not proven by a file.
- **Safety**: no damage call and no made-up hit record on either Jack (crashed the host in 12.7, 12.97, 12.152). Each new call is switched off for the session after its first error: `fall_off`, `last_blow_off`, `ask_off` in the debug file.
- **Read next, `jack_does` in both files**: joiner "my hit N: ... off his totals"; "not known" every time means the copy has no totals and the host works it out from the stun (`worked_out`). Host "the joiner's hit N ... his totals are now", then "he is on his knees from the joiner's hits" or "he did not drop within 4 s: <why>"; `bubble_counted`, "the joiner's last blow". Boathouse: `mutated_jack` counts eye_hits / eye_bursts / gave_up.
- Only the host needs to be new for the bubble and the eyes; both do for the knee-down.
- Test: `py -3.12 tools/lua_jack_hits.py` (both games against a mock).

## 12.177 (v0.12 STABLE), 19 Dec, by Claude Code

The owner played the main game start to finish and asked for v0.12 stable, with v0.13 alphas as the playground for polishing.

- **The cutscene freeze is off** (`CFG.pnote.SCENE_FREEZE = false`): both 12.170's hold (their scene must end first) and 12.173's (they must be moved here first). The queue without a freeze (`CFG.story.after_scene`) stays, and so do the "s|" notes. Watch for the ending scenes (c04e80_xx) getting a scene apart again. **Not run in the game.**
- **Stable releases go through the same workflow** (ALPHA "0": tag beta12, title v0.12, marked latest). They carry the launcher twice, also as `re7mp.exe`: v0.11's `choose_asset` only knows that name.
- **Updater:** an alpha exe that is not on the alpha channel compared 0.12 with 0.12 and said "up to date" when v0.12 came out. Fixed from here on (`check_for_update(..., current_alpha)`), but alpha 127 and older have the old check. Tests: `test_stable_and_next_alpha`.
- **Next:** the first polish build is `py -3.12 tools/release_alpha.py bump 1 --release 0.13` (script, version.hpp, README, pins), then notes under `## v0.13 alpha 1`. Tag `beta12` is the fallback.

## 12.176 (alpha 127), 18 Dec, by Claude Code

The owner: "make the boss bar a separate toggle in the exe so people get the choice". New launcher box `IDC_BOSSBAR` (ini `boss_bar`, default on), written to `re7mp_bossbar.json` (`{"boss_bar":true,"seq":N}`) by the same code as the health bars box (`BarSwitch` in `health_bars.hpp`). The script reads it in `CFG.hpb.update_boss` and sets `CFG.pool.bar`. As with the other box, the file is applied again at every game start, over the remembered panel choice. **Not run in the game.**

- The launcher was built with MSVC and opened (layout fine). The C++ tests had 2 failures in each of two full runs on Windows, different ones each time (lines 383 and 1154, then 607 and 853), none in the health bar checks; they look like timing.

## 12.175 (alpha 126), 18 Dec, by Claude Code

A player's report: "Health bars above enemies" off, but "Em3100 HP 1500/1500 - Marguerite Baker" stays. `CFG.hpb.on` only gated the bars (`CFG.hpb.draw`); the tag is drawn by `draw_enemies` (joiner only). It now needs `CFG.hpb.on` too, except in the debug views (`enemy.show_boxes`, parked objects). The boss bar at the top (`CFG.pool.bar`) is still its own switch. **Not run in the game.**

- Tests: the tag checks are in `tools/lua_smoke_1204.lua`. That file stops at line 114 before reaching them (already so in 12.174): `health(env)`, the debug file's `health` part, is nil there now. The tag checks passed in a temporary copy without those sections.

## 12.174 (alpha 125), 18 Dec, by Claude Code

From report 20261218-054750 (both on 12.172 = alpha 124): the joiner's Em8940 was still taken over at 698.1 and played the host's clips. **`CFG.flow.mine_ch` is the chapter NUMBER** (GameManager._CurrentChapter, 6 in Chapter4), not "Chapter4": `enemy.own_run` never passed, and neither did the 12.169 "Em2000 in Chapter4 stays on the host" aim rule. Em8940/Em8910 now own-run with no chapter test (they only exist in this fight); `enemy.in_ch4()` (6 or "Chapter4") is used for the Em2000 rule. `CFG.eanim.step` only runs on driven copies, so letting go of the driving also stops the clips. **Not run in the game.**

## 12.173 (alpha 125), 18 Dec, by Claude Code

From report 20261218-054044 (both on 12.172). **Not run in the game.**

- **Guest-house stairs missing for the host (softlock)**: the host's story-step copy ran c04_3_Main 30 at 270.0 and 40 at 271.5. Step 30 is `30_KaidanGimmickActive` (Fsm_KaidanGimmickActive: Gimmick_Open -> GoDown, the stairs' GoDownAnime, then a check it ended); step 40 cut it off. `CFG.match` now waits `M.STEP_GAP_S` (12 s) after running a step of a part before running its next (`M.ran_at`). Step 50 runs the same gimmick again.
- **Stand-in range**: `CFG.intr.NEAR_APPLY_M` 6 -> 50.
- **Every shared cutscene is held** (owner: "freeze the other players game until the player is in the same position"): `scene_hold_start` holds for every told, non-env scene in the same chapter, not only while the other is in one. Move mode (`H.waited` false) lets go when their "s|" names the held scene, or after `MOVE_HOLD_S` (10 s). A game also reports "s|1|id" for any scene it started within 15 s (not only scripted moves), and a held game sends "s|0|<held id>", so two games holding the same scene let each other go at once.

## 12.172 (alpha 124), 18 Dec, by Claude Code

The owner chose "each game runs its own Eveline" (option 1 of the 12.171 note). **Not run in the game.**

- `enemy.OWN_RUN` (em8940, em8910) in Chapter4: the joiner's copies are let go (their own AI, phases, tentacles, grabs on the joiner's Ethan) and never driven (`enemy.own_run_step`, before the move in the joiner's driver). Their health follows the host's **downwards only**, after a 2 s gap, never under 1, through `CFG.pool.write`, marked in `HIT.R.wrote` so the drop is not sent back as a joiner hit. Raising is left to the game's own phase change.
- Host: Em8940/Em8910 in Chapter4 always aim at the host (the 12.169 Em2000 rule), so the stand-in is not grabbed or hit by them.
- Watch in the next file: "my game runs its own" and "my own one had X, the host's Y" lines; whether a written 1 ends the joiner's phase or needs one more shot; a double phase if the joiner's own shots end a phase first.

## 12.171 (alpha 124), 18 Dec, by Claude Code

From report 20261218-051718 (both on 12.170). The joiner's clock is ~19.5 s ahead of the host's. **Not run in the game.**

- **c04e80_01 seen three times**: the host's c04e80_01 was held by the scene hold the full 30 s, because the joiner was "in a scene", but that scene was c04e80_01 itself (forced for the host). "s|1|<scene id>" now says which scene (newest of `running_here`); the hold lets go when they watch the held scene.
- **The joiner's own replay** (736.8): at 707.6 the story-point copy ran c04_3_Main sendNo(100), the step that starts c04e80_01, which had already been forced there. `CFG.story.replay_guard` (set on a forced non-env scene, cleared when my game starts its own) makes the first step copied within `M.REPLAY_S` (120 s) after it be written (setProgressiveNo), not run (`match.n.replay_kept`). Risk: if that step does more than start the scene, that part is skipped; watch for a stall after a forced scene.
- **Eveline (done in 12.172):** The joiner's Em8940 copy plays the host's clips, so its own phase changes and its own finale grab (bank 40/2000 on the joiner, clip 41/1000 on the host) never happen; the tentacles (Em8910_n1-5) have no health field. Waiting on the owner: each game runs its own Eveline with health copied, or keep the copy.

## 12.170 (alpha 123), 18 Dec, by Claude Code

From report 20261218-044733 (both PCs on 12.168 = alpha 121), the final Eveline fight (Em8940). **Not run in the game.**

- **Joiner damage on Eveline never applied**: the host's file has all five of the joiner's hits as "not now (a cutscene is playing)". The fight runs inside a running event (c04e65_00 stays in RunningEventControllers), so the 12.97 cutscene gate in the hit apply held every hit. A running scene no longer holds a hit when the host shot within 15 s, or the host's Ethan is not in a scripted move (`CFG.jack.mine`) and the scene has run 8 s (`HIT.n_fight_event`). Grabs, loads and a scene that just started still hold it.
- **Scenes a step apart** (c04e80_00 / 01 / 04, c04e81_00, c04e65_00): the joiner started c04e80_04 while the host still watched c04e80_00 (forced for the joiner); it was dropped and the games stayed a scene apart. Two parts:
  - `CFG.story.after_scene`: a forced scene refused because a cutscene plays here, while my Ethan is in a scripted move, waits (90 s at most) and is asked for again when my scene ends.
  - The scene hold (`CFG.pnote.scene_hold_start`, `other_in_scene`): pause-note message kind 38 also carries "s|1"/"s|0" (my Ethan in a scripted move). A shared scene I start while they are in one freezes my game (GlobalSpeed 0, the pause freeze) until they are out, 30 s at most; I say "s|0" while held, so two games holding each other let go at once. Ends on a load, my menu, or them leaving.
  - Both games need 12.170; an older one ignores "s|".

## 12.169 (alpha 122), 18 Dec, by Claude Code

From report 20261218-043103 and the host's crash files. **Both PCs were still on 12.166 (alpha 119)**: the session began ~03:48, before alpha 120 came out, so none of 12.167/12.168 was loaded (the lift button, the Molded loop and the sleeping Molded are fixed in 12.168). **Not run in the game.**

- **Host crash** ~2568: the joiner started c04e35_00 at the mine's end (em2100 in its clips), the host played it at 2530.7, and at 2535.0 "Em2000 goes for <a player>"; this Em2000 has no bank 0 of its own (an event body). lastcall "clean": the crash was in the game. As for chainsaw Jack (12.130), Em2000 in Chapter4 now stays on the host (`A.n.event_jack_kept`). Not proven to be the cause; read the next host file at that point.
- **Shot bombs**: both files only ever told "Wait -> WireHit". A shot hits WireTrap.CoreHitController and runs Explosion -> Broken between two 0.1 s looks; Wait -> Broken counts now.
- **Em4200_Big / Em4200_Small** (the two big Molded): `CFG.mold.add` took only a bare Em####, so they never got `_<spawn id>` and were never copied. A name with a word after the family is taken under its family.
- **Boards / D-series box**: `movebarrier` (sm1897_MoveBarrier01A_GimmickOpen) and `recipebox` (sm1843_RecipeBox InteractSendFsm_ScanOpen) added to `CFG.intr.ALLOW` (stand-in by default).

## 12.168 (alpha 121), 18 Dec, by Claude Code

From report 20261218-040453 (both on 12.166 = alpha 119; the joiner's full REFramework log read too). **Not run in the game.**

- **Retry did nothing**: no "retry:" line in either file. The F2 reload at 140-144 set `shared_at`, and the pause-menu Retries after it (pause notes 151.6 / 164.8) fell inside the 30 s `ECHO_S`, silently. Now only the ONE restart a shared reload causes is skipped (`expect_until`), every call is written, the receiver checks a load starts within `CHECK_S` (else the F2 game over), a game frozen for the other's pause is let go first (`CFG.retry.thaw`), a retry heard during a load waits for it (`pending_at`), and `BirthdayTransitionController.requestBirthdayRestart` counts too.
- **Lift button not pressed**: the press was "played on the stand-in body: 7 player part(s)", so the lift's event ran for the stand-in. `X.OWN_PRESS_NAMES` (the four lift names) are pressed by my own player, as the garage shutter.
- **Molded invisible / unsynced**: (1) the game empties a spawn point's `EnemyInstance` ~1 s after its Molded is out; `M.drive` read that as "another body", let go, `M.ask` forced `requestSpawn` (a NullReferenceException in the game every 4 s), took it again: 22 swaps, 57 releases. An empty field now keeps a body that is still there (`kept_empty`). (2) "parked (the host no longer sends it)" 35 times: the host's game puts a Molded to sleep when the HOST is far, though the joiner stands next to it. `inactive_flags` (host) wakes it while the joiner is within `enemy.WAKE_FOR_JOINER_M` (20 m).
- **Mia's knife swing**: `CFG.mbank.update` returned when `motion_of_player` (Ethan only) gave nothing, so no act/actb/mol event ever went out for Mia. Her layers 1-7 are read from her Motion now (`not_ethan_reads`); layer 0 learning stays Ethan's. Her clip ids are assumed to be the player set's (her scripted clips carry the pl0000 tag); if the swing plays a wrong clip, read `act_seen`.
- Joiner damage on the host works (9 of 9 applied).
- **Box weapons** (the owner: "grenade launcher was put in the box and not synced"): weapons were skipped since 12.86. Now a weapon goes with its gun data (`X.gun_text`: IsValid / BulletItemID / BulletInfoList BulletItemID*LoadNum, "GrenadeLauncher:+1@1/63/63*1") and the other game builds a WeaponGunSaveData (`X.gun_build`) for `ItemBoxData.addItem(id, 1, data)`. Handguns and knives stay each player's own (`items.is_personal`). Removal uses the usual removeItem. Both players need 12.168: an older sender sends no gun data and the weapon is not added.

## 12.167 (alpha 120), 18 Dec, by Claude Code

The owner's bug list (Google Doc, open issues only), softlock-risk items. **Not run in the game.**

- **Pause lets you move**: the host's 12.163 file: the joiner's pause at 231.1 reached the interaction lock (`CFG.mlock.other` = PauseMenuGUI) but `CFG.pnote` never froze the host. `freeze_tick` now freezes on either signal; the cap check no longer treats nil == nil as "capped".
- **Ship lift door**: covered by 12.164's lift buttons (both lifts move together); the lift also has its own climb-out (Fsm_InteractClimb, the ceiling hatch the lug wrench opens, shared by item use). Left until a test says otherwise.
- **Lucas wire bombs / cake bomb**: code from 12.155 works in the mine (bombs told both ways in the 12.163 files); the host's missing mine bombs were the story skip fixed in 12.166.
- **Ship monitor that froze controls, ship computer, Lucas fire room**: never used in any file on hand; the interaction log will name them in the next report that reaches them.

## 12.166 (alpha 119), 18 Dec, by Claude Code

The owner chose "retry together". **Not run in the game.**

- `CFG.retry` hooks `app.OtherRestartControl.requestRestart` (the end of both the pause menu's Retry and the game over's Continue, found with callq). My call sends "go" (kind 50); the other game calls `requestRestart` itself (`self_call` so it is not told back), falling back to `RE7.kill_local_player` (the F2 route) if the call throws. `ECHO_S` 30 s guards against bouncing; the F2 reload sets `shared_at` too. Each game loads its OWN last checkpoint (RE7 cannot load the other's).
- For `QUIET_S` (90 s) after a shared retry, a story part that falls has no 30 s re-pull (`F.changed`): it follows only when the other player's number rises. This is what skipped the host's mine bombs / lake water / Eveline's ringing in the 12.163 files.
- Read `retry_together` (hooked, counts, lines) in both files after the first retry; "the restart call failed" means the direct call does not work outside the menu.

## 12.165 (alpha 119), 18 Dec, by Claude Code

- **The other player's inventory opened** at the lug wrench nut (sm2382_Nut01A_Open), the lift's fuse slot (InteractSendFsm_FuseSet) and the cable box (sm2391_MedicalEquipmentShelf01B_CodeSet): those presses were "shared as a button" and only open the item menu. They are in `X.NO_MESSAGE` now; the item going in is still shared by the item use sync.
- **Found, not fixed: the host's mine had no tripwire bombs** (`tripwire_bombs` seen 0 on the host, 5 on the joiner). The host's c04_2_MainFlow was pushed 100 -> 300 by `sendNo` after the retry, which skips what the steps between set up. The missing lake water (floating fish) and the leftover Eveline ringing are likely the same. Needs a retry design decision from the owner.
- Infinite ammo's id is `UnlimitedAmmo` (item box line). Cameras, monitors and the radio left no interaction line in either file: their names are still unknown.

## 12.164 (alpha 118), 18 Dec, by Claude Code

The owner's reports 20261218-031408 and -031719 (ship and salt mine, both PCs on 12.163). **Read in the files and the game's code, not run in the game.**

- **Softlock after a retry ("the chapter pull won't let him keep going")**. The host retried twice; each time c04_2_MainFlow fell to 100 and the story matching pushed it to 300 30 s later. After the second retry no cutscene played (black 25 s, fade watchdog, stuck guard), and the after-load check (`CFG.loadcheck`) sat in "a story pass is already running" for 288 s: the automatic matching (M.on) is always on and GIVE_UP_S skips the story phase. Now the automatic matching counts as the pass, the parts are re-read each tick, and the check ends at level or STORY_MAX_S. The softlock itself came after both reports, so its last step is not in the files.
- **No far automatic warp after a load**: `tp_tick` moves only within `AUTO_MAX_M` 60 m / `AUTO_MAX_DY` 12 m (the mine is 150 m and 40 m down from the deck, streamed in by the lift); farther it says so (`load_check.counts.tp_far`). F4 is unchanged.
- **Chapter follow can't loop**: `CFG.chap.auto_go` / `looping`: at most 2 automatic jumps to one chapter in 10 min (the host follow, the joiner follow and the load check's jump).
- **Joiner's damage on Molded never reached the host**: `HIT.rec_tick` read only `enemy.driven`; Molded copies are in `CFG.molded.copies`. They are read too now. Read `enemy_hits.records.n.sent` / `by_health` on the joiner.
- **Invisible Molded in the mine**: bodies killed on the joiner (4818) were taken again after the host's retry (5069) while still dead here. `CFG.molded.take` heals a dead body (`DamageController.recoveryHealthAll`) first; read "this game's body was dead" and `molded_copies.counts.healed`.
- **Item use**: a named key on a "KeyLock" (CabinKey on the captain's locker) is shared now, and fuses / fuse boxes (sm9247_FuseBox02A_OnOff) are no longer treated as door keys. `EvCable` pickup is shared (SHARE_NAMES).
- **Lifts**: the ship lift's switches/panel and the salt mine lift's switches are in `X.BRING_NAMES`: the other player is taken to the presser, then the button is pressed in their game.
- Not done (need a game look): lug wrench / lift fuse opening the inventory on the other PC, cameras and radio on the ship, Mia's knife swing and block legs, assault rifle pose, second arm idling with two-handed weapons, Eveline's ringing on the host in the hive cutscene, the water missing on the host, the mine bombs missing on the host, infinite ammo drop (key items are never made for the ground since 10.12).

## 12.163 (alpha 117), 18 Dec, by Claude Code

The owner's report 20261218-005307 (chainsaw Jack, both PCs still on 12.161). **Read in the files and the game's code, not run in the game.**

- **His scissors invisible on the joiner** (`J.run` mode 3, `J.under_him`). The room's scissors were listed before `equipWeapon_Scissor` and hidden after it; that call moves the room's "Scissors" object into his hand, so the pair he held was hidden (4961.4). A prop under him at hide time is left drawn, and his equipped weapon is drawn.
- **The chainsaw could not be taken on the joiner (red F)**. Its pickup is `ChainsawInteract` (app.InteractWeapon) on his action controller, switched on by his own late update (`lateUpdateProcess_Em8000_PlayerChainsaw` > `activatePlayerChainsawInteract`), which a copy does not run. At mode 3 the joiner now calls `tryGetPlayerChainsaw`, `activatePlayerChainsawInteract` and switches the interaction on. Read `jack_does.log` "the chainsaw's pickup: ...".
- **The centre pillars did not break on the joiner**. His attack action calls `app.Brokenpillar.requestBreak`; the host hooks it and sends "pillar|<x*1000+z>" (each rounded + 500); the joiner breaks its own pillar within 3 m of it. Read "the pillar at ...".
- **His death only half shown on the joiner**: after `deadBomb` the host still listed him alive (920) for 12 s and the copy was drawn again until 5137.7. His body is now kept hidden for `J.BURST_HIDE_S` (60 s) after the burst (`jack_does.counts.burst_hidden`).
- **The dog head cutscene twice (host)**: the joiner's word for the timeline vfx_clp_bh7_chapter3-2_00_tml was set on the host after its own c03e21_00 had played it (PlayStamp back to false), which restarted the scene (4401.7). A timeline this game played in the last `GT.MINE_KEEP_S` (600 s) is no longer set for the other player (`saved_timelines.counts.mine_already`).

## 12.162 (alpha 116), 18 Dec, by Claude Code

The owner's 13-item list with reports 20261218-003031 and -003350 (both PCs on 12.161). **Read in the files and the game's code, not run in the game.** Fixed:

- **Morgue tray puzzle dead after a game over** (`FG.forget_after_load`). The tray puzzle was solved (c03_2_Main_OpenTrayInWorkshopKey, 3502.5), both died (3781.5), and the host's "master" flag list after the load still had the flag: a flag that is on is only read again every RECHECK_S (15 s), so the list came from values cached before the game over. The joiner switched it on, its story went 400 -> 500 and pulled the host's along, and the puzzle (step 400) was over while its trays were shut: no workshop key. Now the first frame of a load drops every cached flag value, the first look is redone before a list goes out, and anything heard or queued before the load is dropped. Read `story_flags.counts.load_forgets`.
- **Molded not coming out for the joiner after a death or a retry** (`CFG.molded.update`). The list of Molded that died here (`dead_ids`, "not brought out again in this scene") was only cleared by a load while a copy was out. Both reports: b4c531c2c8ef, 57f1b57b48f2, f9a11611fbe0 were killed before the retry, the host had them out again, the joiner never took a copy. Now every load clears it. This may also explain the invisible Molded (a pooled body the joiner had hidden as a dead copy, never taken again); **check** in the next report whether any still are.
- **Lockpick locks opening with no lockpick** (`X.lock_verify`). The first press (it only opens the item menu) was told and the other game's lock set to SelectSuccess. Every "keypick" lock now waits for this game's own lock machine to open, as the pantry hatch did since 12.147; an Open_End state counts as open too. Read `button_sync` for "opened here (...)" / "tried here, not opened".
- **Shadow puzzle opening for the joiner while the host turned the piece** (`I.watch_tick`). Placing the piece leaves the machine in SelectSuccess_End (the turning); the joiner's copy was pushed to Open after 8 s (2613.1, 2696.2, 2757.8, once per try). A shadow puzzle is now pushed on only once c03_2_Main_SolvePazzle is on here, watched for up to 900 s.
- **Marguerite's lines upstairs** (`V.say`). Em6100 (her voice) said 5 lines on the host, all "not my copy now, left to my own game" on the joiner, which never said them. A told line whose enemy is not a copy is now said from the joiner's own object of that name, if its game did not say the line itself (its own lines are now remembered too). Read `enemy_speech.counts.own_body`.

Not fixed, with what is known:

- **Mia's music after the axe fight (joiner).** The host's Mia died (1282.9, clip 45/5110), the joiner got FinishLastBattle and "fight over" (1297.2), but its Mia copy is "left to the game's own story". Her music is wwise BGM (TRIGGER_SND_EVENTLIST_BGM_EM2000 / CHP1 SND_MOT_BGM_*); the stop seems to come from her death action, which never runs on a copy. Needs a probe of what the host's game calls when the music stops.
- **Shotgun statue.** The logs only show the host taking and putting back Shotgun_M37 twice; the joiner's statue followed each time. No second pickup is logged, and the state a "take" leaves the statue in is not known yet.
- **Jack footsteps after the phone, the car hijack (Jack unseen, no fire, crawl pose when grabbed, not charred), the leg-cut clip during a cutscene, enemies not triggering for both:** no clear cause in these files; parked as polish per the priorities, except the triggers, which the Molded fix above partly covers.

## 12.161 (alpha 115), 17 Dec, by Claude Code

The owner: enemies' clips play on the joiner but their voice is often missing (Mia's stair throw, Jack's taunts); the other player's weapons sound close when far away. **Read in the game's code, simulated in a stand-in, not run in the game.**

- **Speech** (`CFG.speech`, message 49). Every spoken line is one call, `app.MessageSystem.drawMessage`, made by the enemy's actions, goals and Think. Those are off on a copy, so only lines written into a clip (`app.SequenceController`) were heard. The game that runs the enemy tells the line, the other one makes the same call with its copy (voice, face, subtitle). Works both ways for handed-over enemies. Read `enemy_speech`: `told` in one file, `said` in the other; `refused` = the game would not start it; `late_doubles` = a clip said the same line again after us.
- Lines farther than 45 m from the player are not said (subtitles would show).
- **Clip sounds** (grunts, swings, steps) are marks on the clip's frames. Copies began a clip a few frames in and skipped the first marks. Up to 6 frames late now starts at 0 (`enemy_clips.counts.from_start`). **Watch** for copies looking slightly behind.
- **Weapon loudness** (`S.gain`, `S.quieter`): the shot was at the right place, but fading was left to RE7 alone. Full up to 12 m, then (12/d)^1.3, floors count triple, set through `via.wwise.RequestInfo.Volume`. Read `weapon_sound.loudness`: `games_own_value` should be 1; `cannot` = it was not applied. That the cause is the unloaded area is the owner's idea and fits, but is not proven. If far shots are now too quiet in the open, raise `S.NEAR_M`.

## 12.160 (alpha 114), 17 Dec, by Claude Code

The owner saw alpha 113's list: all 11 copied saves there, but no names, every date the moment of the copy, and no CO-OP SAVES line. The owner saw the names and dates in the game (18:38); the line about file numbers below was corrected after that and has not been seen yet.

- **Names:** left of the slot number, small, in the game's own text (`<SIZE n>`; the engine's text parser knows SIZE, COLOR, FONT, RUBY...). `V.label_row` in the script, after `app.SaveMenu.selecteionChanged`. **Read `save_folder.labels` in the report first:** `row1`..`row3` say which texts a row has, where, how big, how aligned; `error`, `named`, `dated`.
- **The number on the screen is not the number of the file.** RE7 counts the rows it shows: without data009, the save of data010 is number 9. The first try used the screen number, so row 9 had no name and 10 and 11 had the neighbour's date. `SaveMenu.getSaveFileDetail(ListIndex)`, `get_Slot`, gives the file.
- The launcher writes `re7mp_coop_labels.json` (slot, name, real time). `carry_partners` finds the name of a copied save in the old list by its content; alpha 112 and 113 did not carry it over.
- **Dates:** RE7 shows the time Steam was given the file, so "dates unchanged" in the 12.159 notes was true for the files only. The script puts the file's own time there, in the order (day or month first) it can tell from the list itself; if it cannot tell, it leaves the date.
- **CO-OP SAVES line:** 12.159's extra question did not help either. Now the save menu object is asked (`MenuManager._SaveMenu`, `get_IsOpen`).

## 12.159 (alpha 113), 17 Dec, by Claude Code

**The owner's first try of alpha 112: the folder switch worked, but the 11 copied saves were not in the Load screen.** RE7 does not look in the folder: it asks Steam (ISteamRemoteStorage) which files there are, and Steam listed only the files RE7 had written itself.

- Copied saves are now written through Steam: `steam_list_saves` (steam_dyn_win.cpp), run as RE7 by a short second copy of the launcher (`--list-saves`), because the launcher's own connection is app 480. After a copy, and at Start whenever a file is missing from `remotecache.vdf` (`saves_steam_misses`), so a folder made by alpha 112 is repaired. Only for the folder and the account Steam itself is using. The launcher then waits until Steam no longer says RE7 is running (about 2 s).
- Tried on the owner's real folder: 24 files added, all 27 listed, content and dates unchanged, single-player folder unchanged. **Not yet seen in the Load screen itself.**
- The CO-OP SAVES line did not show in the title screen's Load list: SaveDataManager's two answers stay false there. MenuManager.isOpenSaveMenuGUI is asked too. `save_folder.menu_seen_by` says which one answered. Not seen in the game yet.

## 12.158 (alpha 112), 17 Dec, by Claude Code

Co-op saves in their own folder (design: `docs/superpowers/specs/2026-12-17-coop-saves-design.md`). **The folder setting itself was tried in the game by the owner; the finished feature was not.** The C++ tests pass, the script was tried in a stand-in, and the launcher was clicked through on a made-up save folder.

- The script sets `SaveService.SaveMountPath` to `./win64_save_coop` as it loads (`CFG.savedir`, near the top), only when `re7mp_saveset.json` says so (at most 60 s old) and RE7 has listed no saves yet. Read `save_folder` in the report: `state`, `why`, `saves_listed_then`, `tries`. **Read this first:** `failed` with "RE7 had already read its saves" means the script loaded too late.
- `SaveDirectoryPath` is a placeholder on PC ("SAVESERVICE-LINE-0-") and cannot be set. Changing the folder in mid-game leaves the old list in the Load screen.
- Swapping files does not work: Steam Cloud downloads missing saves again before RE7 starts. It does upload the co-op folder (its log, 17:30:48).
- Launcher: `coop_folder.cpp` (copies only), `choose_coop_folder` in gui_win.cpp, "Co-op saves..." window. Notes of who a save was made with: `re7mp_coop_folder_<account>.json`. `re7mp_coop_saves.json` is left as it was.
- The launcher missed the first save on a fresh install (`re7mp_saved.json` appearing did not count as a change). Fixed.
- **The C++ tests had been crashing unseen in every release** (the workflow threw the result away). Outdated tests repaired; a failing test stops a release now, after three tries, because a few tests measure time.
- Not covered: the same Steam account on a second PC, where the first-time window can come before Steam has brought the co-op saves of the first PC.

## 12.157 (alpha 111), 17 Dec, by Claude Code

The owner's list: name tag, coin flip, a smaller main script. **Syntax-checked, loaded and drawn in a stand-in for the game, the launcher built with Visual Studio; nothing run in the game and the launcher window not opened.**

- Name tag: a colour instead of "HP %" (`state.tag_extra`): red down, orange 35 and below, yellow under 65, green from 65. " (host)" after the host's name. It still shows only beyond 3 m, when down, or with no signal.
- Coin flip line missing for Molded: `A.share` let through only names of letters and digits, and spawned enemies have an underscore (`Em4000_57f1`, `Em3000_n1`), so the joiner was never told about them. Fixed on both sides. Up to 6 rows, nearest first, plain names.
- Slow targeting: checked every 0.25 s (was 0.5), a change is sent after 0.2 s, an enemy just met near both players starts on the nearer one for 3 s, the path is renewed at once on a new target, and a Molded without `myAITarget` is looked at again after 2 s (was 30). **Watch** for Molded twitching between two players.
- Research tools are in `tools/probes/re7mp_probe.lua` now and reach the main script through the global `re7mp_api`. Probes that live features use stayed: `grab_study`, `CFG.wpn.probe`, `O.probe`, `L.probe`, `CFG.mprobe`. **A report without the probe no longer holds the research sections.**
- Ethan's friend is `addons/friend.lua`, installed by the launcher (the button on the friend row) to `autorun/re7mp/friend.lua`. `CFG.friend` in the main script is a stub that keeps the saved settings. **Not proven in the real game:** that `require("re7mp/friend")` finds it and that REFramework does not run the subfolder by itself. If the friend is missing, read `re2_framework_log.txt` first.
- The main script went from about 49,070 to 45,380 lines. `tools/lua_smoke.lua` was already out of date before this (14 stale checks, then a crash in the harness) and was not repaired.
- Friend cases added to `test_probe_install`: passed, built with zig. The whole `re7mp_tests` still stops early on Windows (create_directories of an empty-drive path), also under zig.

## 12.156 (alpha 110), 17 Dec, by Claude Code

From report 20261217-075031 (joiner only, still on 12.153: nothing of 12.154 / 12.155 was loaded). The ship and Mia's flashback. **Syntax-checked, the save copy tested; nothing run in the game.**

- Mia's scripted moves (ship door, falls, corrosive doors, lift doors): `CFG.mbank.motion_of_player` answers for Ethan only and `CFG.jack.sender` was fed from it, so nothing was read or sent after he became Mia. `motion_any` now. Her body's added banks are still not told (`only_move`). Read `scripted_moves`: "my Ethan is in a scripted move" must appear with a ship list (sm9274, sm1865, c04...). On 12.153 the joiner's `game_motion` had also failed its self-test, so he saw none of the host's moves; 12.154 retries that.
- Scenes as Mia (the computer, c04e73): `force_blockers` took "not Ethan" for "in a tape". Two players in the same chapter are not blocked now. This also lets scenes be forced inside a shared tape. **Watch** for a scene playing twice in tapes.
- FF050 tape: `CFG.tapejoin.FORCED`, nobody is asked; the load waits up to 300 s for a quiet moment.
- Lift: `sm1865_ShipElevatorDoor01A` was skipped for the word "door"; now shared and played on the stand-in. The call switches (sm1881) and the corrosive (item `SpareKey`) had no player part under their own object: `A.retarget(..., near)` takes those within 2 m. If the log line still lacks "played on the stand-in body", widen or look again.
- Mia's watch: NOT solved, two candidates. The number is random under 999 while the noise level is not 0, else distance times a rate. Stuck noise is cleared after 20 s; read `mia_watch` (target, real_m, rate, noise, trail). A falling target shows as `target_y` going down.
- Saves: the Load screen labels, the slot scans (up to 752.9 ms) and `coop_played` are gone from the Lua. `backup_save_folder` (save_sync.cpp) copies the save folder to `reframework/data/re7mp_save_backups/<time>` when a session starts, newest 10 kept; the real folder is only read. Restoring is by hand so far. Separate co-op saves are NOT built: needs the owner's decision.
- `re7mp_tests` crashes at once when built with Visual Studio, also before this change; on Linux (the release build) not checked from here.

## 12.155 (alpha 109), 17 Dec, by Claude Code

From report 20261217-072027 (both on 12.153, host file included; 12.154 was NOT loaded, so its fixes are still unproven). 20 items. **Syntax-checked, the spawn and bomb messages simulated; nothing run in the game.**

Softlocks
- Mutated Jack (`CFG.mjack`, message 46): his eyes and the last stage (`breakBeam`, `LastWeakDamage`) are calls made by his actions, which never run on the joiner's copy. Both ways now. A copy is no longer let go while the player is on a ladder (it counted as a cutscene). Read `mutated_jack`.
- Serum from Zoe, injecting it, and the Mia / Zoe choice: `GS.RUN_ON` (a press that starts a level script is carried on in the other game). The choice is first come, first served. Two presses inside the network delay can still differ; it is logged.
- Cake bomb: one still in the bag 10 s after the wall is open is removed (`CFG.bombs.cake`).

Enemies
- Molded into walls: `updateTarget` of Em4000 / 4100 / 4200 also renews the navigation (`AINavigationHelper.start(myAITarget)`), and it is skipped while they go for the stand-in. `A.renew_path` makes that call. Read `enemy_aim.n.paths / path_errors`.
- Enemies standing at the stand-in without attacking: `A.fill_status` (12.136) used field names that do not exist and never did anything. Uses `set_targetStatus` / `set_playerStatus` now. **Watch:** they now judge the stand-in by the HOST's status (a downed host may make them lose interest in the joiner).
- Molded spawn triggers (`CFG.spawns`, message 48): `app.fsm.EnemyGenerate` run by the joiner's zone is told to the host, who brings the same spawn point out. Molded and insects only. Read `spawn_triggers`.

Lucas, tape, items
- Tripwire bombs (`CFG.bombs`, message 47). Card keys shared on the reader. Candles are each player's own, the string and the cake stay shared. The bed (`app.InteractClockPuzzle`) goes through `CFG.puzzle`.
- TV chair: `GS.RUN_ON` starts the video in the other game with the player parts on the stand-in (`GS.tv_tick`). Least certain item here.
- Clown, and the sitting down: no fix of their own. The joiner's file has 812 scripted-move messages received and none played, because `game_motion` had failed its self-test at the start (the host's played 6052). 12.154 retries that. **Read `game_motion.state` first.**
- Snake key forces both. Battery press not copied (it only opens the menu). Container lift: pressed for both, played on the stand-in, a player too far away is brought (`X.BRING_NAMES`).

The other player's body
- Model switch: 8.8 s were spent measuring against an Ethan who is not there in a tape or as Mia. Size 1 at once. The wait for a quiet moment before loading the files stays (crash safety).
- Boat ride: the games ran different openings (c04e00_00 and c04e01_00) because of the different choices. Expected to go away with the shared choice.

**Not done:** the second before a player without the ingredients can be forced (no cause found in the files).

## 12.154 (alpha 108), 17 Dec, by Claude Code

From report 20261217-055929 (both on 12.153, host file included). 22 items. **Syntax-checked only, not run in the game.** The level scripts were read straight from the game's archive.

Softlocks
- Gate after Marguerite (host stuck): a script told as `...End` was set straight to its end, which skips the work of the states before. `GS.VIA` now goes through `State02`.
- Lantern door: the lantern counted as a private item (`I.private`), so its use was never told.
- Marguerite's death: the copy was held at 1 health and only got a clip. `enemy.die_here` lets Em3100 / Em3600 die by the game's own death on the joiner (falls, crystallises, drops the lantern).

Enemies
- Stealth (`A.STEALTH`, Em3000 / Em3100): a target is only given once she has noticed somebody (12 m seen, 6 m heard running, 1.8 m near; lost after 8 s). Before, we told her where everyone was all the time.
- Marguerite on the walls: copies only took the turn around the vertical. Em3600 takes the full rotation.
- Window grab twice: `A.window_once`. First meeting at the door: `GS.scene_door` / `GS.serve_scene` (scene c03e60_00 starts in both). Insects (Em4xxx / Em5xxx) go through the Molded sync; the window break that lets them in is always synced (`GS.ALWAYS`).
- Chainsaw Jack: `equipWeapon_Scissor` threw on the copy after putting the scissors in his hand, so they were never linked to him. Linked by hand now; their own clips are sent as `scis|bank|clip|frame` (message 45). The burst is `deadBomb()`, the splash `deadSplashEm(true)`: both are called on the copy. Read `jack_does.log`.

The other player's body
- The joiner's whole session ran on the recorded clips: the animation self-test failed at 52.8 s (frame 0.0 to 0.0) and that was for good. It waits for a running clock now (`CFG.gmot.clock_stopped`) and is tried again (`CFG.gmot.retry`). This is the wrong shotgun hold and most of the sliding. **First thing to read next time: `game_motion.state` in both files.**
- Aiming while walking: the legs are chosen separately while an arm action plays (`counts.act_legs`).
- Flamethrower: it was sent as gun shots, with the handgun's bang standing in. `S.jet_*` sends on / off and plays the game's own jet, light and sounds at the muzzle. Grenade rounds: `S.round_sender` tells where a round goes off, the blast and its sound are shown there (no damage: the shooter's game does that). Read `weapon_sound.flame` and `counts.jets / blasts`.

World
- Shadow puzzles (spider, Lucas' attic): solved means past PauseStart / PauseEnd too (`I.is_past`, `P.is_solved`). Crank: no longer pressed for the other player. Crate with the doll: opens for both. D-Series arm: both are brought there. Broken shotgun: one for both. Item box: no freeze, it blocks interacting (`CFG.mlock.box`).

**Not certain:** the stealth distances are my guesses; whether the gun model has the joint `vfx_muzzle` (`weapon_sound.flame.jet_from` says); a grenade round's smoke in flight is not shown.

## 12.153 (alpha 107), 17 Dec, by Claude Code

From the joiner's report 20261217-043958 (12.152; no host file, the host crashed). **Simulated only, not run in the game.**
- **Host crash:** the joiner's first hit on the open bubble (552.3) and the host was silent from 552.5. 12.152 gave that hit its real part, so it went into `addManualDamage` on Em8000. No damage call is ever made on a weak-spot boss now (third crash from it: do not bring it back). His health does count the bubble (host's blows 4500 -> 3900), so while the bubble is open (`CFG.jackdo.core_open`) the damage comes off `HealthInfo.Health`, never below 1. His copy follows the host's health (`jack_followed`).
- Grate / scissors animation: bank 0 clip 50, a motion jack, held back by the "nobody in reach" rule (12.113). Em8000's sequences are always sent (40 s at most), also when the jack is a scene object ("@name"). This should also finish his death scene on the joiner.
- Scissors: the `changeModeEm` hook told nothing, reason unknown. The host now reads `CurrentMode`, the joiner calls `equipWeapon_Scissor`. Room props named "*cissor*" are hidden then: check the `in the room:` lines in `jack_does.log`.
- Player's chainsaw: the flag `c03_2_ChainSaw_Interacted` is each player's own.
- Confirmed working in this report: the bubble opens and closes on the joiner, the fence opens, c03e22_00 played once on the joiner.

## 12.152 (alpha 106), 17 Dec, by Claude Code

From report 20261217-040433 (both on 12.151). **Simulated only, not run in the game.**
- Chainsaw Jack (`CFG.jackdo`, message 45): his bubble, fence, weapon and burst are single calls made by his actions, which never run on the joiner's copy. The host watches them, the joiner's copy gets the same call. Read `jack_does.log`; a kind that throws once is in `failed_kinds`.
- No progress after his fight (joiner looking at a void): `startEnvControl` switches the house off and only his death actions switch it on again. `J.house_tick` calls `releaseEnvDrawOff` 3 s after `c03_2_Main_JackBattleEnd`, only for a switch-off seen during his fight (Marguerite's later fight uses the same call).
- Scene rule "env" (`SCENE_RULES`): lead-up pieces play in both games at once, nobody is moved, never replaced by the main scene. Cop `_01/_02/_03`, first dog head `c03e21_01/_02`. The host's `_01` had been replaced by the real grab on the joiner.
- Second dog head twice: the flag `c03_2_Main_GetCrestInFreezerRoom` starts the scene in the level and was held 31 s; now set at once, and the level gets 3 s to start `c03e22_00` first (`LEVEL_FIRST`).
- Limbs: the joiner's shots could never take one off (part was always -1; `DamageRecordHistory` is an ARRAY of lists). A hook on `DamageController.addDamageCore` asks the copy's own `applyResistParts`. Also `setLostParts` takes (Unit, isFirst), not (part, x). Read `limb_sync.joiner_hits` and `counts.asked / joiner_lost`.
- The joiner's hits on weak-spot bosses now carry the real part. **Watch the host for crashes there** (12.7, 12.97); the guard `HIT.EYES_THROUGH` turns it off after one throw.
- Targets: a change needs 1.5 m, or a sixth of the distance (`A.KEEP_M`); a body hidden under 2.5 s stays the target. Em8000 still only goes for the host (12.130 crash).
- `lua/re7mp.lua` is at Lua's 200-locals limit: at most ONE local at the top of a new `do` block.

## 12.151 (alpha 105), 17 Dec, by Claude Code

From report 20261217-025235 (same session, both on 12.148). **Simulated only, not run in the game.**
- Jack at the hatch (open item 2): `400_Jack_ActiveOffAIOff_EhtanUnderFloorIn` waits in FlagTest for `c03_1_JackRestMessageEnd`, 6 s after GoDownUnderFloor in a good run. He sets it when he gives up; we kept giving him the stand-in under the floor. `A.jack_keep` stops that, `A.under_tick` sets the flag once both are down 6 s (or story >= 500). Read `enemy_aim.under_floor_log`. The 12.147 "frozen" explanation was wrong.
- Leg scene: Jack is not given to the stand-in between `JackCutLegStart` and `JackCutLegEnd`.
- `_Sensor` machines are each game's own. Jack's BGM machines are shared and every step logged.
- RemedyL of the leg scene is each player's own.
- 12.147's turn-grab hold works: 257 holds, no grab stuck for minutes.

**Not fixed:** the table not breaking for the joiner (Jack's own action breaks it on the host: `_IsDestroyTable` / `DestroyTableStatus`; the joiner's copy only plays the clip); the cut-off leg not shown to the other player; the laundry-room phone ringing for whoever gets there first.

## 12.150 (alpha 104), 17 Dec, by Claude Code

From the second 12.148 report (20261217-024310). **Simulated only, not run in the game.**
- The host's game never loaded Chapter123 after Jack's punch (c01_Main_End was on; black screen). Cause of the missing load unknown. The host now follows the joiner to a later chapter after 25 s (`CFG.chap.update`), and a jump stuck as "under way" is asked for again after 60 s. Read `chapter_follow`.
- Mia's copy killed on the joiner while she waits at 1 health is brought back once her last fight starts (`forgetDie` + health; journal "brought back").
- The boss finish no longer touches a boss held at 1 health (it could have killed Mia before her fight).
- Confirmed in this report: F2 reload works for both; Jack's scene played after the second Mia fight.

## 12.149 (alpha 103), 17 Dec, by Claude Code

From the 12.148 report (20261217-023412): Mia beaten in the attic, Jack never came. **Simulated only, not run in the game.**
- Cause: her death is the action `Em2000.Action.Chapter1Battle4Dead` (`IsSetBattleEnded`, `IsDroppedWeapon`). When it is skipped, playing clip 45/5110 does not set `c01_Main_FinishLastBattle`, which `1300_FinishLastBattle` waits for. Why the game skips it sometimes is still unknown.
- `A.boss_death_tick`: 2 s after her death `requestDeadAction`; 1.5 s later the clip; at 14 s the flag itself. Read `enemy_aim.boss_death_log`: it says which step was needed.
- `CFG.ewpn.saw_tick`: her chainsaw is drawn during the fight if the game has it hidden, and its engine is stopped after her death (`ewpn.lines`).
- 12.147's kept-open files work: the joiner's read cost went from 3.4 ms to 0.5 ms.

## 12.148 (alpha 102), 16 Dec, by Claude Code

Owner's goal: main game playable start to finish with no softlocks, both players affecting the same enemies and bosses. **None of this has run in the game.**
- `CFG.stuck` (message 44): both players hold F2 -> both reload their last checkpoint (the team-wipe route). Debug: `stuck_reload`.
- Boss finish: `CFG.kill` asks for a boss the joiner killed while the host's is under 20 % (`K.BOSS_ASK`, not Jack, not the last boss). Mia's last blow stays the host's unless the host is down/dead or 20 s pass; no Mia floor while the host is down.
- Dog head (freezer room): `sm2011_TripleCrest01C` hung on `...Chain01A_ItemPos`, was taken for a chain and hidden in the other game. Pickups are never locks now (`X.is_lock`).
- Garage car: 617 lost position writes in 2 minutes (rename denied); now written in place.

**Furthest point any report reaches:** c03_2 step 700, just after chainsaw Jack is beaten (20261213-163024, 12.139). Nothing later has ever been seen in a report.

## 12.147 (alpha 101), 16 Dec, by Claude Code

**Done in this build** (from both 12.146 files, 15 Dec; not yet run in the game)
- FPS: bridge files are opened once and kept open (`FILES.slurp`, unbuffered, reopened every 10 s). Read: `disk_stalls.files_kept_open`, `read_cost_ms`, perf parts "net: ..." and "enemy update".
- Choppy body: a read that hits a write is retried after 10 ms (was 0.1 s and up); Slow disk mode no longer slows cheap reads; the playback delay adapts (`low_body.root.delay_s`, `late_s`, `ran_out_frames`); positions are sent 20/30 a second instead of 40/60.
- Jack freeze: the turn grab is held on its own cooldown while he goes for the stand-in (`A.hold_turn`, `grab_study.turn_held`). Any grab standing at its last frame 1.5 s: `Em3000Grapple.endGrapple`, then `MotionManager.restart` (`A.grab_end`).
- Hatch: a key lock is told when this game's lock machine reaches its success state, not when it is tried (`X.lock_watch`, journal "opened here" / "tried here, not opened").
- Crows: `InteractAutoSendFsm_em5200Crow_*` shared as a press, at any distance.
- Shutter switch: pressed by the player, not the stand-in.
- Car: `900_Fsm_GarageBattle -> Prepare` is never copied (`GS.OWN_STEPS`); `PlayerStartEngine` counts as a claim.

**Jack under the floor (open item 2), likely cause:** `c03_1_JackRestMessageEnd` never came on in this session; Jack was frozen in the Turn grab (host 1113-1491) when the host went under (1217), so he never finished the line that sets it. Check it again once he no longer freezes.

## 12.146 (alpha 100), 15 Dec, by Claude Code

**Done in this build** (from the host's 12.141 file; not yet run in the game)
- Jack's own level scripts (`GS.jack_follow`: `<n>_Jack...`, `<n>_DoorClose_Jack...`; not garage / headshot / car / bgm) are always synced, with or without Force gimmicks (`GS.wanted`).
- A Jack step is set even when the other game's machine is in another state, unless that machine is at an End (`GS.serve`, journal line "Jack's script follows whoever is ahead"; counters `jack_followed`, `jack_done`). Evidence: `400_Jack_ActiveOffAIOff_EhtanUnderFloorIn` stopped after `TriggerCheck -> FlagTest` (3964.3): the other game's FlagTest falls back to TriggerCheck by itself, so the switch-off step was dropped and the host's Jack stayed on.
- `200_Jack_Start_StayCornerOfPassage` is no longer END_ONLY: its `ActiveOn` (Jack switched on) was skipped by the jump to StateEnd (3289.0, 3927.3), so a joiner-triggered Jack never switched on at the host and the copy was hidden.
- `200_JackWallBreak` is followed too (the owner's request; it had been each game's own since 12.102).
- Jack's steps wait END_KEEP_S (900 s) for the other player's room.

**Watch:** `50_JackEncounter` (crows) also follows from any state now. If the opening breaks, exclude it in `GS.JACK_FOLLOW_NOT`. Next file: gimmick sync lines with `_Jack` from both games.

## 12.144 (alpha 98), 15 Dec

**Done in this build** (from the host's 12.141 file: 14 grabs on the stand-in; 12 ended in 0.2-6 s, Turn at 3317 stood at frame 125/125 for 276 s, Knee at 4327 for 49.9 s)
- An enemy in a grab started on the stand-in (`A.grab_watch[name]`) is not re-targeted until the grab ends, over the downed rule too (`A.update`, `n.grab_hold`). The host was down during the Knee grab: the downed rule (after `grab_block`) and `strike_tick` flipped Jack's target about 30 times in 7 s.
- Read-only: `enemy_aim.grab_study.grabs[]` now has `wait_on` (the half's `get_TargetGameObject` name), `stand_in` and `host_down`, and `wait_on` / `host_down` in every sample. Any grab over 20 s is kept in the report (at most 6), not only the first 3.

**Next step for open item 1:** compare `wait_on` of a stuck grab with one that ended. Don't try a fourth unstick before that.

## 12.145 (alpha 99), 15 Dec, by Claude Code

**Done (never run in the game yet)**
- Garage car damage on the puppet car (open item 3): each window's own no-argument method (`S.WINDOW_CALLS`), the pane hidden if that throws (`S.hide_glass`); the door's parts logged (`door_parts`) and the door hidden if `breakOriginalLeftDoor` throws. Counts: `win_named`, `win_hidden`, `door_called`, `door_hidden`, `hide_failed`.
- Chainsaw Jack (open item 7): the joiner's weak-spot hits now carry their part. Engine dump: `Em8000DamageDecider` decides by `DamageInfo.Parts` (0x114) / `Side` (0x118), which `newFakeDamageInfo` left empty. `HIT.apply` writes `HIT.r_parts` / `HIT.r_side` into the record; `HIT.EYES_THROUGH` is ON by default and turns itself off for the session at the first in-game exception (`enemy_hits.records.eyes_off_why`). Count: `eyes_with_part`.
- FPS / disk: bridge files read and written in place (`FILES.bread`, `FILES.bwrite`, `FILES.io_check`). 12.141 file: pose read 3.2 ms/call, inbox read 2.4 ms/call, 5 of the 10 slowest frames were bridge reads/writes; REFramework log: 18,400 failed loads + 765 failed renames. Debug: `bridge_reads.in_place` (works, why_not, counts).

**Look at in the next files**
- `bridge_reads.in_place.works` must be true; `perf.parts` "net: pose file read" / "net: inbox read" avg_ms should drop well under 1 ms.
- A chainsaw fight with the joiner shooting the weak spot: does the host's Jack kneel / burst? `eyes_with_part`, `eyes_off_why`, any host crash (keep a save from before the fight).

## 12.143 (alpha 97), 14 Dec

**Done in this build**
- Garage switch scene `c03e02_10` now always forces (`CFG.story.FORCE_ALWAYS`).
- A scene played before the last load no longer blocks a replay (`CFG.story.seq_decide`).
- Every step of Jack's level machines is now logged (GS notes; any name holding "Jack").

**Done in 12.142, not yet seen in a file from that build**
- A woken copy is also shown (`enemy.wake`, the invisible Jack).
- Weapon copies let go during a load are taken down afterwards (`W.orphans`).
- Pause-menu methods are listed (`pause_note.pause_methods` in the debug file). The next step is to call the right one to open the other player's pause menu.

**Open, with what is known**
1. **Jack freezes in a grab on the stand-in (host).**
   - `CommonTurn_EM:Turn` waits for the grabbed half, which the stand-in never plays.
   - Don't retry these, both have failed:
     - `clearExternalTask` (12.112–12.113: froze him for minutes);
     - switching the grab half off (12.130).
   - The owner's idea: hand Jack to the joiner's game ONLY for the camera turn, because the joiner's own Jack did the turn fine (`LOCAL_GRAB`).
   - Warning: the old full hand-over (`CFG.own`) froze Em3000 on frame 125 after a Turn grab (12.69). Any new design must avoid the host's Jack sitting in the grab.
   - **Design work for the senior; don't implement alone.**
2. **Jack not switched off under the floor.**
   - `400_Jack_ActiveOffAIOff_EhtanUnderFloorIn` reached `FlagTest` on both games; nothing after that was logged.
   - Likely needs the host's own Ethan under the floor.
   - 12.143 logs every step. Read where it stops in the host's file.
3. **Garage car damage copy fails on the puppet car.**
   - `breakWindow n`, `breakOriginalLeftDoor` and the run-over hit all throw "Invoke threw an exception".
   - `breakFrontBody` / `breakRearBody` work.
   - Unknown why. Possibly the paused state machine, possibly the arguments. Read-only probing of the method parameters (`get_num_params`, parameter types) is a safe first step.
   - Grep: `mirrored %s`, `S.mirror`.
4. **Puppet car "keeps jumping".** No evidence yet; needs a mark.
5. **Enemy clips lag** (the host's Jack readying a grab, the joiner's copy still walking). No evidence yet.
6. **Steam invite accept** never reached the host's launcher (callback 337 not fired). Cause unknown.
7. **Chainsaw Jack** stuck-fight evidence is collected since 12.141: `still in stage`, `SILENCE Em8000`, `jack_stages.parts`.
