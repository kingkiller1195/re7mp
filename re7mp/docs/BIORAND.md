# BioRand 7 seeds in co-op

Written 23 Dec 2026 (13.55). **Stage R1 is built and has NOT been run in a game.** "Read" = seen in BioRand's source, in `re7.exe` or in our own code; "guess" = still to be tried.

BioRand 7 (`github.com/biorand/re7`, MIT licence) is the BioRand team's project. Everything below was read as text at commit `da783a32a1` of `master` (5 Nov 2026). There are no releases or tags; the site may run the `live` branch, which is 9 commits of its own away from `master`. None of its code or text is in this repository, and nobody has contacted its authors.

## What a seed is (read)

The site gives two ZIPs. We take the one called **Patch**; the **Fluffy Mod** one is refused with a sentence that says so.

| In the ZIP | What it is | We |
|---|---|---|
| `re_chunk_000.pak.patch_001.pak` | the changed game files of this seed | install |
| `re_chunk_000.pak.patch_002.pak` (usually there) | shared pictures and models | install, as `patch_000` (below) |
| `reframework/autorun/BioRand7.lua` and `BioRand7/*.lua` | its scripts | install |
| `reframework/data/BioRand7/config.json` | the profile's settings plus `biorand-seed` | install |
| `reframework/data/BioRand7/spawn_groups.json` | timed enemy groups (the list is empty today) | install |
| `config.json`, `*.log`, spoilers | for reading | leave in the ZIP |
| `dinput8.dll` (a debug option) | REFramework | never install |

A seed without scripts (few options on) has only the PAKs and `config.json`; its number is then in the logs.

### Where the second PAK goes

Steam's own file list for RE7 has `patch_002` to `patch_008`, all **0 bytes**, and no `patch_001`. BioRand's guide has the player overwrite the empty 002. We never overwrite a file of the game.

Read in `re7.exe` (the loop at 0x2510de0, the opening of a PAK at 0x2512e20): the game tries 000, 001, 002 ... 099, and stops at the first number **above 0** that does not open. An empty file does not open (16 bytes are read, then "KPKA" and version 4 are checked). 000 may be missing. A later number wins over an earlier one. So while the empty 002 is there only 000 and 001 are ever read: the seed goes to 001, the shared files to 000. The order only matters for a file that is in both; BioRand leaves the shared copy out in that case, and the launcher compares the two tables and refuses if they do share one. **Not tried in the game.** An advantage: Steam's "verify files" puts the empty 002 back, and does not touch 000 and 001.

### Its scripts at run time (read)

| Module | What it does | Same in both games? |
|---|---|---|
| `enemy_drops` | an item when an enemy dies (on by default, also with enemies off) | The dice are the seed number plus the **enemy's own GUID**, so the same enemy gives the same item; the ammo list also depends on the chapter and the amount on the difficulty |
| `em3300_explosions` | old Eveline explodes (only with random or extra enemies) | Dice as above; started by that game's own player |
| `spawn_groups` | brings enemy groups in or out by the player's place and the level's state | No dice. **Each game asks its own enemy generators, by its own player** |
| `random_events` (off by default) | every 90 to 210 s a status, blindness, freeze, size, ammo or enemy effect | Same order in both, **but each game counts its own time** and picks the enemies near its own player |
| `inventory`, `crafting`, `inventory_pause`, `madhouse_saves`, `reload_speed`, `mia_opening_damage`, `em8000_knee_down`, `static_mia` | menus, bag size, saves, the player's own numbers | No dice; each game for its own player |

It sets no globals. Two methods are certainly hooked by both scripts, `app.Item.isCanDiscard` (ours only ever says yes for coins, theirs passes a yes on) and `app.SaveDataManager.newGameInit` (both only listen); REFramework runs both hooks. A few of our hooks are found by name at run time, so more shared ones are possible. That the two scripts get along in one game is a guess.

## What works now

**Launcher, BioRand 7 page** (`src/biorand_seed.*`, `on_seed_add` in `gui_win.cpp`)
- *Add seed ZIP...*: checks the ZIP, says what the seed shuffles and what co-op does not support yet, asks, installs. Refused: unsafe names, unknown files under `reframework/`, the Fluffy ZIP, a file twice, a PAK of the wrong kind, a file that exists already, another mod's PAK patch, a seed put in by hand, no space, a running game.
- The list of what was put in (names, sizes, SHA-256) is `reframework/data/re7mp_biorand.json`. It is written before the first file, so an install that is cut off is undone at the next start of the launcher.
- *Remove seed* deletes exactly those files, each only when unchanged.
- A seed put in by hand is recognised and checked, never deleted.
- The lobby list says "same seed", "NO SEED", "OTHER SEED", "seed unknown" behind each player.

**Same seed on both sides.** The check code is a hash over all files; the name of the person who made the seed is left out of it (and never shown, sent or logged). Launcher to launcher: message 65006, the host passes everybody's on. Script to script: kind 66 (`CFG.biorand`), all four players.
- Clear mismatch (a seed on one side only, two numbers, the same number with other files): the **host's** new game waits in the ready check, with the reason; *Start anyway* in the Insert menu lets it through.
- Could not be read, or an older version on the other side: said, never held.
- A load or Continue is only warned about.

**Key items.** See the audit.

## What a seed may use

| Setting | In co-op |
|---|---|
| Items, key items, extra items and crates, bird cages, recipes, starting inventory, bag size, item stacks | R1: meant to work, not tried |
| Weapon damage, ammo, reload speed; enemy and boss health | Same PAK on both sides, so the same numbers (guess: fine) |
| Enemy drops | Meant to work: the same item in both games; you may each get one |
| **Random or extra enemies** (ON in BioRand's default profile) | **Not supported**: launcher and game say so |
| **Random events** (off by default) | **Not supported**, said |
| **Another starting chapter, shuffled chapters** | **Not supported**, said (BioRand itself refuses shuffled chapters today) |
| Inventory that pauses the game | **Not supported**, said: it stops only that player's game |

So the profile has to be changed on BioRand's site before making a seed: enemies, extra enemies and random events off.

## The audit: every place that names an item, a weapon or a place

BioRand knows 30 key items. **16 stay where they are** (`_preservedVanillaKeyItemIds`): bolt cutters, ox statuette, axe, both fuses, hatch key, red dog head, lantern, both key cards, serum, lit candle, snake key, D-Series arm and head, necrotoxin. **14 can move**, always to a spot reached before they are needed: white and blue dog head, battery, clock pendulum, scorpion key, dissection room key, crow key, crank, both statuettes, power cable, lug wrench, corrosive (5), car key.

| Place in our script | Holds on a seed? | What was done |
|---|---|---|
| Taking a pickup out of the other world (`remove_world_item`: same object name, same place) | Yes: same PAK, same names and places | - |
| `items.SHARE_NAMES` / `SHARE_WORDS`: battery, lug wrench, power cable, dissection room key are one for both | **No.** Normally the lock is minutes away; on a seed the key can lie hours earlier, and if its holder leaves for good the other player can never finish | **Fixed:** the 14 that can move stay in both worlds, one for each player (`CFG.biorand.MOVED`). The lock still opens for both, the second one is a spare |
| ... the 16 that stay | Yes, as in normal play | - |
| `CFG.sharedkey`, dissection room key: opens the door after 60 s for a player without it | **No.** Its flag is the morgue tray's, which holds something else on a seed, so the door would open for nothing | **Fixed:** off for that key; each player has one of their own |
| `CFG.sharedkey`, hatch key | Yes, it stays in place | - |
| `items.is_personal`: knives, handguns, lights, chainsaw, burner fuel | Yes, by id wherever they lie | - |
| The axe (a weapon: the first one takes it) | Yes, it stays in place | - |
| Which key uses are done in the other game (`I.private`) | Yes: it goes by the lock and the key's id, not by where it was found | - |
| Catch-up of a player who is behind (story flags, chapters) | Yes: it gives no items. BioRand moves the "picked up" flag together with the key | - |
| Crates (`P.item_known`: the breaker's item) | Yes: the picking is still the game's own, from changed tables | - |
| Burner fuel (`P.own_fuel`) | Yes | - |
| Coins, bird cages (`coinbox`) | Yes: found by the cage, not by what is in it | - |
| Shotgun statue | Yes: BioRand marks that shotgun "exclude". With "replace weapons" on: not checked | - |
| Jack's leg scene (RemedyL stays) | Yes: marked "exclude" too ("Anti Softlock") | - |
| Birthday tape and Lucas's room (candle, toys, winding key) | Yes: story items there do not move. BioRand also drops the "bag must be empty" check | - |
| `hit_gun_scale`, `CFG.wpn.DAMAGE` | Mostly: a joiner's shot sends the game's own damage record; the fixed table is only the fallback and does not know the seed's numbers | Left as it is |
| Discarding (BioRand lets players discard more) | A weapon or key that is discarded is gone, as with BioRand alone; we put neither on the ground | - |
| Repair kit, lockpicks, steroids, treasure photo | Yes, by id | - |

**Can both players always finish?** By reading: yes, for each of the 30. The 14 that move are in both worlds and never behind something only one player can pass, because doors, drawers, crates and puzzles open in both games. The 16 that stay have the same rules, and the same open risks, as in normal play. Nobody has played it.

## Next

1. Play the Guest House and the Main House on one seed with two players (R1 is done when that works without a missing item).
2. First things to check: does the game start with `patch_000` and `patch_001`, are the pictures of the second PAK there, does a taken item vanish for the other player.
3. **R2, enemies.** What was read makes a small rule possible: all scripts of REFramework should share one Lua state, so ours could reach BioRand's loaded modules (`package.loaded["BioRand7/spawn_groups"]`, `random_events`, `em3300_explosions`) and leave their `update` idle on the **joiner**, without changing a file. The report now says whether that is so (`biorand.biorand_scripts_in_our_lua`). Not built. The swapped enemies themselves are the larger part: our enemy code expects known enemies in known rooms.
   Changing the joiner's `config.json` instead is worse: it is BioRand's file, it would break the check code, and host and joiner can change places.
4. Better than either: a "co-op guest" switch in BioRand. That needs its authors (the owner decides).

## When BioRand changes

- Another key item moves: compare `_supportedKeyItems` minus `_preservedVanillaKeyItemIds` in its `KeyItemLocationModifier.cs` with `CFG.biorand.MOVED` (and `tools/lua_1355_biorand.py`).
- New files in the ZIP: the launcher refuses the seed and names the file; add it to `wanted_name()`.
- Renamed options: `about_settings()` in `biorand_seed.cpp` and `B.unsupported_in` in the script.

## Tests

`py -3.12 tools/lua_1355_biorand.py` (the script); `RE7MP_ONLY_BIORAND=1 re7mp_tests` (the launcher, 16 s, with three launchers in one mock lobby); `RE7MP_ONLY_INSTALLER=1` has the file part too. They use a made-up seed, never BioRand's files.
