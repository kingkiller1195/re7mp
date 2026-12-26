# Session Recorder and Timeline Viewer Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking. If you don't have that skill, work through the tasks in order.

**Goal:** Keep a recording of what both games did, put it in every bug report, and show both players' recordings side by side so sync bugs can be seen instead of guessed.

**Architecture:** The launcher records, because poses, enemies, health and messages already pass through it, it costs the game no frame time, and it is still running after RE7 crashes. The script adds one small file, four times a second, with what *this* game sees, because the two games can only be compared if each says what it shows. A Python tool lines up the clocks, finds the disagreements, prints a short summary and writes one HTML page.

**Tech Stack:** C++17 launcher (`re7mp/src`), Lua 5.4 (`re7mp/lua/re7mp.lua`), Python 3.12, one offline HTML page with plain JavaScript.

**Spec:** `docs/FILMING_AND_PLAYBACK.md`, and "What it must do" below.

**Written against:** `alpha` 13.9997 (v0.13 alpha 72), by reading the code. Nothing here has been run.

---

## What it must do

**Part A, the black box:** always on, the last 10 minutes, in every bug report, with a key to mark a moment. No setup.

**Part B, the viewer:** open a bug report and see a timeline, a top-down view of players and enemies, events, marks, and a list of moments where the two games disagree. Pause, step, go back, slow motion. A text summary short enough for Claude Code to read cheaply.

**Part C, full sessions:** a Record button that keeps everything at full rate on disk, for playback in the game later.

**Not in this plan:** playback inside the game (needs its own plan), video or sound recording, sending recordings anywhere by itself.

## Global Constraints

- Follow the repo's `CLAUDE.md`: claim the work first, raise the build label, no new top-level `local`, every game call in `pcall`, and only the checks listed here.
- **Privacy.** A recording never holds names, Steam IDs, account numbers, addresses or chat text. Players are "1" to "4". Everything goes through `ReportCleaner` before it is written to disk.
- Recording must never block the launcher's network loop. Files are written on another thread.
- The black box stays under 4 MB for 10 minutes. The bug report sends files at about 130 KB a second, so 4 MB adds about half a minute.
- The script's part costs at most 0.1 ms a frame on average. Measure it with `CFG.perf.mark`.
- A launcher or script from before this must keep working with a new one.
- The format has a version number. Readers skip record types they don't know.

## Review Focus

1. **RE7 crashes or freezes.** The minutes before it are what matter most. Expected: they are in the report. (Task 2)
2. **Only one player's recording is there**, because the other left or has an old launcher. Expected: the viewer works with one, and says that it can't compare. (Task 5)
3. **The clocks differ by hours or drift, or a launcher was restarted halfway.** Expected: still lined up, or the summary says it couldn't. (Task 4)
4. **A load, a menu, or two players in different places.** Expected: not reported as a disagreement. (Task 4)
5. **Two enemies of the same kind.** Each game numbers them itself, so names can be swapped. Expected: paired by place, not only by name. (Task 4)

## The file format, version 1

One JSON value per line (`.jsonl`), so a cut-off file is still readable up to the cut. Times are whole milliseconds since the recording started, from a clock that never jumps.

```
{"re7mp_rec":1,"build":"13.9998","mode":"box","slot":1,"players":2,"rates":{"pose":10,"enemy":5}}
[1200,"pose",1,-3.21,0.02,7.95,0,0.71,0,0.71,1024]     player, x y z, turn x y z w, flags
[1204,"en","out","T512.300;Em3000,1.20,..."]           an enemy snapshot exactly as sent or received
[1210,"msg","in",27,"l|..."]                           a message: direction, kind, payload
[1250,"team",3,85.0,100.0,0,0]                         player, health, maximum, down, out of play
[1300,"see",{...}]                                     what this game shows (Task 3)
[1420,"mark",1]                                        a player pressed the mark key
[1500,"link",0]                                        connection lost (0) or back (1)
[1600,"slot",2]                                        this PC's place in the lobby changed
[9000,"skip","msg",27,14]                              14 messages of kind 27 were left out by the limit
```

- Player numbers are lobby places: the host is 1, joiners 2 to 4 (`slot_of` in `engine.cpp`). In a two-player game the joiner is 2.
- Message kind 1 (chat) keeps only its length: `"(chat 23)"`. Kinds from 65000 up are launcher to launcher (accounts, lobby, bug reports) and are never recorded.

---

## Part A: the black box

### Task 1: The recorder class

**Files:** create `src/recorder.hpp`; test in `tests/core_tests.cpp` behind `RE7MP_ONLY_REC=1`, like the other quick runs.

**Interfaces:**
- Produces, in namespace `re7mp`:

```cpp
enum class RecDir : uint8_t { In, Out };
class Recorder {
public:
    using Clock = std::chrono::steady_clock;
    void start(const std::string& build, int slot, int players, Clock::time_point now);
    void pose(int slot, const PositionPacket& p, Clock::time_point now);
    void enemies(RecDir d, const std::string& payload, Clock::time_point now);
    void message(RecDir d, uint16_t kind, const std::string& payload, bool once, Clock::time_point now);
    void team(int slot, float hp, float max, bool down, bool dead, Clock::time_point now);
    void see(const std::string& json_object, Clock::time_point now);
    void link(bool up, Clock::time_point now);
    void slot(int s, Clock::time_point now);
    void mark(int slot, Clock::time_point now);
    std::string box_text() const;   // header + the last 10 minutes, one line each
    size_t box_bytes() const;
};
```

- [ ] **Step 1: Write the failing tests:**

```
60 poses in one second                       -> 10 or 11 pose lines
30 enemy snapshots in one second             -> 5 or 6 lines, payload unchanged
a message with once = true                   -> not recorded
40 messages of one kind in one second        -> 20 lines and one "skip" line saying 20
kind 1 "hello there"                         -> "(chat 11)", the words nowhere in box_text()
kind 65001                                   -> not recorded
11 minutes of records                        -> nothing older than 10 minutes, the header still first
a very busy 10 minutes                       -> box_bytes() <= 4 MB, the oldest seconds dropped first
a mark older than others at the size limit   -> goes with its second, no special case
quotes, backslashes, bad UTF-8 in a payload  -> every line is still valid JSON
start() again                                -> times begin at 0, the old records are gone
```

- [ ] **Step 2: Run** `RE7MP_ONLY_REC=1 re7mp_tests`. Expected: doesn't compile, no such class.
- [ ] **Step 3: Implement.** Finished lines in a `std::deque<std::string>` with their times and a running byte count. Use the escaping `bridge.hpp` already has. The class is used from the engine's thread and read from the window's, so it has its own mutex, held only while adding a line or copying.
- [ ] **Step 4: Run again.** Expected: all pass. **Step 5: Commit** `recorder: keeps the last ten minutes`.

### Task 2: Feed it, and put it in bug reports

**Files:** modify `src/engine.cpp`, `src/engine.hpp`, `src/gui_win.cpp`.

**Interfaces:**
- Consumes: `Recorder`.
- Produces: `std::string Engine::recording_text() const`.

- [ ] **Step 1: Seven places in `engine.cpp`.** Record next to the call that is already there:

| Next to | Record |
|---|---|
| `bridge.poll_pose` | my own pose |
| `bridge.publish_remote` | the partner's pose |
| `bridge.publish_peers`, where a player's pose arrives | players 3 and 4 |
| `bridge.poll_state` / `bridge.publish_state` | enemies out / in |
| `bridge.poll_messages`, before the "once" branch / where `inbox.push_back` is | messages out / in. A resent message is recorded once, as the inbox already sorts that out |
| `bridge.poll_team`, `bridge.publish_team`, and kind 7 for the partner | health and state |
| where the link is found lost or back, and `lobby_changed` | `link`, `slot` |

- [ ] **Step 2: Bug reports.** In `bug_report_files`, add `{"recording.jsonl", g.engine.recording_text()}` **before** `report_cleaner(false).clean_files(out)`, so it is cleaned like the rest. Both players' reports go through this function, so the other player's arrives as `other player/recording.jsonl` by itself.
- [ ] **Step 3: Keep it after a crash.** When the game's own pose has been silent for 10 seconds, or the launcher stops the session, write the cleaned text to `recordings\last.jsonl` next to the launcher, on another thread. Keep the one before as `last.prev.jsonl`. A report filed after Stop or a restart of the launcher uses `last.jsonl` if it is less than an hour old.
- [ ] **Step 4: Write the failing tests:** two engines in one program, as the `RE7MP_ONLY_TCP` run does.

```
both exchange poses, a snapshot, a message   -> each recording has them as in / out
the joiner's pose                            -> slot 2 in both recordings
the link drops and comes back                -> link 0, then link 1
names "Alice" and "Bob"                      -> in neither cleaned recording
a payload that ends in "|Bob"                -> "Bob" is gone from the cleaned text
an old launcher on the other side            -> the session works, one recording is there
```

- [ ] **Step 5: Run** `RE7MP_ONLY_REC=1`, `RE7MP_ONLY_TCP=1`. Expected: all pass. **Commit** `recorder: in every bug report, and kept after a crash`.

### Task 3: What this game sees, and the mark key

Without this, a recording only shows what was *sent*. A sync bug is the difference between what was sent and what the other game *shows*.

**Files:** modify `lua/re7mp.lua` (a `CFG.see` block, `do ... end -- do (CFG.see)`), `src/bridge.hpp`; create `tools/lua_see.py`.

**Interfaces:**
- Script writes `re7mp_see_out.json` 4 times a second with `FILES.bwrite`: `{ seq, s = "<json text>" }`. Bridge: `bool poll_see(std::string& json_object)`.
- The object, with short names because it is written often:

```
{"ch":5,"why":"a cutscene is playing","hp":85,"me":[x,y,z],
 "p":{"1":[x,y,z,1]},                     where each other player is DRAWN here, 1 = body shown
 "e":[["Em3000",x,y,z,1200,1,1,3,41]]}    name, place, health, alive, drawn, bank, clip
```

- `ch` is `CFG.story.my_chapter()`, `why` is `CFG.guard.why(now)` or absent, other players come from `state.render_pos` and `CFG.mp.peers[slot].render`.
- Enemies: `enemy.roots` for the host, `enemy.local_roots` for a joiner. The 8 nearest within 40 m. Read health and clip the way `snapshot_one` does. The host can reuse `last_x`, `last_hp` and `last_flags` from the snapshot it has just made.
- The mark: key **Delete** (`0x2E`, free in 13.9997) sends message kind **91** (next free on 26 Dec; check and claim it) with an empty payload, and shows "Marked. Use Report a bug when you have a moment." for 3 seconds. Add 91 to `all` and `live` in `CFG.mp.ROUTES`, so every player's recording gets it. The recorder writes `mark` for kind 91 in either direction.

- [ ] **Step 1: Write the failing tests** (`tools/lua_see.py`, in the style of `tools/lua_1393_speedrun.py`):

```
one second of frames                      -> 4 writes
20 enemies around                         -> the 8 nearest
an enemy whose reading fails              -> left out, the others are there
a load                                    -> "why" is set, no enemies, no error
a number that isn't one (nan, inf)        -> never written
the REFramework menu open, Delete pressed -> no mark
Delete held for a second                  -> one mark
```

- [ ] **Step 2: Implement, run the checks** (`lua_see.py`, `lua_defaults.py`, `find_lost_locals.py`, `RE7MP_ONLY_REC=1`).
- [ ] **Step 3: Cost.** Add `PF.mark("recording: what I see")`. The owner's next debug file shows it. Over 0.1 ms a frame: go down to 2 a second, then to 5 enemies.
- [ ] **Step 4: Commit** `recorder: what each game shows, and a key to mark a bug`.

**Hand over a build here.** The owner plays one normal session with a playtester, presses Delete once, files a report and sends the zip. Part B needs that real file.

---

## Part B: the viewer

### Task 4: Read, line up, compare

**Files:** create `tools/rec_view.py`, `tools/test_rec_view.py`.

**Interfaces:**
- `load(path) -> list[Recording]`: a bug report zip (`recording.jsonl` and `other player/recording.jsonl`) or one or more `.jsonl` files. `Recording` has `header`, `records`, `slot`.
- `offset(a, b) -> float | None`: milliseconds to add to `b`'s times to get `a`'s.
- `disagreements(a, b, off) -> list[dict]` with `start`, `end`, `what`, `who`, `a`, `b`.
- `summary(recs, off, found) -> str`.

**Lining up the clocks.** The same message is in both files: "out" in one, "in" in the other. Match them by kind and payload, in order. Let `AB` be the median of (time in b − time in a) for messages a sent, and `BA` the median of (time in a − time in b) for messages b sent. Travel time cancels out: `offset = (BA - AB) / 2`. Do this for each stretch of 60 seconds, so drift and restarts show. Fewer than 5 matches in each direction: say it can't be lined up, and don't compare.

**What counts as a disagreement.** Starting values, at the top of the file, to be tuned on real recordings:

| What | Reported when |
|---|---|
| An enemy's place | over 2 m apart for over 1 s |
| Alive or dead | different for over 2 s |
| Enemy health | over 10 % apart for over 3 s |
| An enemy only one game has | for over 3 s, while both players are within 40 m of it |
| Enemy animation | different clip for over 2 s, reported as "maybe" |
| A player's body | drawn over 3 m from where that player says they are, for over 1 s |
| Chapter | different for over 20 s |

Skip a moment when either game has a `why` (load, cutscene), for 3 s after it, or while the link is down. Join two reports of the same thing if they are under 2 s apart. Pair enemies of the same family by place, nearest first, not only by name.

- [ ] **Step 1: Write the failing tests** with made-up recordings:

```
b's clock 3 hours ahead, 80 ms travel         -> offset right within 20 ms
b restarted halfway                            -> both halves lined up
3 shared messages                              -> None, and the summary says why
Jack 5 m apart for 4 s                         -> one disagreement with the right start and end
the same during a load in one game             -> none
two Molded with swapped numbers, same places   -> none
an enemy dead in one game for 10 s             -> one "alive" disagreement, not ten
only one recording                             -> no comparison, summary still lists marks and events
a file cut off in the middle of a line         -> read up to there
an unknown record type                         -> skipped
```

- [ ] **Step 2: Implement.** Standard library only. **Step 3: Run** `py -3.12 tools/test_rec_view.py`. Expected: all pass.
- [ ] **Step 4: The summary**, printed by `py -3.12 tools/rec_view.py "bug report ... .zip"`. At most 60 lines: length, players, builds, whether the clocks line up, then the marks with what happened in the 10 seconds before each, then the longest disagreements. **Claude Code reads this, not the recording.** Add `--at 312 --around 5` to print every record in that window.
- [ ] **Step 5: Commit** `viewer: lines up two recordings and lists where the games disagree`.

### Task 5: The page

**Files:** create `tools/rec_view_page.html` (the template), `tools/View recording.bat`; modify `tools/rec_view.py`.

- [ ] **Step 1: Output.** `rec_view.py` writes one HTML file next to the zip with the data inside, and opens it. It needs no internet and no server.
- [ ] **Step 2: The page:**
  - Two top-down views side by side, one for each game, drawn on a canvas at the same moment and scale. With one recording, one view and the line "Only one player's recording: nothing to compare".
  - Players in the mod's colours with their number and the way they face. Enemies as dots with name and health. Something that disagrees gets a red ring in both views, and a line to where the other game has it.
  - A height filter (all, or within 2.5 m of a chosen player), because floors lie on top of each other.
  - A timeline below: marks, disagreements, deaths, cutscenes and loads as bars. Click to go there.
  - Play, pause, one step (0.1 s) back and forward, and speeds 0.25, 0.5, 1, 2, 4. Keys: Space, left, right.
  - A list of marks and disagreements. A click goes to 3 seconds before.
  - Messages around the current moment, with a plain name for common kinds. Put the names in one table in `rec_view.py`, taken from the `MSG =` lines and their comments in the script. An unknown kind shows its number.
  - Times are shown as in both players' own debug files too, so a moment can be found in `debug.json`.
- [ ] **Step 3: The .bat:** a zip dropped on it opens the page. If Python is missing, it says so in one line.
- [ ] **Step 4: Look at it** with a made-up recording and with the owner's real one. Check it at 1280 wide, and that 10 minutes plays smoothly.
- [ ] **Step 5: Docs.** Add to `CLAUDE.md`, under the checks: "A bug report with `recording.jsonl`: run `rec_view.py` on the zip first, before reading `debug.json`." Add the `HANDOFF_NOTES.md` entry.
- [ ] **Step 6: Commit** `viewer: a timeline page for bug reports`.

**The owner checks:** file a report, drop the zip on the .bat, find the mark, step through it. Then try one known sync fault and see whether the page shows it.

---

## Part C: full sessions, for playback later

Do this with director mode or after it. Not before parts A and B are used and trusted.

### Task 6: The Record button

**Files:** modify `src/recorder.hpp`, `src/engine.cpp`, `src/gui_win.cpp`, `tests/core_tests.cpp`.

**Interfaces:** `bool Recorder::start_file(const std::filesystem::path&)`, `void Recorder::stop_file()`, `uint64_t Recorder::file_bytes() const`.

- [ ] **Step 1: Write the failing tests:**

```
60 poses and 30 snapshots in a second      -> all of them in the file
"once" messages                             -> in the file (a VR player's hands), not in the box
the disk is full or the folder is gone      -> recording stops, the session goes on, the window says why
under 2 GB free at the start                -> refuses, and says so
stop, then start                            -> two files, both readable
the launcher is killed while recording      -> the file is readable up to the last second
4 players, recorded on the host             -> poses of all four
```

- [ ] **Step 2: Implement.** Mode `"full"` in the header, no limits on rate, written once a second on another thread to `recordings\<date> <time>.jsonl`. Names and chat stay out, as in the box. The box goes on as before.
- [ ] **Step 3: The window.** "Record session" near "Report a bug", with the time and size while it runs. Tell the owner to press it on the **host's** PC, because only the host's launcher hears everybody at full rate. The recordings folder opens with one click.
- [ ] **Step 4: Measure** one real 10 minute session: size, and whether anybody felt it. Write the numbers into `HANDOFF_NOTES.md`. The playback plan needs them.
- [ ] **Step 5: Commit** `recorder: whole sessions at full rate`.

---

## Open questions for the owner

1. Is **Delete** fine as the "that was a bug" key?
2. Recordings of players 3 and 4 aren't collected by a bug report today: only the first joiner's files are. Is that enough for now?
3. Should testers be told in the launcher that a report holds a movement recording without names or chat? *Recommended: yes, one line in the report window.*
