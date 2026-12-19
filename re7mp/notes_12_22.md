# Build 12.22 (27 Nov 2026): guest-house drawers: the gaps in the drawer sync closed, and a report of what each scan saw

Script only (`lua/re7mp.lua`, `data/re7mp/defaults.json` = build 12.22); rebuild `re7mp.exe` so it carries the new script. Release 0.12, **alpha 5** (alpha 4 was published; `ALPHA` in the script moved 4 to 5, the tests that pin it too), protocol v6. **Nothing here has been tried in the real game**; the checks run against the fake game (`tools/lua_smoke_1222.lua`, 17 checks, `RE7MP_ONLY_1222=1`).

## Request

27 Nov 04:48: "The draws are not synced in the guest house, this could be like the inventory issue because the game handles the logic between chapters differently."

## What the files show

- **No file covers the inside of the guest house.** The Chapter 1 files (`ded39aa4`, `46b766db`, build 12.19, 02:27) are about 210 s long and end at the opening cutscene `c01e00_01` with the player outside. In both, `world_sync.counts.seen` is 0: the scan found no drawer, switch or box at all (scans 187 / 163). Doors were found and set in the same files (`doors.counts.applied` 9 / 14), and the button sync saw one object, so `findComponents` itself works in Chapter 1; there was just nothing of these types near the player yet.
- The owner's Chapter 1 file shows 2 changes heard from the friend (a switch and a drawer) with `not_loaded` 505: they were never found here. That is the only trace of a Chapter 1 drawer, and it says nothing about why.
- The 03:42 files (12.20, Chapter 3) show drawers working: host told 23 / applied 10, joiner told 12 / applied 13, `other_chapter` 0, `waiting` empty. The chapter gate (`CFG.prop.apply_one`) is a design rule inherited from the doors: a change from another chapter's timeline is dropped. The doors show it firing at a session start (13 / 10 drops while the games were in different chapters), so it is not broken, but whether it hits the guest house is unknown.
- "The inventory issue" in Chapter 1: the player is `Pl0000_Chapter1` and the inventory object's `_ItemList` is nil there (a known trail line, seen again at 2,539 s in the 12.19 file). That is a different object from a drawer; there is no evidence yet that drawers share it.

## What the code could not survive (data gaps; any of them could differ in a chapter)

1. A drawer / switch / box with **no SaveGUID** (or an all-zero one): `CFG.door.id_of` returned nil and the thing was skipped (`no_id`); only breakables had the name-and-place fallback.
2. Two drawers on **one SaveGUID** (a two-door cabinet): the scan's `seen[key]` kept the first and ignored the second.
3. A drawer's **place** was stored at the first sight and never refreshed: furniture first seen while its room streamed in could stay "far" for good (`NEAR_M` 25 to tell, `APPLY_NEAR_M` 20 to set).

## What 12.22 changes

- `P.id_of` returns a fallback id for every kind: `name<parentname@x,y,z` (to 0.1 m; breakables keep `name@x,y,z`); `P.find` matches a fallback id of any kind by name within `KEY_TOL_M` 1.5 m.
- `P.scan` is two passes: a SaveGUID carried by more than one object in the scan gets `~x,z` (whole metres) added; counters `same_guid`, `fallback_ids`.
- Drawers and switches: `r.x, r.y, r.z` are read again on every scan.
- Report (`health.world_sync`): `last_scan_by_type` (per type: `found`, `usable`, `tracked`, `no_state`, `same_guid`, `without_guid` + `without_guid_examples`, the five `nearest` with name, metres, id, state, watched), `held_rounds` (per reason, telling and setting), `chapter_drops` (first eight, with both numbers) and a journal line for each drop.
- **Unchanged on purpose:** the chapter gate. Relaxing it without evidence could set drawers from another chapter's timeline.

## Tests (`tools/lua_smoke_1222.lua`, 17 checks)

A drawer with an all-zero SaveGUID is known, reported without a GUID, told with the fallback id, and set on the other side even when its place is 0.3 m off; two drawers on one SaveGUID are both watched, the second is told with its place and set alone on the other side; a drawer first seen 200 m away that then stands 3 m away is told when opened; a change from chapter 5 in chapter 3 is dropped and listed with both numbers, one from chapter 3 is set. With rule 1 / 2 / 3 reverted on purpose, 6 / 3 / 1 checks fail.

## What to send back after trying the drawers in the guest house

Both debug files after opening a few drawers there, each side watching the other's. Read `world_sync`:
- `last_scan_by_type.drawers.found` 0: the scan does not see the guest house's drawers (another component type there): then the framework log and a crate probe next to a drawer.
- `found` above 0, `tracked` 0: `no_state` says the state field cannot be read.
- `tracked` above 0, drawer opened, `counts.told` 0: `held_rounds` says which quiet check held it.
- Heard but not set: `counts.not_loaded` (compare `nearest[].id` on both sides), `other_chapter` + `chapter_drops` (the numbers), `too_far`, `settling`.
