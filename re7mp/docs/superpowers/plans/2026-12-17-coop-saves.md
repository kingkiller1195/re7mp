# Co-op saves Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Co-op play saves into a folder of its own, so no single-player save is ever changed.

**Architecture:** The launcher prepares `win64_save_coop` and writes a small "co-op is on" file. The script sets the engine's `SaveMountPath` once, as RE7 starts. Nothing is moved or swapped.

**Tech Stack:** C++17 with std::filesystem, Win32, REFramework Lua.

**Spec:** `docs/superpowers/specs/2026-12-17-coop-saves-design.md`

## Global Constraints
- Nothing in `win64_save` is written, moved or removed by our code.
- A file that is already in `win64_save_coop` is never written over.
- Paths: `./win64_save` and `./win64_save_coop`. Flag file: `re7mp_saveset.json`, written every 5 s, valid for 60 s.
- Texts: **Keep co-op saves separate** (on by default), **CO-OP SAVES**, **Co-op saves are not separate in this session**.
- Lua: no new top-level `local`, game calls through `pcall`. Comments say why, with the build number.
- No personal details in code or notes. A release only with the owner's yes.

## Review Focus
1. The script loads after RE7 read its save list: the player is told, and the folder is not changed. (Task 3)
2. Scripts are reloaded in mid-game: the folder stays. (Task 3)
3. An old flag file after a launcher crash, then RE7 from Steam: single-player saves. (Task 3)
4. The co-op list is pruned against the single-player folder in a session without separation: its entries must survive. (Task 2)
5. Copying is interrupted or the disk is full: no half save under a real name. (Task 1)

The whole test program stops early on Windows, in a test unrelated to this. Task 1 repairs that first.

---

### Task 1: The co-op folder
**Files:** create `src/coop_folder.hpp/.cpp`; modify `CMakeLists.txt`, `tools/build_windows_zig.sh`, `tests/core_tests.cpp`, `.github/workflows/alpha-release.yml`

**Produces:**
```cpp
struct SaveRow { std::string file; int slot = 0; std::filesystem::file_time_type when{}; };  // slot 0 = the autosave
struct CopyOutcome { bool ok = false; std::string why; int placed = -1; };
std::filesystem::path coop_dir_for(const std::filesystem::path& save_dir);   // .../remote/win64_save_coop; empty for any other shape
bool coop_dir_ready(const std::filesystem::path& coop_dir);                  // the first-time window was answered
std::vector<SaveRow> save_rows(const std::filesystem::path& dir);            // the autosave and dataNNNSlot.bin
CopyOutcome prepare_coop_dir(const std::filesystem::path& save_dir, const std::vector<std::string>& ticked);
CopyOutcome copy_to_coop(const std::filesystem::path& save_dir, int slot);   // same number if free, else the lowest free one up to kMaxSlot
```

- [ ] Repair the Windows-only `create_directories("")` failure in the tests, and make the workflow stop on a failing test (`set -o pipefail`). Report any test that already failed.
- [ ] Write `test_coop_folder`: ticked saves and every `data00-N.bin` copied and identical; unticked ones absent; the source folder identical afterwards; an existing co-op file never replaced; a taken slot gives the lowest free one; 15 taken gives `ok == false`; a `.re7mp_tmp` left by an interruption is ignored and cleaned up; `coop_dir_ready` false until everything was copied.
- [ ] Run it: it does not build. Write the code (copy to `.re7mp_tmp`, compare, rename). Run it with Visual Studio and zig: 0 failed checks. Commit.

### Task 2: Session notes
**Files:** `src/engine.hpp/.cpp`, `src/save_sync.cpp`, `tests/core_tests.cpp`

**Consumes:** `coop_dir_for`. **Produces:** `Config::saves_separated` (bool, default false), and `Config::coop_dir`.

- [ ] Test: a slot 0 entry survives `save()`, `load()` and `prune()` while `data000.bin` exists. With `saves_separated = false`, an entry survives an engine start although the single-player slot holds another save.
- [ ] With separation, the engine watches `coop_dir` and notes manual saves and the autosave with partner and time (`Ethan's friend` in `Mode::Loopback`). Without it, the list is left alone. The backup is always made of `save_dir`.
- [ ] The engine writes `re7mp_saveset.json` (`{"coop":true,"time":<unix seconds>}`) at start and every 5 s, and `"coop":false` at stop.
- [ ] Run the tests. Commit.

### Task 3: The script
**Files:** `lua/re7mp.lua`

- [ ] As the script loads: read the flag file. Set the folder when it is fresh, `coop` is true, `getSaveFileDetailTblCount` is 0 and the folder is still `./win64_save`. Read it back. Already `./win64_save_coop`: leave it.
- [ ] Wanted but not done: show **Co-op saves are not separate in this session** for 15 s after the title screen, and put the reason into the bug report.
- [ ] Draw **CO-OP SAVES** while `_IsNowSaveFileMenuDisp` of `app.SaveDataManager` is true (read every 0.25 s) and the folder is the co-op one.
- [ ] Stand-in game: fresh flag, old flag, no flag, list already read, scripts reloaded. Syntax check and `find_lost_locals.py`. Commit.

### Task 4: The launcher
**Files:** `src/gui_win.cpp`

- [ ] Rename the box (ini key `separate_saves`, default 1).
- [ ] **Start** with the box on: RE7 open: ask to close it, or go on with the single-player saves (`saves_separated = false`). Otherwise the first-time window if `!coop_dir_ready`, then start the engine, then RE7.
- [ ] **First-time window:** saves with date and time, Continue and Cancel. Cancel does not start.
- [ ] **List** of co-op saves (row, partner, time) and **Copy a single-player save here...**
- [ ] Try it against a made-up `userdata` folder. Commit.

### Task 5: One real session, then notes
- [ ] Build label, `defaults.json`, `docs/HANDOFF_NOTES.md`, release note text.
- [ ] The owner plays the list under "Tests" and "Still to check" in the spec. Compare `win64_save` before and after.
- [ ] Ask the owner about releasing the alpha.
