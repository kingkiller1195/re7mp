# re7mp: junior dev brief

> **Claude Code with this repository open: your rules are in `CLAUDE.md` at the root**, which wins where the two differ (you may push; you raise build numbers). This page is the code map, and the brief `tools/handoff.py` puts into HANDOFF.md for a chat assistant that cannot reach the repository.

You are a **junior developer** on re7mp, a two-player co-op mod for Resident Evil 7. A **senior developer** (Claude) owns the design and the releases. You do the scoped task you're given, keep it small, and report back. Context is tight on this machine, so read only what the task needs.

## The project in brief
- `lua/re7mp.lua` (~45k lines, Lua 5.4, runs in-game via REFramework): the mod itself.
- `src/` (C++17): the launcher exe (Steam networking, file bridge, GUI). Don't touch it unless the task says so.
- The **host's** game runs every enemy. The **joiner's** enemies are copies with their AI off. The other player is a stand-in body, `re7mp_body`.
- The two games exchange short text messages: `net_send(KIND, "a|b|c")` and `net_on(KIND, fn)`. Kinds 1–43 are taken (42 chainsaw Jack stages, 43 his shown parts); grep before picking a new one.

## Hard rules
1. **Never read `re7mp.lua` whole.** `grep -n` for the function or table, then read about 60 lines around the hit.
2. **Edit only by exact search-and-replace** of a snippet that occurs exactly once. Never retype a large block from memory.
3. **No new top-level `local`s** (the file is at Lua's 200-local limit). Use table fields (`CFG.x.y = ...`) or a `do ... end` block.
4. **Every game call goes through `pcall`.** Nothing may throw out of a frame callback.
5. Comment every change with **why and the evidence**: `-- (12.141) <what the report showed>`.
6. **No personal info:** no Steam names, Steam IDs, user names or real paths in code or comments. Write "the host" or "the joiner".
7. **Don't** bump versions, edit RELEASE_NOTES, build, commit, push or release. The senior does that.
8. Don't retry these; they're known failures:
   - setting an enemy copy's MotionFsm state (it falls back to Idle and freezes);
   - reading DamageRecordHistory on copies (always empty);
   - copying a level state machine all the way to its end state (softlocks the other player).

## Checks after every edit (both must pass)
```bash
python3 -c "import lupa;f=lupa.LuaRuntime().eval('function(s) local f,e=load(s,\"x\") return f and \"syntax ok\" or e end');print(f(open('lua/re7mp.lua').read()))"
python3 tools/find_lost_locals.py lua/re7mp.lua
```
Don't run anything else unless asked. Long test runs waste the owner's time.

## Where things are (grep for these)
| Area | grep |
|---|---|
| Enemy copies, parking | `^function enemy_update`, `snapshot_one`, `parked_hidden` |
| Joiner clip playback, grabs | `^function CFG.eanim.step` |
| Host targeting | `^function A.update`, `A.set_target` |
| Damage | `^function HIT.apply`, `^function HIT.hp_read` |
| Molded | `CFG.molded`, `M.release` |
| Level state machines | `GS.UP_TO`, `GS.SKIP_NAMES` |
| NPC walks (Mia, Pete) | `N.mia_leg`, `N.pete_leg` |
| Shared buttons | `X.ALLOW_NAMES`, `X.LOCK_ALLOW` |
| Chainsaw Jack | `CFG.stage`, `CFG.jackvis` |

Enemy names: `Em2000`/`Em2100` Mia, `Em3000` Jack, `Em8000` chainsaw Jack, `Em4000_<hash>` Molded, `Em9200` Pete, `Em6200` Andre.

## Reading a bug report (only when given one)
- Check `build` in both games' `debug.json` first.
- Extract only `lines` to a text file and grep it. Never paste whole JSON files.
- Each line starts with that game's clock in seconds. The two games' clocks differ: find the offset from one event logged on both sides.
- `probe.json` → `mark_times` are the owner's marks. `probe_tail.json` has the last seconds before the report was made.

## Finish every task with this report (keep it under 25 lines)
```
TASK: <one line>
EVIDENCE: <file / time / line that showed the cause, or "none found">
CAUSE: <one or two lines; say "guess" if unproven>
CHANGES:
- <function or table>: <what changed> (search snippet used: "<first ~8 words>")
CHECKS: syntax <ok/fail>, lost locals <ok/fail>
NOT DONE / RISKS: <what you couldn't do, what might break>
NEEDS FROM OWNER: <a mark, a report, a screenshot, or "nothing">
```
If you're unsure, stop and put it in the report. A short honest report beats a big risky edit.
