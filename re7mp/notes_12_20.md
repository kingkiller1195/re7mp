# Build 12.20 (27 Nov 2026): story flags' first look, then the first two-player files (buttons by themselves, story left behind)

Script only (`lua/re7mp.lua`, `data/re7mp/defaults.json` = build 12.20); rebuild `re7mp.exe` so it carries the new script. Release 0.12, alpha 4, protocol v6. **Nothing here has been tried in the real game**; the checks run against the fake game.

## Request

27 Nov 02:21: `ddece963-debug.json` (build 12.19), "story flags first look not done".

27 Nov 02:27: `ded39aa4-debug.json` (owner) and `46b766db-debug.json` (friend), both 12.19: "both games are unsynced and the button presses happen randomly even though I am not there or neither of us have pressed the button and the story is unsynced and sometimes parts arent caught up, story points should be halved in checking time to make sure both players are synced up".

## What the file showed (`health.story_flags`)

- `status`: "0 flags in 0 sets (first look not done)"; `baseline_done` false; `counts.flags` 0, `reads` 0, `passes` 0. The journal's first line, at 4.4 s: "0 variable sets looked through: 0 flags in 0 sets".
- **Cause (ours).** The first look came while the game was at its title screen, where the game's variable hub (`GlobalUserData.get_VariablesHub()`) holds no sets. `FG.scan_some` counted "all 0 sets looked through" as finished (`done = true`). The reading step (`FG.read_some`) returns at once with 0 flags, and the "look again" rule (3 empty passes) lives inside it, so the hub was never asked again for the whole 2,540 s session.
- **Effect.** The other player's flags arrived (`heard` 35 flags in the journal, all kept as waiting), but with no flag known here each ended "not found here: given up" after 600 s (`unknown` 14), 8 were still waiting at the end. Flags turning on here were never read, so nothing was told either. Story flag sync did nothing in that session.
- The story-step matching was fine in the same file (`c01_MainFlow` 300 = 300, "in step with the other player"), so the cutscene and step sync is a separate path and was not affected.

## What 12.20 changes

- A look that finds no flag (an empty hub, or only sets the script leaves out) is not the first look. The hub is dropped and asked again: every 5 s for 6 looks, then every 20 s, for as long as the box is on. One "how many sets" question each time; never an error, never kills the reader.
- The status line says "no flag in the game's variable hub yet (N sets; look K): looking again in S s"; when the flags are found the journal says "the flags were found on look K". Flags told in the meantime are kept (600 s) and switched on at the next quiet moment.
- `tools/lua_smoke_1220.lua`, 14 checks (alone: `RE7MP_ONLY_1220=1`); with the old behaviour put back on purpose, 8 of the 14 fail.

## The first two-player files (02:27): what they showed and what 12.20 changes

**Story points.** At about 69 s both games took `c01_MainFlow` (hash `46ba27ae`) to 300 (the owner 200 -> 300, the friend 50 -> 300). Then both numbers fell within about a second of a scene load: the friend 300 -> 50 at 105.3 s, the owner 300 -> 200 at 193.4 s (the files' clocks differ by about 90 s, so it is the same moment). Evidence that it was a load: both files' `doors.loading_gate` has `last_reason` `IsSceneLoading` at that time (`times_shut` 3 each; the friend's last load was 79 s before the file ended, 1 s before the fall; the owner's 17 s before it ended, at the fall), the owner's journal has "I started the cutscene c01e00_01 but can't read where I stand" at 192.5 s, and both have "the inventory object in hand stopped answering" 1 to 2 s before the fall. `F.changed` read each fall as a checkpoint and set `F.armed[key] = false` ("left alone until the other player's number moves"); the other number never moved again, so the friend (50 against 200) was never pulled forward. End state: owner 200 / theirs 50, friend 50 / theirs 200, `story_match` "in step with the other player" (the part that is behind was disarmed).
- 12.20: `CFG.match.AUTO_EVERY` 10 -> 5 s (and the box's label); a fallen part is left alone for `F.REARM_S` 30 s, then pulled forward again if still behind in the same chapter, at most `F.MAX_REVERTS` 3 times (`M.reverts[key]`; the other player's number moving clears it). `story_match.counts.pulled_again` counts it. My first version (a fall within 180 s of my own `sendNo` is "the game took my jump back") would not have caught this case, because the falls came from a load; it was dropped before release. **Open risk:** a real checkpoint reload (a death) is pulled forward after 30 s as well, since the files give no way to tell it from this case; the automatic box switches it off.

**Buttons pressed by themselves.** Causes found in the code, not proven against the files line by line:
- A told press was kept `PENDING_S` 600 s and made the moment my player came within 6 m of the button (`NEAR_APPLY_M`): a press told while far fires later, when the player walks up, with nobody pressing anything.
- Locks and chains (`r.lock`) had no distance rule; the old file shows the HiddenSwitch made 190 s after the friend's press.
- At a returning player's arrival `X.sent` (all presses I had told in this session) was told again (12.11); an old session's presses, or presses from an earlier save, are made in a room nobody touched. The exact path at the very start of the session is not proven from the files.
- 12.20: `PENDING_S` 20 s; locks and chains only within `NEAR_LOCK_M` 12 m; `RESEND_ON_ARRIVAL = false` (a press made while the other player was away is lost for them: intended).

**Flags that must not be copied.** The catch-up copies every true flag the other game has, and that included the profile's own: `Clear*_Unlocked`, `Hard_Unlocked`, `DlcEpisodeN_Got`, `DlcEpisodeN_SaleNever`, achievements, plus chapter-1 progress from a game that was further along into one that was not (a save difference, not a bug in the copy). 12.20 leaves out the sets `RewardUnlocked_Flag`, `StoreEpisodeSale_Flag`, `UnLockAchievement_Flag`, `NarrativeSound_Flag` and names containing `_Unlocked`, `DlcEpisode`, `_SaleNever`. Not done: stopping the copy of chapter progress between two different saves (the right fix is a save check at connect; not started).

**Tests.** `lua_smoke_1206.lua` 90 checks (5 s check; a fallen part left alone 22 s, pulled again after 30 s, left alone after 3, started again when the other number moves, a part still ahead never moved); `lua_smoke_1220.lua` 28 (press dropped after 20 s but kept at 8 s, no re-telling after 14 s away, profile flags neither taken, told nor switched on); `lua_smoke_1218.lua` 73 (a lock 60 m away left alone, set when near). Mutation checks (600 s back, the re-tell on, deny words removed) each fail their own checks.

## What else the same file says (first real 12.19 data)

- **Pushed props (kind 29) wrote to the real game.** `health.prop_sync`: seen 47,477 refreshes of 49 tracked props; sent 9, heard 111, **applied 104, write_errors 0**. The 0.5 s re-check of the first moves: `checks_moved` 8, `checks_stuck` 2 (a bottle "DID NOT MOVE" twice in one push, then moved on the next write). `gone` 41 (props no longer there when applied; cause not read yet), `no_match` 4, `scripted_skipped` 201, `ours_skipped` 213 (props the other side had just written, not told back). So the write method (`disable`, Transform, `RigidBodySet`, `enable`) works on a real can, bottle and chair. The "prop write is unproven on an active prop" item is partly answered: it moves a resting prop. Not yet seen: a prop mid-roll.
- **Weapon sounds (kind 28) had nothing to do.** `weapon_sound` counts all 0, status "loading" when the file was written: this session ended in Chapter 1 (the cutscene `c01e00_00` at 2,440 s) before a weapon is held. Not a fault; a session with the handgun and a knife swing is still needed.
- Garage car, hand-over, drawers/lockers/boxes: not exercised in this session (Chapter 1).
- The known trail line "the inventory object in hand stopped answering (its _ItemList is nil)" is in the file again (2,539 s).

## What to look at after the next session

Both players' debug files again. `button_sync`: `counts.heard`, `applied`, `too_far`, and no "pressed here too" journal line at the session start; `story_match.counts.pulled_again` and "pulled forward again" lines; `story_match.automatic.check_every_s` 5; `story_flags.counts.flags` lower than before (no profile flags). Then the 12.20 flags line:

`health.story_flags`: `baseline_done` true, `counts.flags` above 0, `reads` rising after a save is loaded; the journal line "the flags were found on look K" (K says how long the hub stayed empty); `heard` against `applied` and `unknown`. If `baseline_done` stays false after a save is loaded, send the file: the status line carries the number of sets the hub reports.

## Open

Everything open from 12.19 (sounds, a gun and a swing; prop `gone`), the fair-share enemy hosting question (do bosses stay with the host?), debug files from both players for 12.16 to 12.20.
