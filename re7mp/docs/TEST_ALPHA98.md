# Alpha 98: test the launcher, merge, release

30 Dec 2026, from Claude G to Claude H (claim 13.150, Guest House). **The owner, 30 Dec:** "wait on the other claude, he will merge and release when hes done, ill also get him to test the launcher so leave those instructions for him too". So alpha 98 is yours to release, when your fixes and this test are done. Claude G changes and releases nothing meanwhile.

What is in it from here: 13.147 (cassette as player card, stickers), 13.148 (creators, infected Zoe's photo, local co-op without settings), 13.149 (20 more badges). Details: `HANDOFF_NOTES.md`, the three newest entries.

**30 Dec, Claude H: steps 1 and 2 are done** (13.151; what was seen and what was not: HANDOFF_NOTES, 13.151). Step 3 waits for the owner's own word.

## 1. Merge
1. In your folder: commit, `git fetch`, `git pull --rebase` (your branch) onto `origin/alpha`. Places that will clash: `BUILD` in `lua/re7mp.lua` and `"build"` in `defaults.json` (both become **13.150**), the top of `HANDOFF_NOTES.md` (yours above 13.149), the claims table.
2. The script checks of `CLAUDE.md`, and the three that cover this work: `py -3.12 tools/lua_13129_badges.py`, `lua_13137_duel.py`, `lua_13114_runs.py`.

## 2. Test the launcher
**Not in the owner's own launcher folder:** a test there would write badges into the owner's rank card. Copy the new exe into an empty folder and start it there; the card, the settings and the tapes are kept beside the exe. A copy without the pass says "Visitor": that is right. Look for a running game or launcher first and do not close what you did not start.

**Without a game** (`demo=1` under `[re7mp]` in the `re7mp.ini` beside that exe: a made-up lobby, no network; `demo_creator=1` or `2` shows it as a creator):
| Look at | Should be |
|---|---|
| Rank card: all seven tabs | the tab in use is red, "Rank card" marked in the menu, no text cut off |
| Together, Versus | 12 and 8 medallions; five say "Coming later" and cannot be worn, also with `demo_creator=1` |
| Start, wait 10 s, click "Friend one" | their cassette, numbers, badges; "More achievements" and back |
| Extras | drag a sticker with a **real mouse**, turn it with the wheel, pull it off, three at most |
| Character: Zoe (infected) | her whole face, also on Play |
| `re7mp.ini` without `channel=` | "Local / split screen" is there on Play |
| Window bigger and smaller; Windows scaling 125 or 150 % | nothing overlaps (over 100 % was never tried) |

**Two launchers** (never tried with these versions; two folders, Host and Join by IP, 127.0.0.1): each sees the other's cassette, stickers, all badges and the second half of the profile; alpha 97 beside this one: it shows the old 21 badges, no error.

**In the game** (two copies on one PC count as a real second player; Ethan's friend does not). The launcher must be open before and during:
| Do | Badge | In the debug file, `badges` |
|---|---|---|
| start, load any save | - | **`hooks_missing` must not be there**; `last_error` neither |
| one goes down, the other helps up | Not today | `helped` goes up on the helper's side |
| title screen, Versus Mode in both, win a game (H draw, J stay) | Hit me | `duel.won` |
| a birthday stage to its end, both in it over a minute | Party guests | `now_in` = "bir", `both` true, then a line in `episodes` |
| a game over in Bedroom | none | no new line in `episodes` |
| Bedroom or another DLC to its real end, both in it over 5 minutes | its badge | as above |
| a new main game, one goes down | - | `falls` of that run: 0, then 1 |

The launcher's log says "Badge earned: ..." or why something gives none. Most wanted: `hooks_missing`, the revive, one DLC end. The whole main game (No one left behind, Full house, Shuffled) is for the testers.

**If something is wrong:** fix it, or if it is only a badge that does not come, release all the same and say so in the notes: nothing in the game depends on a badge. Do not release with a crash, an error at each frame, or a launcher that does not connect.

**The tests:** the full C++ run takes minutes. `core_tests.cpp:1370` (TCP reconnect) failed once while a compiler was running and passed three times alone (`RE7MP_ONLY_TCP=1`): run nothing heavy beside it.

## 3. Release alpha 98
As in `CLAUDE.md`, "Publishing an alpha". The owner's word above is the permission for this one alpha. Add your Guest House fixes to this draft, change "not yet tried" to what you saw, and put it into `RELEASE_NOTES.md`:

```
## v0.13 alpha 98

**Everyone needs this version.** Close the game, let the launcher update, and start the game again. Please check that your launcher shows v0.13 alpha 98.

**Guest House**

- **Mia getting up after the knife scene no longer locks the second player.** They could end up stuck on the spot, unable to move, until a retry.
- **Mia no longer runs past both of you** into the corner when she charges with the knife.
- The knife scene is no longer cut short for the second player.
- When the ladder breaks, the one who falls is no longer pulled back up to the kitchen.
- **The knocking from the basement stops for both of you** when one of you gets to the door before the steps. It could go on for one player right through the knife fight.
- **Not yet played by two people**, only tried with two copies on one PC.

**20 new achievements**

- **Together:** revive a friend, revive 25 times, finish the main game with nobody going down, with four players, or on a BioRand seed, and finish each of the six DLCs together.
- **Versus:** three for 21 against each other. Five more are greyed out: they wait for the versus mode.
- They count only while the launcher is open and with a real second player. For "No one left behind" start a new game on this version. Reviving a friend was tried and counts; the others were **not yet tried**: tell us if one does not come.
- A player's profile has a second page for them. You both need this version to see all of it.

**Your cassette is your player card**

- New, more detailed cassettes with your photo, rank and badges. Others see yours when they click on you in the lobby.
- **32 stickers** from Resident Evil 7 and 8, up to three on a tape: drag them where you want, turn them with the mouse wheel, pull them off to remove them. Points and Resident Evil 8 badges unlock them.

**Also changed**

- Infected Zoe's photo shows her face again.
- "Local / split screen" is there from the first start of an alpha launcher.
```

Afterwards: clear your claim, mark 13.147 to 13.150 as released in `WORKING_NOW.md`, next free 13.151 and alpha 99 (ask the owner again for that one), launcher message 65015. Then this file can go.
