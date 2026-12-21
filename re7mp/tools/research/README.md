# Research tools (read only)

They answer "what does the game do here?" from the installed game, without running it. Python 3.12 (`py -3.12`); `pakread/pak.py` needs `compression.zstd` (Python 3.14 or newer, `py -3.15` on the owner's PC); `asmq.py` needs `capstone`.

The game folder is the normal Steam one, or set `RE7_DIR`. It must hold `il2cpp_dump.json` (REFramework: DeveloperTools > dump SDK). **The index files are built from the game, so they are never committed.**

| Tool | Use | Build first |
|---|---|---|
| `dumpq.py` | `types REGEX`, `show TYPE [REGEX]`, `methods REGEX [TYPEREGEX]` | `dumpq.py index` |
| `callq.py` | `calls TYPE METHOD` (what it calls), `who TYPE METHOD` (who calls it) | `callq.py index` |
| `asmq.py`, `hexq.py`, `offq.py`, `strq.py` | code, bytes, field offsets and strings of a method | `callq.py index` |
| `cdump.py` | first look at `reframework_crash.dmp` (run with `-I`) | - |
| `pakread/` | level scripts and prefabs in the .pak: `g.py REGEX`, `fsm.py ENTRY`, `near.py`, `comp.py TYPE`, `path.py`, `names.py` | run inside that folder: `par.py`, `mktypes.py`; `lev.pkl` (the level files) has no build script here: copy it from the owner's PC |
