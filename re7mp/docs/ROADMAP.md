# Roadmap: polish, randomiser, VR, DLC

Written 21 Dec 2026. **Status: proposal, the order is not agreed with the owner yet.** Nothing below is built unless it says so. Each stage is small enough to be its own alpha. "Proven" = read in the code, the game's type dump or the other project's own files; "guess" = still to be tried.

## Proposed order

| Step | What | Why here |
|---|---|---|
| 0 | Play-test alpha 9, fix what stops a run | Builds 13.3 to 13.14 were mostly never run in the game; new features on top would hide where a bug comes from |
| 1 | Main-game polish, then v0.13 stable | The owner's stated priority; everything below reuses it |
| 2 | Randomiser R1 (same seed, items only) | Small, uses what is already synced |
| 3 | Banned Footage DLC | Already played by two people once (6 Dec); known list of faults |
| 4 | VR V1 and V2 | Needs somebody with a headset; V1 is small |
| 5 | Randomiser R2 (enemies) | Leans on the enemy sync, the most fragile part |
| 6 | Not a Hero, then End of Zoe | The largest: they are nearly separate games |
| 7 | VR V3, our own randomiser options, extra modes | Nice to have |

Stable releases after 1, 3 and 6. A step does not start while a known softlock is open.

---

Balancing for two players has its own plan: `BALANCING.md`.

## Low priority, not started (the owner, 22 Dec 2026: "dont start work on this yet")

- ~~The other player's position on the map~~: asked for on 23 Dec and built in 13.59 (`CFG.mapmark`: a second marker of the game's own, on the floor they are on). NOT seen in a game yet: `health.map_marker` in the report. Left out: End of Zoe's map, floors you have not been to yourself.
- **Duplicated items** (reported by a player; may be left as it is, friends play together). Two ways, as reported: (1) both pick up the same item at the same moment: each gets one. (2) both open the item box at the same time: "you can duplicate any and all items (like the magnum, shotgun etc.)". Not reproduced or looked at yet.

## Lobby screen on the game's title (planned, NOT started; the owner, 23 Dec 2026: "dont implement yet")

A lobby drawn in the game (the players standing together, ready marks, start) in front of the launcher's lobby, which stays the engine: who is in, invites, host, kick. A contributed prototype exists; its scene is worth adapting, its own connection, host choice and New Game are not (they would double ours). Behind an experimental box.

| Step | What | Size |
|---|---|---|
| 1 | Proof: open and close the empty scene 20 times at the title, then start a New Game | small |
| 2 | Proof: bodies in it, one, then four | small |
| 3 | The launcher tells the game who is in the lobby | medium |
| 4 | The lobby screen, view only, in its own add-on file | medium |
| 5 | Its menu and controls | medium |
| 6 | Start New Game through our ready check; brings players 3 and 4 along | medium |
| 7 | Start Continue / Load: the host picks, the others are checked for the matching co-op save | large |
| 8 | A CO-OP row on the title, the look, an off switch | small to medium |

Risks: stuck at the title (a time limit, a text fallback and a key that always closes it), the scene left over in play, the camera held, bodies made at a wrong moment, slow PCs. Before using contributed files: the author confirms the licence.

## Randomiser

**Approach A was chosen (the owner, 23 Dec 2026): both players install the same BioRand 7 seed, we check that it matches and make our sync live with it.** Everything found, the audit and the next steps are in `BIORAND.md`. The other two ideas (our own randomiser in Lua; BioRand inside our launcher) are dropped: key item logic is months of work, and seeds are made on BioRand's site.

| Stage | What | State |
|---|---|---|
| **R1**, same seed, items only | Launcher: add, check and remove a seed ZIP. Same-seed check between all players, a new game waits for a clear mismatch. The 14 key items a seed can move are each player's own | Built in 13.55, reviewed in 13.60, **not run in a game**. Known hole: a save made on another seed is not noticed. Done when two players finish the Guest House and the Main House on one seed with no item only one of them can reach |
| **R2**, enemies | Swapped and extra enemies, timed groups, random events. The host must decide everything; BioRand's modules would act in each game by themselves | Not built. The launcher and the game say so when a seed uses them. The plan, in six steps, is in `BIORAND.md` |

R1 needs a BioRand profile with enemies, extra enemies and random events off (BioRand's default profile has enemies on).

**Open:** nobody has contacted the BioRand authors. Ask before the launcher downloads anything from them.

---

## VR

**Found.** REFramework's own VR support is already installed by our launcher (the whole `RE7.zip`), including `re8_vr.lua`, which covers RE7: hands on the controllers (`update_hand_ik`), the body (`update_body_ik`), gestures, melee swings, crosshair, haptics. Any script can read `vrmod:is_hmd_active()`, `get_controllers()`, `get_position()`, `get_rotation()`. Our script already notes the headset state in the debug file. A VR body probe was built (12.44, 12.57); **no VR session with this mod is recorded.** VR Reloaded (Nexus 309) does not allow its files to be reused, so it stays a link.

**Found 21 Dec (13.23, read in the installed `re8_vr.lua`; nothing tried with a headset).**
- The arms and body are solved by REFramework itself (`re8vr:update_hand_ik()`, `re8vr:update_body_ik()`) on the VR player's own body, several times a frame. We send animation clips, not joints, so the friend sees the normal animation, not the real hands.
- **Simpler than the plan below:** both bodies share Ethan's joint names, so the sender can read the finished LOCAL ROTATIONS of about ten joints (head, neck, chest, both shoulders, upper arms, forearms, hands) and the receiver writes them after the animation. No arm solving on our side. The writing half exists: `A.mirror_tick` copies 158 joints onto the friend's body with `set_LocalRotation`. About 15 to 20 times a second.
- **The one unknown:** whether our script, reading in its own callback, sees the arms after REFramework moved them or before. One short headset session with the VR body probe (`re7mp_vr_body_probe.json`) answers it. Build nothing before that.
- VR melee plays no attack clip: it goes to the hit controller by itself. Since 13.20 a joiner's hit also counts by its hit record, so it may already be told; unproven.

**Found 21 Dec, later (read in `re8_vr.lua` and in our script; still nothing run with a headset).** What the VR player's game does, and what reaches the other game:
- **Already shared, nothing to build.** Place and height: REFramework puts the headset's pose on the camera Transform (`apply_hmd_transform`, then `set_Position` / `set_Rotation` in `fix_player_camera`), which is what our pose message reads, and the "feet" message (`CFG.low`) keeps the stand-in on the floor when the VR player sits or really crouches. The head's direction: the same camera turn. Gun shots: VR only changes the ray inside `app.WeaponGun.shoot`; our `app.PlayerGun.shoot` hook still runs (sound, flash, the joiner's hit read from its copy). Everything that goes through the game: doors, items, weapon changes, guard (VR guards only with the hands held up), heals.
- **Gap 1, the joiner's VR melee damage.** REFramework's swing (right controller at 2.2 m/s or 20 rad/s; cooldown 0.5 s, 1 s for a stab with the grip held) asks the weapon's `app.Collision.HitController` for hits (`addManualRequest`) and plays no attack clip. Our melee path starts from the clip (`MeleeAttack` / `Pose_Attack` -> `HIT.melee_swing`), and the health-drop path wants an attack of mine within 1.5 s (`HIT.my_attack_at`); only the hit-record part can catch it, unproven. Fix: hook `addManualRequest`, keep only calls on the held weapon's own hit controller (`re8vr.weapon:call("get_hitController")`), and count each as a swing.
- **Gap 2, the swing seen and heard.** The swing sound waits for `app.Weapon.IsAttacking`, which a VR swing does not set, and the stand-in plays no swing. Same signal as gap 1: send "w|" and a knife clip for the stand-in.
- **Gap 3, hands and gun aim (V2).** The arms are posed in REFramework's own code: `re8vr:update_hand_ik()` right after `UpdateMotion` and again before `PrepareRendering`, `update_body_ik` in `PlayerCamera.lateUpdate`. Read the ~10 joints in our own `re.on_application_entry("PrepareRendering")` (after its pass: certain) or in `re.on_frame` (after rendering: most likely the same), about 15 a second, and write them after the stand-in's animation (`A.mirror_tick`'s `set_LocalRotation`). Until then the stand-in's gun follows its animation and the head's direction, not the real hand.
- **Smaller.** We send the camera's turn, and in VR the head turns apart from the body, so the stand-in turns its whole body with the head (send the player object's turn as well). Room-scale walking moves Ethan with no walk clip, so the stand-in slides. A real crouch keeps the stand-in standing (its height is right).
- **The VR player's own side (not sync).** F keys, F8 revive above all, need a controller way. Our tags and bars are placed with the flat camera, so in the headset they land wrong (how wrong is unknown). Our dead player's camera and REFramework's camera both write the camera Transform every `PlayerCamera.lateUpdate`: spectating in VR likely fights it.
- Only `re8_vr.lua` runs in RE7 (the RE2, RE3 and RE4 scripts there quit at once). Throwing by hand is RE8 only (its RE7 hook is commented out).

**Built 23 Dec (13.55; STILL NOTHING RUN WITH A HEADSET).** Read again against the installed `re8_vr.lua` and REFramework's public C++ source. Corrections to the lines above, and what exists now:
- **"Which moment" is no longer a question for a person.** REFramework tells where it put each hand (`re8vr.last_left_hand_position`, `last_right_hand_position`). The add-on compares both hand joints with that at five moments of the frame, uses the one with the smallest error, repeats it every 10 s and writes every number (`health.vr_addon.hands_moment`). More than 35 cm off everywhere = the hands are not sent.
- **V2 is built** (`CFG.vrhands` in `re7mp.lua`; the sender in `addons/vr.lua`): kind 65, 11 joint turns in 72 characters, about 13 to 15 a second, sent once and never again (new launcher route `once`), about 1.4 KB/s to each player who gets it. A flat player needs no box. Hips and legs stay the animation's. The chest is sent as seen from the player object, because the arms hang on it. **The head joint is NOT posed by REFramework** (it puts the animation's turn back), so the head comes from the camera's turn and the rig's rest pose.
- **"We send the camera's turn" was out of date:** since 12.79 the body stands on the player object's own place AND turn ("root", 20 a second). Whether that object turns apart from the head in VR is measured (`hands_sent.head_from_body_deg`). Players 3 and 4 never hear "root": they get the turn from kind 65.
- **Room-scale walking:** while a VR player's Ethan plays Idle but really moves, the stand-in now plays the walk by speed and direction (`CFG.vrhands.sliding`).
- **Being downed never fought REFramework's camera:** the mod does not move that camera at all. Watching after a death did take the headset's own step out of the picture (its turn was always right); now the step is left in, and the sticks fly.
- **A controller way for the keys:** left hand over the head + left grip, then left trigger: short = F9 (ping both ways), held 2 s = F4 (go to them); on the tape question yes / no; after a death the camera to them. The left grip and, outside the inventory, the left trigger do nothing in RE7 with REFramework's own bindings (read; a player's own SteamVR bindings may differ). Still keyboard only: F2 (both stuck), chat.
- **Forced moves** of more than 1.5 m go through 0.15 s of black (the game's own fade) and a recentre. Unknown: whether that fade fills the headset or only REFramework's floating picture.
- **Faults of 13.36 fixed:** a fast hand with a gun in it played a knife swing on the stand-in; End of Zoe's fists were never counted; hand joints could be asked during a load.
- **Tests without a headset:** `tools/lua_1355_vr.py`; for the two-copy rig `tools/vr_fake_hands.lua` (made-up waving arms; not shipped). **With one:** `docs/VR_TEST.md`.
- **Guesses to check first:** the gun's joint hangs under the hand (`vr_hands.rig.R_Wep_hangs_on`), no twist joints are left behind (`vr_hands.rig.others`), the rest pose of the head (`head_rest_vs_animation_deg` should be small), and the feel: blend times, smoothing (about 0.07 s), 80 degrees at most for the head.

**Reviewed 23 Dec (13.60; STILL NOTHING RUN WITH A HEADSET).** Against `re8_vr.lua`, REFramework's source at the installed revision (`898a284`) and the game's code:
- **Nothing the mod draws is in the headset's picture** (read, not seen). REFramework copies the game's picture to the eyes first (`on_frame_d3d12`: `on_present`) and draws ImGui after it. OpenXR gets one projection layer and no panel; SteamVR gets all of it on a 25 cm panel at the left hand, shown while it is looked at. So name tags, health bars, chat, ping marks, the downed player's hand marks, the tape and F2 questions and the bleed-out clock are on the monitor only.
- **Words go up as the game's own subtitle now** (`V.s` in `addons/vr.lua`): every chat line, the tape question, F2's question. Not run yet, with or without a headset. It can be tried WITHOUT one: `CFG.vr.sub_start("hello", os.clock())` in a copy of the rig with the VR box ticked, `CFG.vr.sub_end()` takes it down.
- **Still not in the headset:** name tags, health bars, ping marks, hand marks (they need a real object in the world, made inside a game method).
- **Which VR software:** REFramework tries SteamVR (`openvr_api.dll`) first and OpenXR only when that fails; once, at the start of the game. Its log says which (`[VR]` lines in `re2_framework_log.txt`); so does `health.vr_addon.runtime`.
- **OpenXR's bindings** put the weapon cross on the left trigger (with the left stick) as well: the left hand's call works, but leave the stick alone while the trigger is held.
- **Every key of the mod, for a VR player.** "Left hand" = left hand over the head and left grip held:

| Key | What | In VR |
|---|---|---|
| F2 (hold) | both stuck: last checkpoint; agree; take back | Left hand + left stick pressed in 3 s |
| F4 | go to the other player | Left hand + left trigger held 2 s |
| F7 | give the highlighted item | the inventory's own Discard: it drops for the other one |
| F8 | help up | grip on them 3 s, or hold hands 1 s |
| F9 | ping | Left hand + left trigger, short (they see the mark, the VR player does not) |
| Y / N | join the tape? | Left hand + left trigger short / held 2 s |
| G, WASD, Space, Ctrl, Shift | watching after a death | Left hand + left trigger = to them; left stick, right stick up / down, left grip = fast |
| Insert, chat typing | the mod's menu | monitor and keyboard only (SteamVR: the panel at the left hand) |
| F3, F6, F10 | test tools | not needed |

**Approaches**

| | Idea | For | Against |
|---|---|---|---|
| **A (recommended)** | Build on REFramework's VR; the VR player sends head and hands, the other game puts them on the stand-in | Works for one VR and one flat player; no foreign files | Arms need solving on a body that was not made for it |
| B | Target VR Reloaded | Better VR game | Closed, may change, needs its author |
| C | Only "do not break" in VR | Cheapest | The friend sees Ethan with frozen arms |

A contains C as its first stage, so nothing is wasted.

**V1, it plays (one VR player, one flat player)**
- Everything we draw (name tag, health bars, messages, chat) must be readable in the headset, or moved. (13.60: none of it is; the messages are subtitles now, the rest is open.)
- F keys (revive, heal, ping) need a controller way: a gesture or a held button. (Built, see the table above.)
- Teleports, forced cutscenes and the crawl when downed move the view: fade to black first, then recentre (`recenter_view`).
- Hits: REFramework's melee goes straight to the hit controller, so the joiner's knife and axe swings may never reach our damage message. Check guns too: the shot comes from the hand, not the camera.
- Done when: Guest House start to finish, one player in VR.
- **Started in 13.36 (21 Dec, not run with a headset):** the VR additions live in their own file, `addons/vr.lua`, installed by the launcher's "VR support" box and taken out when it is unticked, refreshed by "Install / update mod" and the launcher's update (the owner: "a seperate lua like ethans friend"). In it: VR swings counted from `addManualRequest` on the held weapon's hit controller (the joiner's damage window, the swing sound, the stand-in's knife swing), and the revive the owner designed: hold grip with your hand on the downed player for 3 s, or hold hands (both grips) for 1 s when they are in VR too; a downed VR player sends its hands (kind 62) and a VR player next to them sees two hand marks. F8's other jobs, ping and pull still need a controller way. The owner: the name tags stay on the stand-in in VR, so the overlay may be fine as it is. (13.60: the source says they are not in the headset at all.)

**V2, you see their hands** (built in 13.55, see "Built 23 Dec" above; the plan below was made before it: turns only, no arm solving was needed)
- New message, about 15 a second: head and two hands relative to the body (position and rotation, packed), weapon hand, "controllers in use".
- The receiver turns the stand-in's head and spine, and solves shoulder and elbow from the hand (two bones, plain arithmetic in Lua; or the game's own hand solver if the probe shows it works on the stand-in). The gun follows the hand. Blend back to the normal animation when the controllers sleep, in cutscenes and in grabs.
- The joint masks (13.7) and the arm layer already exist: this replaces the arms only.

**V3** two VR players, pointing and waving, handing over an item by hand.

**Needs:** one person with a PC headset for every stage. Without one, only V2's receiving side can be built, with made-up hand data. V1 cannot honestly be called done.

---

## DLC

**The plan per episode, the rules each one needs and the checklist for the day the DLC is installed: [DLC_PLAN.md](DLC_PLAN.md)** (24 Dec, from the files only).

**Found.**

| DLC | Chapter in the code | State |
|---|---|---|
| Banned Footage: Nightmare, Bedroom, Daughters, 21, Ethan Must Die | 28 to 33 | Menu or start is told apart; the start waits for both; the first three were played by two on 6 Dec, with faults |
| Jack's 55th Birthday | 20, 21 | Start seen by the probe, never synced |
| Not a Hero (Chris) | 35 | Body and name known; nothing else |
| End of Zoe (Joe) | 37 | Body known, hands borrowed from Ethan; nothing else |

Not a Hero and End of Zoe have **their own** managers: enemy generator, pool and spawn info (`app.CH8EnemyGenerator`...), item drops, player equipment, save, missions, VR. Our hooks sit on the main game's versions. BioRand's notes come to the same conclusion ("small games embedded inside RE7"); their `docs/DLCIntegrationEvidence.MD` is worth reading first.

**Found 21 Dec (13.23, from the engine dump; nothing run).** It looks better than the paragraph above. Our script names 188 of the game's types. Not a Hero has its own version of 41 of them, End of Zoe of 33. The ones looked at (`PlayerDamageController`, `PlayerStatus`, `PlayerMelee`, `EnemyActionController`, and for CH8 `Inventory`, `EnemyGenerator`) are **children of the main game's types**: finding them by the main type works, and a hook on the main type still runs wherever the child does not replace that method.
- In both lists, so check first: `PlayerDamageController`, `PlayerStatus`, `PlayerOrder`, `PlayerSequenceManager`, `PlayerGun`, `PlayerMelee`, `PlayerHands`, `PlayerWeaponChange`, `EnemyActionController`, `EnemyThinkBase`, `EnemyOrder`, `EnemySpawnInfo`, `MoldedActionController`, `WeaponGun`, `PauseMenu`, `SaveMenu`.
- Only Not a Hero: `GameManager`, `Inventory`, `EnemyGenerator`, `CommandActionController`, `EnemyStatus`, the Em4000 / 4100 / 4200 action controllers. Only End of Zoe: `EnemyGrappleBase`, `PlayerEventActionManager`, `InteractDrawer`, `ItemDropDestruct`, `WireTrap`, `vr.VrManager`.
- **Done 21 Dec (Claude B, engine dump only, nothing run): which of our hooks the DLC skips.** Our hook sites in `re7mp.lua` (about 75) were listed by grep. For every CH8 / CH9 type that is a child of a hooked type, the dump was asked whether the child defines the hooked method itself. If it does, a hook on the main type does not run for it.

| Hooked method (main type) | Not a Hero (CH8) | End of Zoe (CH9) | What would not run |
|---|---|---|---|
| `PlayerGun.shoot`, `tryAttack`, `tryAimStart` | `CH8PlayerGun` replaces all three | `CH9PlayerGun` replaces `tryAttack` | shot hits (`HIT.install_hook`), the gun lock while down (`H.lock_install_hooks`) |
| `PlayerDamageController.doDie` | `CH8PlayerDamageController` replaces it | `CH9PlayerDamageController` replaces it | the extra death hooks (`RE7.install_death_extras`) |
| `PlayerSequenceManager.updateActionTrack` (in `L.SEQ_AFTER`) | not replaced | `CH9PlayerSequenceManager` replaces it | the move lock while down |
| `PauseMenu.updateStepRestart` | not replaced | `CH9PauseMenu` replaces it | the shared Retry (`CFG.retry.hook_story`) |
| `Item.isCanDiscard` | only `CH8ItemSiteScope` | not replaced | item focus for giving, on that one item |

- **Own types, not children: no main-game hook runs on them.** `CH8GameManager` (its own difficulty, `restartInPauseMenu`, no game-over methods of the main one); `CH8SaveMenu` and `CH9SaveMenu` (`SaveMenu.selecteionChanged`); `CH8SaveManager` and `CH9SaveManager` (our `SaveDataManager` hooks: save seen, autoload); `app.fsm.CH8EnemyGenerate` (our `fsm.EnemyGenerate.start`). End of Zoe has no game manager of its own, so it most likely uses the main one (a guess).
- **Should still run (children that do not replace the method):** `CH8Inventory`; every CH8 / CH9 damage controller (`DamageController.addDamageCore`); the CH8 / CH9 interact objects; `CH8PauseMenu`; `CH9ItemFlashLight`. The enemy target hook (`A.hook_for`) already hooks whichever type declares `updateTarget`, so it follows the DLC enemies by itself.
- **Limits.** The list of hooked methods was made by hand from grep; hooks that pick methods by a name pattern while the game runs were matched roughly. A missed hook is not always a broken feature: some of them also have a poll. Next: decide per row whether the DLC needs a second hook (on the CH8 / CH9 type, installed only in chapters 28 to 37) or the feature can do without it.
- **Keeping the main game safe:** DLC hooks go in only while a DLC chapter (28 to 37) runs, and no main-game hook is changed for a DLC.
- `CH8EnemyRankParameterHolder` is its own type, so balancing (`CFG.bal`) in Not a Hero is untested.

**D1, Banned Footage**, in this order: Nightmare (waves; best test of the enemy sync: spawns, money, traps, item box) -> Bedroom (one shared room, Marguerite's visits; needs the "who sits in the bed" rule) -> Daughters (cutscene heavy, Zoe) -> Ethan Must Die. **21** is one player at a card table: the second player watches, or leave it out.
Since 6 Dec the host runs every enemy, so first replay all of them once and write a new fault list; the old one is partly out of date.

**D2, Not a Hero.** Read first, build second: list which CH8 types replace the ones we hook, and give each hook a table (main game / CH8 / CH9) instead of copies of the code. Then: start and save, bodies (two Chrises), enemies, the oxygen and gas areas, Lucas. The mission and shop state belongs to the host.

**D3, End of Zoe.** The same table with CH9. Joe fights with his fists: a new damage path and his combos on the stand-in. Then Jack in the swamp.

**Rules for all of them:** both players must own the DLC: tell each other at connect and refuse kindly. A DLC may never write into the main game's co-op save.

---

## Decisions that belong to the owner

1. The order above. It keeps "polish, then DLC" but puts the small randomiser stage before the DLC.
2. Who tests VR, and with which headset. With nobody, VR moves to the end.
3. Whether to contact the BioRand authors, and who does it.
4. "21" in co-op: watch, or leave out.

When a step is picked: write its design in `docs/superpowers/specs/`, get the owner's yes, then build.

## Special modes: speedrun (the owner, 26 Dec; BUILT in 13.9993, see HANDOFF_NOTES; other special modes: nothing yet)

- **The owner's words:** "a speedrun mode where theres a splitter in the top left with a timer, marking parts that you both pass with a time and stopping once you get the ending movie". "Some special modes", so speedrun is the first of several.
- **What is there already:** both players' story numbers (`CFG.flow`, kind 40), a movie told between the games (kind 39), loads known on both sides (`CFG.busy`).
- **To be settled with the owner:** which parts are splits, whether loads count, when the clock starts, whether best times are kept, and what a Retry does to the clock. The 21 merge keeps message kinds 85 to 89; use 90 or later.
- **Cheat guards (the owner, 26 Dec: "we have to disable the f4 teleport and some other cheat guards though"):** no F4 in a run. To put to the owner as a list, each allowed or not: the story pull to the other player, balancing presets and extra supplies, Ethan's friend, item box sharing, revives, the test keys (F3, F6, F10). SUGGESTED, not decided: F4 is also the way out of a softlock, so it could still work and mark the run as not valid.
