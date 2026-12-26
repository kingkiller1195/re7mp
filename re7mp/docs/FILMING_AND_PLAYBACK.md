# Filming, recording and playback: what the owner has planned

Written 26 Dec 2026, against `alpha` at 13.9997 (v0.13 alpha 72). Read this first, then the plan for the step you are on. Nothing in it is built yet.

**How sure each thing is:** *Decided* = the owner said so. *Proposed* = suggested to the owner, not confirmed: ask before building on it. *Unknown* = has to be measured in the game.

## Why

The owner makes videos about the mod: a v0.13 announcement now, a 1.0 trailer later, and more recordings after that. He also spends a lot of time finding sync bugs from two players' debug files. The same recording can serve both.

In the owner's words:

- On filming: "have one person do free cam and the other 2 people are recorded playing the game for certain parts, like the boss fights and molded fights, cutscenes and different skins as well as dlc and vr support".
- On keeping it: "I want it for future gameplay recordings so make sure it's all well thought out".
- On playback: "it records everything and you can go back and view everything that happened in freecam ... This would be good for bugfinding too".
- On four players: "it would make recording with 4 people easier since you can do playback".

## The parts, in order

| Step | What | Plan | When |
|---|---|---|---|
| 1 | **Black box recorder.** The launcher always keeps the last 10 minutes and puts them in bug reports. A key marks "that was a bug" | `plans/2026-12-26-recorder-and-viewer.md`, part A | *Decided:* first, because it helps finish v0.13 |
| 2 | **Timeline viewer.** A page outside the game: both players' recordings side by side, with the moments their games disagree | the same plan, part B | *Decided:* straight after step 1 |
| 3 | **Director mode.** A joiner flies a clean, smooth camera while the others play | `plans/2026-12-26-director-mode.md` | *Decided:* after steps 1 and 2. *Proposed:* after v0.13 stable, as `ROADMAP.md` puts the main game first. Ask |
| 4 | **Full session recording.** A Record button that keeps everything at full rate, for playback later | the recorder plan, part C | With step 3 or after it |
| 5 | **Playback in the game**, watched with the director's camera | Only described below. It needs its own plan | *Decided:* last, experimental |

A known softlock always comes before any of this (`CLAUDE.md`, priorities).

## What filming four players looks like

A lobby holds 4 players at most.

- **Director mode, live:** the camera person takes a place, so it is **3 players and 1 camera**. Best picture: everything in the scene is real.
- **Playback, later:** all **4 play normally**. One recording holds all four players, and the camera is flown afterwards, as many times as needed. This is what the owner wants it for.

**Tell the owner plainly:** playback shows stand-in bodies acting out a recording. It can't show the original doors, breakables, effects, sounds or cutscenes as they happened. For the trailer, film live. Use playback for shots that live filming missed, for wide shots of four players, and for bugs.

## Playback in the game (step 5): the idea, and what must be known first

**Idea.** Someone loads a save in the same area, alone. The launcher plays a full recording into the game as if the recorded players were connected: poses, enemy snapshots and team state go in through the files the script already reads. The recorded host becomes the other player, players 2 to 4 become the lobby bodies, and the viewer is in director mode. Pause, slow motion and going back are done by the launcher, which decides what it feeds in and when.

**It must never touch a save or the story.** Most recorded messages change the world: items, doors, flags, deaths, retries. In playback, only messages about how a body looks may be let through, from a short allow list. Everything else is dropped. Saving is blocked while it runs, and it starts from a copy of a save.

**Unknown, to measure before writing its plan:**

1. Enemies in the viewer's game are copies of enemies that already exist there. In playback they may not exist. Can the enemy models (`CFG.pup`) stand in for them well enough?
2. Which message kinds are needed for a body to look right (clips, weapon, reload, crouch), and is each safe with nobody really there?
3. Does a body recover after a jump back in time, or must it be made again?
4. Four bodies and several enemies in one game: is the frame rate still fine?

If 1 fails, playback still works for players, with boxes or names for enemies. That is enough for finding bugs.

## The 1.0 trailer (what director mode is for)

*Proposed to the owner, who liked it.* Working line: "You were never meant to do this alone." About 80 seconds.

| Time | Shot | Needs |
|---|---|---|
| 0 to 10 s | One player, first person, dark hallway, no music | Clean screen |
| 10 to 15 s | A second torch comes on. Free cam: two players side by side | Director mode |
| 15 to 35 s | Molded fights, one player goes down and is revived | Director mode, follow |
| 35 to 55 s | The garage, chainsaw Jack with two chainsaws, Marguerite in the greenhouse, the boathouse | Director mode; each fight played through first |
| 55 to 70 s | Quick cuts: play as Jack or Marguerite, split screen, DLC, VR hands | Each shown only if it works by then |
| 70 to 80 s | Silence, a last scare or a co-op fail, the name, "Free" | |

- *Decided:* playtesters will take part, so the tools must be simple enough to explain in a few lines.
- Every scene is filmed at least three times (wide, close, first person). That is why director mode carries on by itself after a retry.
- Cutscenes are filmed from the players' own screens. Free cam in cutscenes isn't part of version 1.
- VR has never been tried with a real headset (`VR_TEST.md`). Don't promise it in a video before that.
- The body models come from AfroJackX's pack. The owner should check its permissions and credit it.

## The v0.13 announcement (now)

*Decided:* the video is saved for v0.13. The owner has online footage of chainsaw Jack, Marguerite and boathouse Jack, and photos of split screen.

What this means for the work:

- Those three fights should be played to the end online on the build that becomes v0.13. Many recent alphas say "tried in two linked copies", not in a normal online session.
- Chainsaw Jack takes about twice as many hits on his core with the "Two players" preset, which nobody has played through yet (alpha 66 notes).
- Split screen and 4 players are "experimental" in the notes. Keep saying so in the release notes until real sessions confirm them.

## Rules that hold for all of it

- The owner tests in the game himself. Only the necessary code tests.
- Measuring goes in the developer probe, not in `re7mp.lua`.
- Frame rate matters: the recorder must cost the game nothing you can feel. That is why it lives in the launcher.
- **Recordings are private data.** No names, Steam IDs, addresses or chat text in a file that can leave the PC. Bug reports are posted on Discord.
- This repository is public. Leave the owner's private matters out of docs and commits.
- Release notes only when the owner asks for a release.
- Leave room for more than two players in every format and every screen.

## Where the files go

- This file: `re7mp/docs/FILMING_AND_PLAYBACK.md`
- The two plans: `re7mp/docs/superpowers/plans/`
- `lua_1316.py`: replaces `re7mp/tools/lua_1316.py` (the old copy stops with an error on 13.9997; this one passes its 12 checks)
- Add one line for this to `docs/ROADMAP.md` under "The order", with the owner's agreement.
