# re7mp: start here

Two-player co-op mod for Resident Evil 7 (Steam, the RT / DX12 version). You are a full developer on it: you may diagnose, change, test, commit and push. **This repository is public.**

- `re7mp/lua/re7mp.lua`: the mod (about 72,500 lines, runs in REFramework). `re7mp/src/`: the launcher (C++17). `re7mp/data/re7mp/defaults.json`: default settings and animation clips.
- The **host's** game runs every enemy; the **joiner's** enemies are copies. The other player is a stand-in body, `re7mp_body`. The games exchange short text messages (`net_send` / `net_on`).

## Before you change anything
1. `git fetch`, then `git pull --ff-only` on branch `alpha`.
2. Read `re7mp/docs/WORKING_NOW.md`: another Claude may be working. Claim your work there (see "Two Claudes").
3. Read the newest 2 or 3 entries of `re7mp/docs/HANDOFF_NOTES.md`; grep the older ones for your subject. Plans are in `re7mp/docs/ROADMAP.md`, the code map in `re7mp/docs/JUNIOR_BRIEF.md` (its hard rules 1 to 6 and 8 hold for you; its rule 7 and its checks are for a chat assistant without the repository, not for you).

## How the owner wants it
- Say in plain words what you are doing and changing as you go, so the owner can follow and catch things in the game.
- Only the tests that are needed. Long test runs and whole-file reads waste the owner's limited usage. Never read `re7mp.lua` whole: grep, then read about 60 lines.
- Say what is proven and what is a guess. Nothing is "fixed" until it was seen in the game; an intermittent bug is not fixed after one good run.
- The owner's own settings are everyone's defaults (not the 100 % revive or Slow disk mode). To reach existing players raise `SETTINGS_REV` in `tools/build_defaults.py`.
- No personal data in code, notes or commits: no real names, emails, Steam IDs or user folders.
- Priorities: a softlock first, then frame rate, then polish, then new features.

## Checks (from `re7mp/`)
```
py -3.12 tools/lua_defaults.py      compiles the script, checks defaults and build label
python tools/find_lost_locals.py    no lost locals
python tools/find_lost_settings.py  no settings hidden behind a comment
```
`tools/lua_marg_tape.py`, `lua_marg_pit.py`, `lua_jack_hits.py`, `lua_mjack_eyes.py` cover their own areas (`lua_marg_pit.py` has a known failing check). `tools/lua_smoke_1204.lua` and `lua_smoke_1229.lua` are stale. Launcher: build with Visual Studio's `vcvars64.bat`, then CMake with Ninja, **outside** the repository; `RE7MP_ONLY_INSTALLER=1 re7mp_tests` is the quick installer run (the full C++ run takes minutes and has timing checks that fail at random on Windows).

Questions about the game's own code: `tools/research/README.md`.

## Every change
1. Raise `BUILD` in `lua/re7mp.lua` **and** `"build"` in `data/re7mp/defaults.json` (same value; v0.13 builds are 13.x: 13.999994 was followed by 13.100, then 13.101 and so on). The launcher overwrites a hand-placed script whose build is the same or lower.
2. Comment the change with why and the evidence. No new top-level `local` (Lua's limit of 200 is reached). Every game call in `pcall`.
3. Add an entry at the top of `docs/HANDOFF_NOTES.md`: what was found, what changed, what was NOT tried, what to read in the next report.
4. Commit, `git push origin alpha`. Pushing alone releases nothing.

## Publishing an alpha
**Ask the owner first, every time.** Then: section `## v0.13 alpha N` in `RELEASE_NOTES.md`, `python tools/release_alpha.py bump N`, commit `v0.13 alpha N (13.x): ...`, push. GitHub Actions builds and publishes it; do not wait for it or poll it. Stable releases come from `main` (`bump 0`), never from `alpha`.

## Two Claudes
- One writer at a time on `re7mp.lua`. Claim in `docs/WORKING_NOW.md` (who, area, files, build number), commit and push **the claim first**; if that push is rejected the other one was first: pull and read. Clear your claim when you push the work.
- A claim older than 24 hours with no commits from its owner is dead: ask the owner, then take it over.
- Build numbers and alpha numbers are taken by the claim. Never reuse one that is on GitHub (`git log`, `git tag -l "alpha13-*"`).
- Push rejected: `git pull --rebase`, look at what came in, run the checks again, push. **Never force-push**, never discard the other one's changes, never commit files you did not touch.
- Two sessions at the same time on one PC need two folders (`git worktree add ../re7mp-git-2 -b work-2 origin/alpha`), and merge into `alpha` one after the other.
- Stopping, or running low on usage: commit and push what works, and write under "Unfinished" in `WORKING_NOW.md` exactly where you stopped.

## Lessons that cost a crash or a softlock
- Never `addManualDamage` on weak-spot bosses (Em8000, Em8100): it crashed the host. `pcall` does not catch a native crash.
- Effects and objects must be made from inside a game method, not from the script's frame callback.
- Never jump a level state machine to its end state: what the skipped states do (a fight, a body, a flag) never happens.
- Do not set an enemy copy's MotionFsm state: it falls back to Idle and freezes.
- Prefer moving the stand-in to teleporting a player.
- An opt-in box the owner has ticked hides a bug from the owner: look at the testers' settings in their report first.
- Compare `build` in both players' reports, then find the clock difference between the two files, before reading anything else.
