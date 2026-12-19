# Build 12.28 (28 Nov 2026): hotfix: FORCE follows the Molded Together scene-sequence rules and never starts a scene twice (the Mia freeze)

Your 28 November 03:24 note, a screenshot of the Story notices at the Mia scene ("started the cutscene c01e00_00 ... not moving to ...: I am already 0.5 m from there ... played c01e00_00 here for ... transform: none"): "this at the mia freeze cutscene, look through the molded together notes on how they solved it".

**What Molded Together does that FORCE did not (their v0.30, v0.39, v0.50, v0.69 notes and `coop_story.lua`).** (a) A story scene belongs to a sequence: `c01e00_01` is part 1 of `c01e00`. Starting a later part in a game that has not started the sequence skips what is in between (their dinner-escape note: the chapter never moved on). FORCE called `requestEvent` for whatever name the other player's game had just started. (b) Before asking the game for a scene they ask `isSameEventRequested(name)`, so a scene is never requested twice in the same moment. In your screenshot you were 0.5 m from the other player, so both games started `c01e00_00` at once.

**1. FORCE follows the same sequence rules (`CFG.story.seq_decide`, `seq_of`, `seq_note`, `loaded_names`).** A scene already played here in this chapter (my own game's or forced) is not played again until a load. A scene of a sequence my own game has started is left to my game, unless my game is already past it. A scene numbered 1 to 9 of a sequence nothing has started here is replaced by the sequence's `_00` when that is in the game's loaded scenes (`EventSettings`), and is not played when it is not (or the list cannot be read). Scenes numbered 10 and up are side scenes and play as they are. A scene played here for the other player does not count as my own sequence, so their next part plays here too.

**2. FORCE asks `isSameEventRequested` first (`CFG.story.same_requested`).** When my own game has just asked for the same scene, it is not asked for twice, and it counts as my own game's scene.

**3. A bug found by the new tests before the build went out:** the first draft of the loaded-scenes read declared its result table inside the same `local` line as the closure that fills it, so every read failed and every later part would have been skipped. Fixed in the same build.

**Changed on purpose:** a scene my own game started more than 60 s ago used to be played again when the other player started it (the old 60 s limit); now it is not (already played here). The test button ("FORCE test") still replays on purpose.

**The debug file** (`story.force.sequence`) lists what was decided and why (`counts`: substituted, own_sequence, partway, already, same_requested, past_played, unreadable; `last`; `seen`).

**Not verified in the real game.** The fake game answers the loaded-scenes list and `isSameEventRequested` the way the other mod's code reads them; if the real game answers differently the file says "unreadable" and later parts are skipped rather than started early. Still open from the Molded notes: the "Cutscenes wait for both" hold, `STUCK_ACTION_S` (ending a stuck action), their `OtherObjectSave`, `tcan`, warp hold and unstick.

**Tests.** `tools/lua_smoke_1228.lua` (19 checks): a later part with `_00` loaded plays `_00` first and then its own part; `_00` not loaded or the list unreadable plays nothing; my own game's sequence leaves later parts to my game and is passed when my game is past; side scenes and other sequences play as they are; the repeat is skipped after the old 60 s guard; `isSameEventRequested` true skips and counts as mine, false plays.

