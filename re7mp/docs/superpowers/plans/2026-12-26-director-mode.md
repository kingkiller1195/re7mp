# Director Mode Implementation Plan (version 2)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking. If you don't have that skill, work through the tasks in order.

**Goal:** A lasting filming tool for the mod: one joiner flies a smooth, clean camera while the others play, for trailers, devlogs and any later recording.

**Architecture:** The dead player's spectator (`CFG.dw`) already has a free camera, a hidden body and "enemies ignore me". Director mode reuses those parts through its own state, `CFG.dir`. In the director's own game nothing is ever marked dead or down. The *other* games are told "out of play" with the same value a spectator already sends, so revives, game over and balancing count the players correctly, with no launcher change and no new message kind.

**Tech Stack:** Lua 5.4 in REFramework (`re7mp/lua/re7mp.lua`), the developer probe (`re7mp/tools/probes/re7mp_probe.lua`), Python 3.12 + `lupa` for the simulated test.

**Spec:** `docs/FILMING_AND_PLAYBACK.md` (read it first: what it is for, and the order), and "What it must do" below.

**Written against:** branch `alpha`, build 13.9997 (v0.13 alpha 72), by reading the code. Nothing here has been run. Line numbers move: find things by name.

---

## What it must do

**Filming**
1. A joiner can start and stop directing with one key, without dying. The host can't, because the host's game runs every enemy.
2. While directing: free camera, body hidden, no damage, no grabs, enemies ignore you, other players see neither you nor your name.
3. Smooth start and stop, adjustable speed, zoom, keyboard and mouse or controller.
4. Go to any player, follow a player, keep the camera aimed at a player, and play a repeatable move from one mark to another.
5. The director's own flashlight doesn't light up the scene.

**Clean picture**
6. A separate "clean screen" switch hides the mod's text and bars and the game's HUD. Every player can use it, so first-person recordings are clean too.

**Reliability**
7. If the filmed players all go down or die, the game ends or retries as if the director weren't there.
8. After a load or a retry, directing carries on by itself, so many takes in a row are easy.
9. Stopping always gives back the controls, body, zoom and flashlight. The mode is never on after a restart. Speed and similar settings are remembered.

**Not in this version:** flying during cutscenes (the camera pauses, as it does for a spectator now), camera roll, slow motion, a launcher button, VR.

## Global Constraints

- Follow the repo's `CLAUDE.md`. Claim the work in `docs/WORKING_NOW.md` and push the claim before touching `re7mp.lua`.
- The recorder and viewer come first (`2026-12-26-recorder-and-viewer.md`). **Ask the owner** whether this goes in before or after v0.13 stable. `ROADMAP.md` puts the main game first.
- A lobby holds 4 players, so at most 3 can be filmed live. Filming all 4 is what playback is for.
- Raise `BUILD` in `lua/re7mp.lua` and `"build"` in `data/re7mp/defaults.json` to the same new value with every delivery (13.9998 was next free on 26 Dec; check again).
- No new top-level `local`. Everything lives under `CFG.dir`. Every game call goes in `pcall`.
- Measuring goes in the developer probe, not in `re7mp.lua` (the owner's rule).
- A dead player's spectating must behave exactly as it does today.
- Never read `re7mp.lua` whole. Grep, then read about 60 lines.
- Only the tests in this plan. The owner tests in the game. Explain each change to the owner in plain words.
- Don't publish an alpha without asking.

## Keys

F2 to F11 are taken. These were free in 13.9997; grep again before you start.

| Key | Does |
|---|---|
| Home (`0x24`) | Director mode on / off |
| End (`0x23`) | Clean screen on / off (works for everybody, any time) |
| W A S D, Space, Ctrl, Shift | Fly, up, down, faster (as the spectator now) |
| Z / X (`0x5A`, `0x58`) | Slower / faster |
| Q / E (`0x51`, `0x45`), R (`0x52`) | Zoom out / in while held, reset |
| T (`0x54`), G | Choose the next player, go to them |
| F (`0x46`) | Follow the chosen player on / off |
| C (`0x43`) | Keep the camera aimed at the chosen player on / off |
| 1, 2, 3 (`0x31` to `0x33`) | Set the start mark, set the end mark, play the move |

Controller while directing: left stick flies, right stick turns, triggers go up and down. Home and End stay on the keyboard.

## Review Focus

1. **Everybody being filmed goes down.** Today a lobby of three would keep waiting, because the director counts as "up". Expected: game over for all, as with two players. (Task 2)
2. **A load, a retry or a crash of another player's game while directing.** Expected: controls, body, zoom and flashlight come back at once. Directing resumes only after a load, never after a lost connection. (Task 2)
3. **Typing in chat while directing.** Expected: no key does anything. (Task 3)
4. **The person directing is down or dead already.** Expected: it refuses, says why, and changes nothing. (Task 1)
5. **Clean screen is forgotten.** It also hides "hold F8 to revive". Expected: a 4 second reminder when it is switched on. (Task 5)

## Files

- `re7mp/tools/probes/re7mp_probe.lua`: one new button (Task 0).
- `re7mp/lua/re7mp.lua`: a `CFG.dir` block after `CFG.dw.panel`, wrapped as `do ... end -- do (CFG.dir)`, plus the small edits listed.
- `re7mp/tools/lua_dir.py`: the simulated test, in the style of `tools/lua_1316.py` (real functions, made-up game objects).
- `re7mp/tools/lua_1316.py`: the spectator's own test, repaired (Task 2).
- `re7mp/data/re7mp/defaults.json` (build label), `re7mp/docs/HANDOFF_NOTES.md`.

---

### Task 0: Measure four unknowns before building on them

These are guesses today. Ten minutes in the game decides them.

- [ ] **Step 1: Add a "Director mode: test the camera" button** to the probe's research tools (they get `re7mp_api`). On a press, standing still in a quiet room, it runs for about 10 seconds, writes the results to `probe.json` under `director_test`, and puts everything back:

| Question | How | Written as |
|---|---|---|
| Does the camera keep a turn that the script writes? | In `LockScene` and `PrepareRendering`, write the camera Transform's rotation 5 degrees to the side for 60 frames. Count how often it reads back as written, in the same frame and at the start of the next | `turn_same_frame`, `turn_next_frame` |
| Can the zoom be read and written? | On `sdk.get_primary_camera()`, `get_FOV`, then `set_FOV` 10 lower for 60 frames, and read back | `fov_start`, `fov_kept` |
| Does returning `false` from `re.on_pre_gui_draw_element` hide the HUD, with the versus callback (which returns `true`) also installed? | Return `false` for 3 seconds. The owner says what was seen | `gui_calls` |
| Which object is the player's flashlight, and does it stay off? | List every `via.render` light under the player object and the camera (name, type, on or off). Switch each off for 1 second | `lights` |
| Can mouse movement be read? | Try the `via.hid.Mouse` singleton's device and list its getters with "Delta" or "Position" in the name while the owner moves the mouse | `mouse` |

- [ ] **Step 2: Give the owner two steps:** press the button in a quiet room and move the mouse, then send `probe.json`.
- [ ] **Step 3: Write the answers into this file** and use this table:

| Result | Then |
|---|---|
| Turn kept in the same frame, and mouse readable | Task 4 uses the **own turn** way |
| Otherwise | Task 4 uses the **game's turn** way. Leave out "keep aimed" (C), and marks move the camera without turning it |
| Zoom not kept | Leave out zoom, and say so in the panel |
| HUD not hidden by `false` | Use `set_DrawSelf(false)` on the HUD objects found by the same callback, and put back only what was switched off |
| No light found, or it comes back on | Tell the owner to switch the flashlight off before directing, and leave requirement 5 out |

- [ ] **Step 4: Commit** `probe: camera test for director mode`.

### Task 1: The state, and who may direct

**Interfaces:**
- Produces: `CFG.dir` = `{ on, wanted, clean, speed, focus, last }`; `CFG.dir.why_not(now) -> string|nil`; `CFG.dir.start(now) -> boolean`; `CFG.dir.stop(why, resume)`; `CFG.dw.flying() -> boolean` (dead and spectating, **or** directing).
- `wanted` is what the player asked for. `on` is whether it runs now. They differ only between a load and the resume after it.

- [ ] **Step 1: Write the failing tests** in `tools/lua_dir.py`, with counters for `cam_begin`, `cam_end`, `lock`, `show_body`, `H.send_state` and `H.send_event`:

```
why_not as host                    -> contains "host"
why_not with no other player       -> not nil
why_not while down / dead          -> not nil, pstat.downed / CFG.dw.dead unchanged
why_not in a load or a cutscene    -> not nil
start() as a healthy joiner        -> true; on and wanted are true
after start()                      -> CFG.dw.dead == false, pstat.downed == false
start() twice                      -> cam_begin called once
start() and stop()                 -> send_state called once each, send_event never
stop("key")                        -> on, wanted false; cam_end 1, lock(false) 1, show_body 1
stop("load", true)                 -> on false, wanted true
```

- [ ] **Step 2: Run** `py -3.12 tools/lua_dir.py` from `re7mp/`. Expected: fails, no such block.
- [ ] **Step 3: Implement.** `why_not` uses `state.role`, `peer_present(now)`, `pstat.downed`, `CFG.dw.dead`, `CFG.busy.busy` and `CFG.guard.why(now)`, and returns a sentence a player understands. Never send the "dead" or "up" event: they write "X died" in the chat.
- [ ] **Step 4: Run it again.** Expected: no `FAIL` line.
- [ ] **Step 5: Commit** `director mode: the state and who may use it`.

### Task 2: Share the spectator's parts, and count the players correctly

**Interfaces:**
- Consumes: Task 1.
- Produces: `CFG.dir.tick(now)`, called from `CFG.dw.tick`.

- [ ] **Step 1: Change these from `CFG.dw.dead` to `CFG.dw.flying()`.**

*What the other games are told:*

| Where | Effect in the other games |
|---|---|
| `send_local`, the `FLAG_NOPOSE` line | the director isn't drawn, tagged or targeted |
| `CFG.dw.state_code` (2 = out of play) | the host and first joiner don't wait for the director |
| `CFG.team.tick`, the `dead` field of `TEAM_OUT_FILE` | the same in a lobby of 3 or 4: `CFG.mp.others_up` and `CFG.bal.alone` count only the players |

*What the director's own game does:*

| Where | Effect |
|---|---|
| `CFG.dw.eye`, `CFG.dw.cam_tick`, `CFG.dw.frame` | the camera flies, and what is shown goes by the camera |
| `CFG.dw.ghost_install` (inside `refuse`), `A.apply_strike` | no damage, no grabs |
| `enemy.order_grab`, the "I am down" line of the host's grab order, Marguerite's tape handler, `H.throw_here`, burning Jack's last hold, the TV chair check | no enemy or chair takes the camera person |

- [ ] **Step 2: Leave these on `CFG.dw.dead`.** They end, revive or bleed out the *local* player: `CFG.dw.wanted`, `go_dead`, `stop`, `revive`, `on_remote_saved`, `holds_full`, `CFG.stuck.i_am_down`, the heal and revive handler, the bleed-out block, `pstat.draw`, `O.blockers`, the host's enemy hand-over (`O.decide`), and the settings follow near `D.KEYS`. If you find a use in neither list, read it, decide, and tell the owner.
- [ ] **Step 3: Change the words** the others see, because "died" would be wrong. In `CFG.mp.announce` and `CFG.dw.draw`, a player out of play "is spectating or filming". Keep the line about saving at a tape recorder.
- [ ] **Step 4: Replace `tools/lua_1316.py` with the repaired copy that came with this plan**, and see it pass on the unchanged script **before** touching the spectator. The one in the repo stops with "field 'press'" on 13.9997: the script has moved on and the test's made-up world lacks `CFG.dw.press`, `CFG.dw.float`, `CFG.real`, `state`, `FLAG_NOPOSE` and `has`. The repaired copy only adds those; its 12 checks are the same, and all pass on 13.9997.
- [ ] **Step 5: Write the failing tests:**

```
directing                                  -> state_code() == 2, team file dead == 1
not directing, healthy                     -> state_code() == 0, team file dead == 0
3 players, director out, both others down  -> CFG.mp.others_up() == false in each of their games
the same, with one of them up              -> true
host plus director only, host bleeds out   -> game over, not spectating
an actor saves at a tape recorder          -> the director's game does nothing
one tick while directing                   -> park and hide_body called; show_body, lock(false) not
a cutscene, then its end                   -> paused_by set, then nil; still directing
a load begins                              -> stop with resume; controls, body, zoom given back
the load is over and it is quiet for 3 s   -> directing again, camera at the chosen player
peer_present false for 5 s                 -> stopped, wanted == false
a dead spectator, every test in lua_1316   -> same results as before
```

- [ ] **Step 6: Implement `CFG.dir.tick`.** In `CFG.dw.tick` the `if not D.dead then` branch releases the controls and shows the body, so it hands over first: `if CFG.dir.on or CFG.dir.wanted then return CFG.dir.tick(now) end`. The tick sets `paused_by` as the spectator does, then calls `poll_keys`, `park` and `hide_body`, and gives the body its weight back during a scene. It contains no save, revive or "both dead" code.
- [ ] **Step 7: Every way out.** Resume later: a load begins, `CFG.dw.restart_asked`. Stop for good: Home, 5 s without the other player, `CFG.dw.go_dead`, the title screen, becoming the host (Give host), `re.on_script_reset`.
- [ ] **Step 8: Run** `lua_dir.py`, `lua_1316.py`, `lua_defaults.py`, `find_lost_locals.py`. Expected: all pass.
- [ ] **Step 9: Commit** `director mode: flies without being dead, players counted correctly`.

**After this task the owner can try it for the first time.** Hand over a build before going on.

### Task 3: Smooth flying, speed, zoom, controller

**Interfaces:**
- Produces: `CFG.dir.ease(v, target, dt, tau) -> number`; `CFG.dir.input(now) -> { fwd, right, up, turn_x, turn_y, fast }` with -1 to 1 for the first three; `CFG.dir.step_speed(dir)`.

- [ ] **Step 1: Write the failing tests:**

```
ease(0, 4) for 1 s at 60 fps, tau 0.25   -> 3.9 to 4.0, never above 4
1 s at 30 fps and at 120 fps             -> within 0.05 of each other
speed                                     -> starts 1.5 m/s, steps 0.25, stays 0.25 to 6
X held for 10 frames                      -> one step
zoom                                      -> stays 15 to 90 degrees, stop() writes the first value back
stick at half                             -> half speed; inside a dead zone of 0.15, nothing
REFramework's menu open (chat is there)   -> no key or stick does anything, Home and End too
a game menu open                          -> the same
saved settings file broken or missing     -> the starting values, no error
```

- [ ] **Step 2: Implement `ease`** as `v + (target - v) * (1 - math.exp(-dt / tau))`. This feels the same at any frame rate.
- [ ] **Step 3: Use it in `CFG.dw.cam_tick`, only when directing.** Keep a velocity for forward, sideways and up. Zero them on start and after a pause. The spectator's movement line stays as it is.
- [ ] **Step 4: Keys.** Do nothing while `reframework:is_drawing_ui()` or `CFG.menu.open` is true. Act on a press, except for flying and zoom, which act while held.
- [ ] **Step 5: Controller.** Read the pad as `CFG.localcoop.device` does (`via.hid.GamePad`, `getConnectingDevices`). In local co-op use this player's own device only, so one player's stick never flies another's camera.
- [ ] **Step 6: Zoom** as Task 0 decided, 20 degrees a second, eased, written in `cam_tick`.
- [ ] **Step 7: Remember** speed, turn speed and smoothness in `re7mp/re7mp_director.json`, written 2 s after the last change. Never save `on`, `wanted` or `clean`.
- [ ] **Step 8: Run the checks, commit** `director mode: smooth flying, zoom, controller`.

### Task 4: Camera moves

**Interfaces:**
- Produces: `CFG.dir.focus_pose() -> pos|nil, fwd|nil`; `CFG.dir.next_focus()`; `CFG.dir.turn(now, dt) -> quaternion|nil` (nil = leave the game's turn alone); `CFG.dir.mark(i)`; `CFG.dir.play()`.

**Own turn** (if Task 0 allows it): the script keeps its own yaw and pitch, changed by the mouse and right stick, eased with tau 0.12, pitch kept within 85 degrees, and writes the rotation with the position. This also stops the hidden body from nudging the view, which the owner has reported while spectating. On start and after a pause, take over the game's current direction.

**Game's turn** (if not): leave the rotation alone, as the spectator does now.

- [ ] **Step 1: Write the failing tests:**

```
next_focus with three others           -> goes round all three, back to the first
the chosen player leaves               -> back to the first other player
go to a player                         -> 2.5 m behind, 0.4 m up (as go_to_friend now)
follow, the player walks 3 m           -> the camera has moved 3 m within 1.5 s, same offset
follow, the player teleports 20 m      -> the camera goes there at once, no long slide
follow while flying                    -> both add up
keep aimed                             -> forward points at the player's chest (1.2 m) within 1 degree
keep aimed, 0.3 m from the player      -> no spin: the turn holds still under 0.8 m
move from mark 1 to 2 over 5 s         -> starts and ends exactly on the marks, slowest at both ends
play with only one mark                -> nothing moves, `last` says what is missing
W pressed during a move                -> the move stops, flying takes over from there
marks                                  -> forgotten after a load to another chapter
turn past 180 degrees                  -> takes the short way
```

- [ ] **Step 2: Choosing a player.** `focus` is nil for the first other player (`state.render_pos`, `state.render_fwd`) or a slot in `CFG.mp.peers` (`render`, `fwd`). The hidden body stays parked at the first other player and the 40 m limit is still measured from them, because that is where the map is loaded. Say so in the panel: keep the players together.
- [ ] **Step 3: Follow and aim.** Follow adds the chosen player's eased movement to the camera. A jump over 5 m in one frame is a teleport.
- [ ] **Step 4: Marks.** A mark is position, turn and zoom. Time from 1 to 20 s (starts at 5) with `t * t * (3 - 2 * t)`. Turn the short way round.
- [ ] **Step 5: Order when several are on:** a playing move wins over follow, and follow and flying add up. "Keep aimed" replaces the mouse, but not a playing move.
- [ ] **Step 6: Run the checks, commit** `director mode: follow, keep aimed, marks`.

### Task 5: Clean screen and flashlight

**Interfaces:**
- Produces: `CFG.dir.set_clean(on)`, `CFG.dir.hint(text)`, `CFG.dir.raw` (the original drawing functions).

- [ ] **Step 1: Write the failing tests:**

```
clean off -> draw.text, line, filled_rect, filled_quad reach the real function
clean on  -> none of the four do
the wrap installed twice   -> each drawing still happens once
hint() while clean is on   -> drawn, gone after 4 s
stop() of director mode    -> clean stays as the player set it
stop() with the light off  -> only a light this mode switched off is switched on
```

- [ ] **Step 2: The mod's drawing, in one place.** Everything goes through the global `draw` table (about 44 `text`, 17 `line`, 12 `filled_rect`, 2 `filled_quad`). Wrap those four once, keep the originals in `CFG.dir.raw`, and return early while `clean` is on. Don't edit the 70 or so places. If the table can't be written to, stop and ask the owner.
- [ ] **Step 3: The game's HUD** as Task 0 decided. Never hide it while a game menu is open, or the player is stuck in an invisible menu.
- [ ] **Step 4: Reminder.** "Clean screen is on. Press End to bring the text back." for 4 s through `CFG.dir.hint`.
- [ ] **Step 5: Flashlight** as Task 0 decided, off while directing, looked at again every 0.5 s in case the game switches it on.
- [ ] **Step 6: Run the checks, commit** `clean screen, and the director's flashlight off`.

### Task 6: Panel, report, hand-over

- [ ] **Step 1: Panel.** `Filming (director mode)` next to "Speedrun" in `re.on_draw_ui`: start / stop, why it can't start, "Clean screen", sliders for speed, turn speed, smoothness, zoom and move time, the chosen player, and the key list. Anything Task 0 ruled out isn't shown. Add: "Let a joiner film, not the host. Keep the players within 40 m of each other."
- [ ] **Step 2: Debug report.** `director = { on, wanted, clean, speed, fov, turn_way, follow, aim, light, starts, resumes, last }` beside `dead_wait`.
- [ ] **Step 3: Hand over.** Build label, `HANDOFF_NOTES.md` entry (found, changed, NOT tried, what to read next), clear the claim, push to `alpha`, and give the owner the compiled launcher, zip and `re7mp.lua`. Don't publish.

### Task 7: The owner's in-game check

Nothing counts as working until it was seen in the game.

**Alone** (Local / split screen, 2 players, about 10 minutes). Give the keyboard and mouse to **player 2**, because only the keyboard player's game hears Home and End, and only a joiner can direct.

1. Home: the camera flies, and player 2's body and name are gone from player 1's screen.
2. Fly, stop, change speed. It glides instead of jerking.
3. Zoom, then reset. Turn with the mouse.
4. Follow player 1 while they walk. Keep the camera aimed at them. Play a move between two marks, twice: both look the same.
5. End: no text on screen. End again: it is back.
6. Load a save while directing: it carries on by itself afterwards.
7. Home: player 2 walks, shoots and opens doors as before, with the normal zoom and flashlight.

**With two playtesters** (3 players)

8. A Molded fight. Enemies ignore the camera and attack both players.
9. One player goes down and is revived. The other can still do it as usual.
10. **Both players go down.** Game over comes, and Retry brings everybody back.
11. A cutscene. The camera pauses, then flies again. Nobody waits for the director.
12. Chainsaw Jack from start to finish.
13. The director's connection drops. The two players carry on.

---

## Later, each with its own small plan

- Flying during cutscenes (the game moves the camera itself there).
- Camera roll, depth of field, slow motion.
- More than two marks in one move.
- Playing back a recorded session (step 5 in `FILMING_AND_PLAYBACK.md`). The camera only learns where players are through `CFG.dir.focus_pose()`, so a recording can feed it later. Keep it that way.
