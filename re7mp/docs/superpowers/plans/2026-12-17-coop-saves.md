# Co-op saves Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Co-op play uses its own set of RE7 saves, so it never changes a single-player save or autosave.

**Architecture:** A new, window-free class `SaveSets` swaps the files of the live save folder with a store beside it and can finish any interrupted swap. The launcher calls it on Start, after Stop, on closing and on opening. The Lua script only draws a banner.

**Tech Stack:** C++17 with std::filesystem, Win32, REFramework Lua.

**Spec:** `docs/superpowers/specs/2026-12-17-coop-saves-design.md`

## Global Constraints
- Nothing is removed from the live folder until a complete copy exists elsewhere and has been read back the same.
- Files of a set: `data000.bin` and `dataNNNSlot.bin` (any three digits). Every other file is never touched.
- Store: `<steam>/userdata/<id>/418370/re7mp_saves/`.
- Box text: **Keep co-op saves separate**, on by default. Banner text: **CO-OP SAVES**.
- No swap while `re7.exe` runs. The backup at Start is made with the box on or off.
- Lua: no new top-level `local`, game calls through `pcall`. Comments say why, with the build number.
- No personal details in code or notes. A release only with the owner's yes.

## Review Focus
1. RE7 is started between the check and the swap, and locks a file: the swap is undone and says so. (Task 2)
2. Steam or the player changes the live folder while a swap is half done: the backup holds those files before recovery goes on. (Task 2)
3. The waiting set is empty or its folder was deleted by hand while the state says it has saves: refuse, never install nothing over something. (Task 2)
4. The co-op list is pruned against the single-player set: entries must survive a session without separation. (Task 3)
5. Start is pressed again straight after Stop, before the swap back ran: it must end up in co-op with nothing lost. (Task 4)

## Files
- Create `src/save_sets.hpp`, `src/save_sets.cpp`: sets, swap, recovery, lists.
- Modify `CMakeLists.txt`, `tools/build_windows_zig.sh`: add `save_sets.cpp`.
- Modify `src/engine.hpp/.cpp`, `src/save_sync.cpp`: the autosave in the list, and no pruning without separation.
- Modify `src/gui_win.cpp`: box, status line, first-time window, list, Start / Stop / close / open.
- Modify `lua/re7mp.lua`: the banner.
- Test: `tests/core_tests.cpp`. `tools/save_cloud_test.ps1` exists already.

The whole test program stops early on Windows, in a test unrelated to this. Until Task 1 repairs that, run a single test the way `RE7MP_ONLY_RESIGN` does in `main`.

---

### Task 0: The Steam Cloud test (the owner, on one PC)
Nothing below starts before this is answered.

- [ ] Run `tools/save_cloud_test.ps1 -Step start`, start RE7 from Steam, look at the Load screen, load the one save, let it autosave, close RE7, run `-Step look`.
- [ ] Run `-Step end`, start RE7, check the Load screen and Continue, close, run `-Step look`.
- [ ] Read `report.txt`. **Pass:** the removed files stayed away in the first look, and every save is "same as the original" in the second (the autosave may differ if RE7 wrote it). **Fail:** stop, and ask the owner about turning Steam Cloud off for RE7.

### Task 1: Tests that count
**Files:** `tests/core_tests.cpp`, `.github/workflows/alpha-release.yml`

- [ ] Find the `create_directories` call that throws on Windows (an empty path) and make that test use a folder under `tmp`.
- [ ] In the workflow, replace `./build/re7mp_tests | tail -1` with `set -o pipefail; ./build/re7mp_tests | tail -1`, so a failing test stops the release.
- [ ] Build and run all tests. Expected: no `FAILED` line. Report tests that already failed before this work; do not hide them.
- [ ] Commit.

### Task 2: `SaveSets`
**Produces** (`namespace re7mp`, `src/save_sets.hpp`):

```cpp
enum class SaveSet { Single, Coop };
struct SetFile { std::string name; int slot = 0; std::filesystem::file_time_type when{}; };  // slot 0 = the autosave
struct SwapResult { bool ok = false; std::string why; };                                     // why: in words, for the log
bool is_set_file(const std::string& name);
std::filesystem::path store_for(const std::filesystem::path& save_dir);  // .../418370/re7mp_saves; empty when the path has no such shape

class SaveSets {
public:
    SaveSets(std::filesystem::path save_dir, std::filesystem::path store, std::filesystem::path backup_root, std::filesystem::path coop_list);
    SaveSet live() const;
    bool unfinished() const;   // a swap was interrupted
    bool set_up() const;       // the first-time window was answered
    std::vector<SetFile> files(SaveSet set) const;  // from the live folder or the store, whichever holds it
    SwapResult set_up_with(const std::vector<std::string>& coop_names, const std::string& stamp);  // moves the ticked files
    SwapResult swap_to(SaveSet target, const std::string& stamp);  // already there = ok, nothing done
    SwapResult recover(const std::string& stamp);                  // finishes or drops an interrupted swap
    SwapResult copy_to_coop(int single_slot, int& placed);         // same number if free, else the lowest free one up to kMaxSlot
    std::function<bool(const char* step)> before_step;             // tests only: false = the program "dies" here
};
```

**Decided**
- `state.json`: `{"format":1,"live":"single","to":"","step":"","set_up":false}`, where `step` is `""`, `"capture"` or `"install"`. Written as a temporary file, then renamed. Unreadable state: refuse every swap and say so.
- `swap_to`: back up with `backup_save_folder(save_dir, backup_root, stamp, 10)`; write `capture`; copy the live set to `<set>.partial`, compare, move the old `<set>` to `<set>.old`, rename the new one; write `install`; remove the live set files; copy the target in; compare; write `live = target`, `step = ""`.
- `<set>.old` stays until the next capture of that set.
- A failure during `install` (a locked file, a full disk) puts the captured set back before returning `ok = false`.
- `recover`: back up first. `capture`: remove `.partial`, and if `<set>` is missing rename `<set>.old` back; live is unchanged. `install`: install the target again.
- File times are kept (`fs::copy_file`), because the lists show them.
- `coop_list` (`re7mp_coop_saves.json` in the data folder) is copied into the store when co-op is captured and back when co-op is installed.
- The store gets `READ ME.txt`: which folder is which, and "close RE7, then copy the files in `single` into `remote\win64_save`".

- [ ] Write `test_save_sets(tmp)` with these checks, using small text files as saves:

```cpp
// there and back: every file identical, data00-1.bin never touched, 016Slot included
CHECK(s.swap_to(SaveSet::Coop, t1).ok && s.live() == SaveSet::Coop);
CHECK(s.swap_to(SaveSet::Single, t2).ok && snapshot(dir) == before);
// die before every step in both directions, then a new SaveSets recovers: both sets complete
for (int n = 0; n < steps; ++n) CHECK(die_at(n) && recovered_single == before && recovered_coop == coop);
// changed while interrupted: the changed file is in the newest backup
CHECK(backup_has(root, "data003Slot.bin", "changed"));
// the store's single folder was deleted by hand: refused, the live co-op files are still there
CHECK(!s.swap_to(SaveSet::Single, t3).ok && snapshot(dir) == coop);
// an empty co-op set (first time, nothing ticked) is allowed
CHECK(fresh.set_up_with({}, t1).ok && fresh.swap_to(SaveSet::Coop, t2).ok && fresh.files(SaveSet::Coop).empty());
// two accounts: two stores; a path that is not a userdata path: empty
CHECK(store_for(acc1) != store_for(acc2) && store_for("C:/x").empty());
// copy_to_coop: slot taken -> lowest free; all 15 taken -> false
```

  and, on Windows only, one save held open without sharing during `install`: `!ok`, and the live folder equals `before`.
- [ ] Run it: it must fail to build (no `save_sets.hpp`).
- [ ] Write `save_sets.hpp/.cpp`, add the file to both build lists.
- [ ] Run it: 0 failed checks, with Visual Studio and with zig.
- [ ] Commit.

### Task 3: The co-op list
**Files:** `src/save_sync.cpp`, `src/engine.hpp/.cpp`, `tests/core_tests.cpp`

**Produces:** `Config::saves_separated` (bool, default false). `CoopEntry.slot == 0` means the autosave.

- [ ] Test: an entry with slot 0 survives `save()` and `load()`, and `prune()` keeps it while `data000.bin` exists. An entry survives an engine start with `saves_separated = false` although its slot holds another save.
- [ ] Run it: fails.
- [ ] With `saves_separated`, the engine also notes a change of `data000.bin` (partner and time; the checksum is not used to drop it, as it changes all the time). Without it, the engine neither prunes nor adds entries. In `Mode::Loopback` the partner is `Ethan's friend`, and saves are noted without a connected player.
- [ ] Run it: passes. Commit.

### Task 4: The launcher
**Files:** `src/gui_win.cpp`

**Consumes:** everything from Tasks 2 and 3.

- [ ] Rename the box (ini key `separate_saves`, default 1) and add the status line from the spec.
- [ ] **Opening:** `recover()`, then `swap_to(Single)` when RE7 is not running. While RE7 runs, try again from the timer.
- [ ] **Start:** RE7 open and co-op not live: ask "Close RE7 and try again" or "Go on with the saves that are in place". Otherwise the first-time window if `!set_up()`, then `swap_to(Coop)`, then the engine with `saves_separated = true`, then RE7. A failed swap shows `why` and does not start. If the engine then fails to start, swap back.
- [ ] **Stop:** a flag makes the timer call `swap_to(Single)` once the engine has stopped and RE7 has been gone for 5 seconds. Start clears the flag.
- [ ] **Closing:** RE7 not running: swap back first. Running: warn that the saves come back the next time the launcher opens, and let the player stay.
- [ ] **First-time window:** the saves with date and time, known co-op ones ticked, Continue and Cancel. Cancel does not start.
- [ ] **List** of the co-op saves (row, partner, time), and **Copy a single-player save here...**, enabled only while stopped.
- [ ] Write `re7mp_saveset.json` (`{"live":"coop"}`) into the data folder after every change, for the script.
- [ ] Run the launcher against a made-up `userdata` folder: first time, Start, Stop, Start again at once, kill it in co-op and reopen. Compare the files each time.
- [ ] Commit.

### Task 5: The banner
**Files:** `lua/re7mp.lua`

- [ ] Read `_IsNowSaveFileMenuDisp` of `app.SaveDataManager` every 0.25 s. When it turns true, read `re7mp_saveset.json` once. While it is true and `live` is `coop`, draw **CO-OP SAVES** at the top centre.
- [ ] Syntax check, `tools/find_lost_locals.py`, and one run in the stand-in game: drawn only with the menu open and co-op live.
- [ ] Commit.

### Task 6: One real session, then notes
- [ ] Build label, `defaults.json`, `docs/HANDOFF_NOTES.md`, and the text for the release notes.
- [ ] The owner plays one short co-op session: the Load screen, the banner, restarting RE7 in mid-session, Stop, then the single-player autosave. Check the files before and after.
- [ ] Ask the owner about releasing the alpha.
