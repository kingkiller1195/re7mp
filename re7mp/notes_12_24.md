# Build 12.24 (27 Nov 2026): alpha 6, the block and the legs, more motion banks, the story check after a save is loaded

What changed in v12.24 (release **0.12**, **alpha 6**, the first build after alpha 5 was published; protocol v6 unchanged; **script only: rebuild re7mp.exe so it carries the new script and `defaults.json`**)

Your 27 November 16:28 note: "there are still more motion banks to find for enemies and some for the player while fighting enemies, I have released alpha 5 so bump it to 6, the block and legs no longer play separately and when a save is loaded, we should do a story check for chapters and story points for both players and catch up if we can". Nothing here has been seen in the real game.

**1. Alpha 6.** `ALPHA = "6"`, build label `12.24`, release `0.12` unchanged.

**2. The block and the legs (my reading of "no longer play separately": the other body played the block as ONE whole-body clip and the legs stopped walking; tell me if you meant something else).** The 12.20 files show two causes, both mine:
- A guarded hit (Damage-Guard 750 to 752, bank 0) plays on arm layer 1 with the arm mask, but the sender only sent arm clips of 1000 or more, so 751 and 752 never went out as arm clips. The other game saw only the pose flag and played a whole-body clip on layer 0. The sender now sends bank-0 clips 750 to 752 on layers 1 and up as the `act` event (with layer, joint mask, blend mode).
- When the arms play the block (a matching `act` with a joint mask) but the pose flag still says "guard", the label of layer 0 was "guard" and layer 0 played the saved whole-body guard clip. Now layer 0 takes the label of what the legs are doing (`CFG.gmot.legs_label()`: walk, run, idle ... from the pose bits) and the debug file counts it (`game_motion.counts.arms_block_legs`). A block with no joint mask can't be the arms alone, so the whole body still plays it as before.

**3. More enemy motion banks (`CFG.eanim`).** The 12.20 table (`enemy_clips.json`) had 16 models, and four of them (Em2000, Em3000, Em8000, Em8100) sat at exactly the old limit of 48 clips each: the rest of what they played was dropped (8642 drops counted). The limits are now 64 models, 400 clips per model and 64 banks per model, and each clip gets its NAME (`getMotionInfo` + `MotionName`, three tries per clip, ten a second) so the table reads as a catalogue. The saved file keeps the names and is written every 60 s when it has grown by more than 500 sightings. The debug file lists the names (30 most-seen per model; the whole table is in `re7mp/enemy_clips.json`) and `clips_known_per_model`.

**4. More player motion banks (`CFG.mbank`).** The 12.20 `motion_banks.json` has 141 pairs and 15 have no name: `3/3, 3/10, 3/20, 3/30, 3/31` and `16/0` (banks the game adds for a fight move) and the camera bank's `1/x`, plus `0/50`. Names are now asked for up to 6 times, 4 s apart (it was twice in a row), and for an unnamed pair in a bank other than 0 the script reads the bank list of my Motion (the F3 probe's calls: path and clip count per bank, at most 40 times, 8 s apart) so the file says which `.motlist` a bank is. New debug fields in `motion_banks`: `bank_paths`, `bank_scans`, `bank_scan_note`, `unnamed_pairs`.

**5. A story check after a save is loaded (`CFG.loadcheck`).** It chains what 12.6 and 12.20 built, once per load (and when the other player arrives after my load; one start per 60 s at most). It waits for the load and 14 s of settling and for both chapters to be known, then:
- same chapter: the story parts where the other player is ahead are listed and one "catch up once" pass runs; if all agree it says so;
- I am behind in the main order (Chapter0, 1, 123, 3, 324, 4): the game is asked to load their chapter's start (the same call and gates as the button: not loading, not down, no menu, a quiet moment, one jump at a time), then the check runs again after that load;
- I am ahead: nothing is done here (their game catches up on its own check); a chapter outside the main order is left alone;
- no other player for 150 s: it gives up and says so.
Both players run it, so the one that is behind is the one that moves. Remembered settings (no box in the panel yet): `load_check` (default on) and `load_check_jump` (default on; off = compare and report only, no chapter jump). The debug file has a `load_check` section (what each check saw and did, the last 12 results).

**Two bugs the tests found in my first draft:** (a) a name retry landing right after an item drop overwrote the crash breadcrumb the drop leaves for its watch (the 9.17 test caught it); name reads and the bank scan now write a crumb only when no other module's crumb is waiting, and write "clean" afterwards. (b) The fake game's player never changes its address, so the load check never started in the test; the test now flips the game's loading flag the way a real load does.

**What I can't do from here.** The full list of every clip in every bank is inside the game's 25 GB pak and the tools I have can't read it; the tables above fill in as you play. If you want the catalogue up front, either extract the `Animation/**/*.motlist` file names (a PAK tool and the RE7 file list) or I add an in-game scan that asks `getMotionInfo` for every id of every bank, spread over many frames.

**What to send after the next session:** both debug files after a block with a hit taken, a grab, melee and gun fights, and `re7mp/enemy_clips.json` and `re7mp/motion_banks.json` from both games. Look at `game_motion.counts.arms_block_legs`, `motion_banks.unnamed_pairs` and `.bank_paths`, `enemy_clips.counts.names_found` and `load_check`.

**Tests:** `tools/lua_smoke_1224.lua` (24 checks: behind jumps once 14 s after the load, and for the host too; ahead, outside the order, chapter jump off, whole check off; a cutscene refuses the jump and it goes ahead after; the story pass catches up, agrees, never goes back; nobody here waits, gives up at 150 s, and a later arrival starts a new check). In `tools/lua_smoke.lua`: 4 guard-legs checks (10.14 section; with the receiver change switched off three of them fail, as the bug did), 3 guarded-hit sender checks (10.10 section), 7 name and bank-list checks (10.1 section), 6 enemy name and table-size checks (9.41 section).

## What the 12.20 tables say (the evidence for items 3 and 4)

- `enemy_clips.json`: 16 models. Em2000 (banks 0, 1, 3, 22, 23, 25, 26, 28, 32, 35, 42, 45), Em3000, Em8000 and Em8100 are all at exactly 48 clips (the old limit); Em4000 has 39; the other eleven have 1 to 5. Banks seen are mostly 0, 10, 20, 30, 40 (the standard sets) and, for Em2000 and Em8000, many more. 33 bank paths are listed and 1 is "not found". No clip had a name.
- `motion_banks.json`: 141 player pairs, 15 without a name: `3/3, 3/10, 3/20, 3/30, 3/31, 16/0, 0/50` and the camera bank `1/0, 1/7, 1/8, 1/12, 1/31, 1/41, 1/81, 1/91`.

## What I need from you

1. Is "the block and legs no longer play separately" what I read it as (the other body plays the block as one whole-body clip and stops walking)? If you meant something else (for example the block clip and the leg clip each play but out of step), say so.
2. After the next session with fights: both debug files and both `re7mp/enemy_clips.json` / `re7mp/motion_banks.json`. A block with a hit taken, a grab, a melee swing and a gun fight cover the most.
3. Do you want the catalogue up front? Two ways: extract `Animation/**/*.motlist` names from the pak (the pak is 25 GB; I can't read it through the bridge), or let me add a time-sliced in-game scan that asks `getMotionInfo` for every id of every bank. The in-game one costs nothing from you but is slower and only sees the banks loaded at that moment.
4. If you set up the reverse-engineering tools from the Molded repository: the `il2cpp_dump.json` is 482 MB (over the 400 MB the bridge moves); a trimmed copy (only the `app.*` and `via.motion.*` types) would fit.
