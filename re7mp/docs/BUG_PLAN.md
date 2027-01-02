# The open bugs, and the order to take them in

**Read this first (2 Jan, Claude J, as it came onto `alpha` with 13.204):** "13.198" and "13.199" in this plan are the two builds of the branch `claude/funny-darwin-mgrf8q`, both in 13.204 now; `alpha` has other builds of those numbers. The
"Proposed builds" at the end are overtaken (13.200 to 13.203 were something else). Rows checked against 13.198 to 13.203 of `alpha` are marked **[alpha]**. The owner's own list (Google Doc) is longer and comes first.

2 Jan 2027, build 13.199, by Claude K. Put together from `WORKING_NOW.md`, `HANDOFF_NOTES.md` (13.135 to 13.197), `ROADMAP.md` and `REVIEW_2026-12-29.md`. Skimmed, not every old note read again: an item may have been solved without a word. Strike out what is done; the details stay in the hand-off notes under the build named.

**What this list says first:** most entries are not open bugs but changes nobody has played (most of 13.135 to 13.198). Another round of code without a session makes the pile higher. So each round below ends with ONE session of two and the files of BOTH.

## Round 1: what can end an evening (crash, stuck, black screen)

| # | Bug | Known | Next step | Needs |
|---|---|---|---|---|
| 1 | Crash `re7.exe+0x24B17C4` (on several PCs, since 30 Dec) | The engine's heap gives no memory: full, or broken earlier. In a tester's log it was never near full (79 of 251 MB) | 13.198 no longer plays sounds on objects that are gone, a thing that CAN break a heap. That it was this is a guess | Sessions on 13.198: does it still come? `engine_memory`, `weapon_sound.counts.gone` |
| 2 | End of Zoe: opening and boat scene, black screen after the cure | 13.196; opening and boat are guesses. **[alpha]** the black screen: cause confirmed from both halves of the 2 Jan playtest (13.203), the fix itself not played yet | Play it from the start | Session, both files |
| 3 | End of Zoe: the other player stuck in the pose of carrying Zoe | **[alpha]** both halves of 2 Jan begin after it: still open. Cause not found; logged since 13.196 | Read the log line "small actions: heard from them". No time limit on the pose: it would cut real holds (13.199) | Session, both files |
| 4 | Jack's last grab in the garage with the host far away | Only takes the host's own player. He walks on the spot, the story goes on | Play his end when the fight is over and he was never in it (nobody is moved) | Two copies |
| 5 | Steam link drops | The other launcher fell silent; cause not found; logged since 13.138 | Read `re7mp_link.txt` of both after a drop | Both files |
| 6 | Crash at the title menu (test copies only, 30 Dec) | `+0x2F33C41`, `+0x2F38911` | Watch only | A dump, if it comes |
| 7 | Daughters loads for ever at the end | LIKELY solved in 13.179 (the end is each game's own) | Play the end once | Session |

## Round 2: the two games show different things

| # | Bug | Next step | Needs |
|---|---|---|---|
| 8 | DONE for the axe kill in 13.199, `HIT.apply` left on purpose (see there). Writing to `getHealthInfo()` is lost (it returns a copy): "the axe kill" and the last fallback of `HIT.apply` | The fault is known from the door insects (13.159): write through the controller there too | Code only |
| 9 | **[alpha] BUILT in 13.206**, only in the test. Players 3 and 4 do not hear character voices | The speaker into the message, then pass it on | Code only; 3 players to see it |
| 10 | Players 3 and 4 miss Mia's stair throw | Show it on the stand-ins, no throw each | Code only; 3 players to see it |
| 11 | Left in 13.199. `N.force` sets Mia's steps by short names: probably does nothing | Read, then correct or remove | Code only |
| 12 | LIKELY the enemy list just after a level goes, harmless (13.199). "InvalidOperationException" in bursts (about 500 lines in a tester's evening) | Find who asks objects that are gone; ask `get_Valid` first. Same family as 1 | Code only, from a log |
| 13 | **[alpha] DONE in 13.201**, seen at the main hall only; the old house and the attic are left. Shadow puzzle doors snap open | Log both machines' steps, then follow the slower one | Both files from that door |
| 14 | **[alpha]** her lines at the ship's corroded door are shared since 13.199, not seen; the mine is open. Some of Eveline's lines in the mine | Log each line and who heard it | Both files from the mine |
| 15 | Bedroom: the shackle pushes out of bed; the lantern's arm pose; the last scene differs | `bedroom.lines`, `game_motion.set_seen` | Session |
| 16 | 21: four of the joiner's cards went off by themselves | Each card tells where it came from now | A match, both files |
| 17 | A destroyed nest still there for the joiner; Marguerite's grab throws above the map | No file has the moment | A report when it happens |
| 18 | Items taken by both in the same moment; small orange boxes with different contents | CHANGED in 13.199: one keeps it, the host first; contents follow the opener | Session: `item_sync.both_took_one`, `box_contents` |

## Round 3: looks and feel

Mia's and Zoe's posture (bones changed in 13.185: look again first); arms lower after the car ride; the hand machinery at the 21 table; bed animations; the white, too bright cut hand; saw or axe behind her hand; Mia or Pete a step too high; the ladder at an angle; the wall that looks broken after a retry; the blur after the stair throw; cutscene delay in splitscreen; turning the rider's view; flames on door insects. **Needs for each:** a screenshot, who sees it and in whose game.

**No details, so nobody can start:** "Jack's table" (changed in 13.159), "Happy birthday fix for inventory items".

## Round 4: speed

- Done in 13.198: the search for the player at loads and deaths; one log line for each small move.
- Measured from 13.198 on, change only what a co-op report shows: `message_file_writes` (kinds and ms), `perf.lua_gc.used_kb_a_frame`, `reframework_memory_settings.txt`.

## Not now (the owner's order)

VR (darker edges, calmer grabs, ammunition display; the left trigger in the hand menu) **[alpha: hands at walls and the heal over the shoulder never ran before 13.201, fixed there, seen in the simulator]** waits for the headset evening. BioRand with changed enemies, the title lobby, the non-RT version: see `ROADMAP.md`.

## One session that answers the most

Two people, both on the newest alpha, "Report a bug" while still connected, after each block: **(a)** End of Zoe from its very start to the boat (2, 3). **(b)** Garage fight with the joiner driving and the host far away (4, and the retry of 13.182). **(c)** Any stretch with remote bombs and a game over, then bombs again (1). **(d)** On the way: small orange boxes, and both reaching for one herb (18). Together about an hour.

## Proposed builds

1. **13.199, done:** 8, 18 and the orange boxes.
2. **The session above**, then **13.200:** what its files show.
3. **13.201, for 3 and 4 players:** 9, 10.
4. Round 3 with the owner's screenshots, in one go.
