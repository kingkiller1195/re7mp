# Research tools (read only)

They answer "what does the game do here?" from the installed game, without running it. Python 3.12 (`py -3.12`); `pakread/pak.py` needs `compression.zstd` (Python 3.14 or newer, `py -3.15` on the owner's PC); `asmq.py` needs `capstone`.

The game folder is the normal Steam one, or set `RE7_DIR`. It must hold `il2cpp_dump.json` (REFramework: DeveloperTools > dump SDK). **The index files are built from the game, so they are never committed.**

| Tool | Use | Build first |
|---|---|---|
| `dumpq.py` | `types REGEX`, `show TYPE [REGEX]`, `methods REGEX [TYPEREGEX]` | `dumpq.py index` |
| `callq.py` | `calls TYPE METHOD` (what it calls), `who TYPE METHOD` (who calls it) | `callq.py index` |
| `shared.py` | `TYPE.METHOD ...`: is its code shared with other methods? (a hook on one then goes off for all) | `dumpq.py` |
| `asmq.py`, `hexq.py`, `offq.py`, `strq.py` | code, bytes, field offsets and strings of a method | `callq.py index` |
| `cdump.py` | first look at `reframework_crash.dmp` (run with `-I`) | - |
| `check_states.py` | are the machine and state names in `lua/re7mp.lua` right? One line per row; `-v` what is jumped over, `show NAME` a machine, `steps` work that a look can miss | `py -3.15 check_states.py index` |
| `pakread/` | level scripts and prefabs in the .pak: `g.py REGEX`, `fsm.py ENTRY`, `near.py`, `comp.py TYPE`, `path.py`, `names.py` | run inside that folder: `par.py`, `mktypes.py`; `lev.pkl` (the level files) has no build script here: copy it from the owner's PC |

**Names of level states (13.54, 23 Dec).** Until then `fsm.py` lost the first record of every machine file and printed it as "root": mostly the state the machine starts and waits in. Rows built on that named states that do not exist, or put a machine back to its start. It now reads the file by its layout: all 1,589 machine files to the last byte, and all 181 state names (72 machines) in the reports of 23 December are in it (the old one lacked 56). Copies of `fsm.py` from before that date still have the fault.

After adding or changing a row in `GS.RUN_ON`, `GS.VIA`, `CFG.phring` and the like, run the check. The folder with `lev.pkl`, `types.pkl` and `par.pkl` is given in `RE7_INDEX` (default `pakread/`):
```
set RE7_INDEX=<folder with lev.pkl>
py -3.15 check_states.py index        once (needs the installed game)
py -3.12 check_states.py -v RUN_ON    only the rows that match; no words: all rows
```
`pakread/evmap.py REGEX` (13.211): which script of a level starts which scene; `trigs.py SCENE REGEX` and `findobj.py REGEX`: objects with all their components (a script with `TriggerInAction` waits for its own game's player); `acts.py`: what each step does, with its numbers; `dshow.py LEV REGEX`: the same for a DLC's objects.

"ok" says that the names are right, not that the row does what is wanted: read what is jumped over, and what the state that is set does with the values of its scene (an `AdvancedEnd` can be empty, as in `200_Corpse_Appear`).
