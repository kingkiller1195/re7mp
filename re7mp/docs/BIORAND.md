# BioRand 7 seeds in co-op

Written 23 Dec 2026 (13.55), reviewed the same day (13.60). **Stage R1 is built and has NOT been run in a game**, and no real seed was ever used. "Read" = seen in BioRand's source, in `re7.exe` or in our own code; "guess" = still to be tried.

BioRand 7 (`github.com/biorand/re7`, MIT licence) is the BioRand team's project. Everything below was read as text at commit `da783a32a1` of `master` (5 Nov 2026). There are no releases or tags; the site may run the `live` branch, which is 9 commits of its own away from `master`. (Looked at again on 23 Dec: `master` has not moved, the lists of key items below are still right.) None of its code or text is in this repository, and nobody has contacted its authors.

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

Read in `re7.exe` (the loop at 0x2510de0, the opening of a PAK at 0x2512e20): the game tries 000, 001, 002 ... 099, and stops at the first number **above 0** that does not open. An empty file does not open (16 bytes are read, then "KPKA" and version 4 are checked). 000 may be missing. A later number wins over an earlier one. So while the empty 002 is there only 000 and 001 are ever read: the seed goes to 001, the shared files to 000. The order only matters for a file that is in both; BioRand leaves the shared copy out in that case, and the launcher compares the two tables and refuses if they do share one. **Not tried in the game.**

How sure that is (read a second time for 13.60, `re7.exe` of 23 Oct 2026, places without the 0x140000000):

| Claim | Where | Sure? |
|---|---|---|
| The names are `<re_chunk_000.pak>.patch_%03d.pak`, the count starts at 0 and ends at 99 | 0x2510dcc to 0x2510e6a, text at 0x5c1fcb0 | Yes |
| A number that does not open ends the loop only when it is above 0 | 0x2510e5b (`test r14d, r14d; jg`) | Yes |
| An empty file does not open | 0x2513052 to 0x251307c: 16 bytes, "KPKA", 4 | Yes |
| A later number is asked first, the game's own PAK last | each PAK gets a number from a counter that goes down (0x25138ee to 0x251392e; it starts at 0x30000 for patches and at 0x40000 for the game's own), the list is sorted by it, lowest first (0x2511040), and the search takes the first hit (0x2511d33 to 0x2511d83) | Yes |
| Nothing else (REFramework, a check of the game) gets in the way of 000 | not looked for in REFramework; its log has no word about PAKs | Guess |

If it were wrong all the same: the game starts, because a PAK that is not read changes nothing; the seed itself (001) works, as in BioRand's own guide; only the shared pictures and models would be missing (an item without a picture or an invisible one). That is the thing to look at in the first test. An advantage: Steam's "verify files" puts the empty 002 back, and does not touch 000 and 001.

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
- *Remove seed* deletes exactly those files, each only when unchanged. (13.60) A script or settings file that was changed gets the ending `.re7mp-old`; a changed PAK is left alone (it is Steam's or another mod's by then).
- A seed put in by hand is recognised and checked, never deleted.
- The lobby list says "same seed", "NO SEED", "OTHER SEED", "seed unknown" behind each player.

**Same seed on both sides.** The check code is a hash over all files; the name of the person who made the seed is left out of it (and never shown, sent or logged). Launcher to launcher: message 65006, the host passes everybody's on. Script to script: kind 66 (`CFG.biorand`), all four players.
- Clear mismatch (a seed on one side only, two numbers, the same number with other files): the **host's** new game waits in the ready check, with the reason; *Start anyway* in the Insert menu lets it through.
- Could not be read, or an older version on the other side: said, never held.
- A load or Continue is only warned about.
- (13.60) The launcher compares the contents of an installed seed with its list at every start of the launcher (sizes alone do not show an exchanged file). A difference, or another PAK patch beside the seed, makes it "not checked" for everybody, in the lobby and in the game.
- **Hole: a save made on another seed.** Neither the game's save nor our list says which seed it belongs to. Two players with the same seed B who load a save of seed A are told "same seed". Plan: the launcher notes the check code when it sees a save written (the co-op saves already have a list, `CoopEntry` in `save_sync.hpp`), and the script says it at a load. Not built.
- Two players with exactly the same name in a lobby of 3 or 4 are one for the script's check (the launcher's goes by Steam ID and is right).

**Key items.** See the audit.

## The installer, reviewed (13.60)

Read again as somebody who wants to break it. C++ that was changed here has **not been compiled** yet; the tests for it are in `test_biorand_seed`.

| What could go wrong | Before | Now |
|---|---|---|
| A second copy of the launcher opened during an install | It saw "half-way" and took the files out while the first one wrote them | A lock file (`re7mp_biorand.lock`, Windows deletes it by itself, also after a crash): one launcher at a time |
| A file appears between our check and our rename | Overwritten (a rename replaces on Windows) | The rename fails when the name is taken |
| Power cut right after an install | Files of the right size with nothing in them, called "installed" | Every file is written through to the disk; contents are compared at each start |
| Changed `config.json` or script, then *Remove seed* | Left in place: seen as "a seed put in by hand", so no new seed could be added, and the others were told this game has a seed | Kept as `.re7mp-old` |
| A drive or folder that cannot be asked | "Not there": a PAK place counted as free, a file as deleted | Counts as taken / not deleted |
| A PAK whose file list points outside the file | Installed; the game reads that list at its start | Refused |
| Steam updates the game | Nothing said. A patch file of the update was called "not a file of the game", with the advice to take it out | Said on the page (the sizes of `re7.exe` and the main PAK are in the record); the advice is only for what a player put there |
| Start with half a seed, or after files were changed by hand | Started | Looked at again first; asked when it is not whole |
| Out of memory or a lost drive during the work | The page said "no seed", also to the other players | What is half-way is taken out, then looked at again |
| Names: `..`, drive letters, links, other folders, other case, twice the same | Refused or never written | The same; also Windows' device names (`nul.lua`) and more than 4096 names |

Still true, on purpose: a seed's scripts run in the game, so a harmful ZIP could do what any REFramework script can (the question before the install says so). Deleting the whole `reframework` folder also deletes the list; the PAKs then have to be taken out by hand (`re_chunk_000.pak.patch_000.pak` and `patch_001.pak`), the page names them.

## The host's seed for everybody (13.66)

The host adds the seed once; everybody else's launcher asks "<host> plays with BioRand seed N. Get it from them?" and one click gets it, checks it and puts it in. `src/seed_share.*` (the transfer), `engine.cpp` section 2b, the BioRand page and the BioRand row on the main page (`show_seed_status`, `on_seed_act`, `seed_arrived` in `gui_win.cpp`). **Tested with several launchers in a pretend Steam lobby and over TCP on one PC. Never tried over real Steam, nor with a real seed.**

- **What is sent:** the installed files, each only if it still matches the kept list. Not a copy of the ZIP: that would take the same space again on the host's drive, and the ZIP's logs and settings name the person who made the seed. `config.json` goes out without `username` and `tags`; the check code never counted them.
- **How:** the receiver pulls. It asks for a stretch, the host answers with exactly that. So nothing is sent that was not asked for, and going on after a lost link (or a restarted launcher) is asking from where it was. Pieces of 8 KB with a CRC, SHA-256 of each file while it is written, one second try for a file that came wrong.
- **The game comes first.** The seed goes out last in every pass. The receiver asks for less as soon as answers take 80 ms longer than the quickest one, which keeps Steam's and the router's queues short. While somebody is in the game the host sends 64 KB/s at most, to all together.
- **Measured** (pretend Steam line of 256 KB/s, 40 ms, the host's position 20 times a second): 45 ms late without a transfer, 46 ms with one in the game (worst 47); the first position of a game that begins in the middle of a transfer was 110 to 200 ms late. With nobody in the game the line is used to 97 to 100 %. A 6 MB/s line: 4.4 to 4.9 MB/s. TCP on one PC: 76 MB/s. Steam is said to allow about 256 KB/s unless told otherwise (guess, not measured): 100 MB would then take about 7 minutes.
- **Limits:** those of a ZIP (1 GB a file, 1.5 GB in all), 64 files, 32 MB for a script or settings file, the free space of the game's drive plus 64 MB.
- **Where:** `reframework/data/re7mp_seedget/<offer>/0, 1, 2 ...`, under names no program runs. Installed by a second name for the same file (a hard link), so a failed install loses nothing; the folder is deleted afterwards.
- **Older launchers** get nothing new: the packet type is their own "default: ignore", a joiner says hello only to a host that told its seed, and a host offers only to a joiner that said hello. After 25 s without one the host reads "their launcher is too old".

**Safety.** The receiver treats everything as hostile: the offer is judged like a ZIP (only the names in `wanted_name()`, each once, sizes), then every file against it, then all checks of a ZIP again, then `install_seed()` with its undo. Only from the host of the same lobby, only after the click, only for the list that was shown (a changed seed has to be clicked again): its whole text is compared at the click, during the transfer and right before the install, because the short id in the packets can be made the same for two lists (a review did it in 0.43 s).
**One install for each yes** (`SeedInstallGate`): the window asks, the engine confirms, then it begins; a Cancel or a host that left before that wins. When the host changes, a seed that is still coming or waits for RE7 to close is dropped with a line in the log. Its files stay and are not sent again if the same seed is offered later; they are deleted when they are 3 days old (at the launcher's start) or with Remove seed.
**The old seed goes last:** free space, the places of the PAKs and files in the way are checked before it is taken out (`replace_seed`). The launcher does not close or update itself while a seed is being put in or taken out.
**What one player can cost the host:** the list once in 1.5 s, requests of 4 KB or more, 64 of them open.
**Scripts.** A seed's Lua scripts run in the receiver's game. They are the same files in every seed of one BioRand version (they are built into its program; only the PAKs and the two .json files differ), so their SHA-256 is compared with BioRand's versions of 1 Oct to 5 Nov 2026 (`kKnownScripts`). The question says "BioRand's own, unchanged" or "NOT ones this launcher knows". Unknown ones can still be taken: they may just be newer. "No" is the ready answer the first time per host, and always for unknown scripts. **What remains:** a PAK is game data and cannot be judged; and somebody who gets a player to click Yes on unknown scripts can run Lua in that game.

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
| Made one for both in 13.59: **crow key** (`TalismanKey`), **scorpion key** (`MorgueKey`), **both statuettes** (`SilhouettePazzlePiece`, `...OldHouse`: the "eagle" and "spider" puzzles) | **No**, all four can move | In `MOVED`: each player's own on a seed, whatever the lists say |
| ... **lantern** (`Lantern`), **winding key** (`SpringCoil`) | Yes: the lantern stays in place, the winding key is not one of BioRand's key items | In `CFG.biorand.STAY`: one for both, as in normal play |
| ... a name that is added to the lists later | Not known | **Each player's own** on a seed until it is put into `MOVED` or `STAY`; `tools/lua_1355_biorand.py` fails and names it. `items.name_shared` asks this itself, so new code that uses it is covered |
| ... the 16 that stay | Yes, as in normal play | - |
| `CFG.sharedkey`, dissection room key: opens the door after 60 s for a player without it | **No.** Its flag is the morgue tray's, which holds something else on a seed, so the door would open for nothing | **Fixed:** off for that key; each player has one of their own. (13.60) The same for every lock that is added to `CFG.sharedkey.LOCKS`, also for "press the reader with the other player's card" |
| Made one for both in 13.75: **captain's key** (`CabinKey`) | Yes: like the winding key it is in neither of BioRand's key item lists | In `CFG.biorand.STAY`: one for both, as in normal play |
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
3. **R2, enemies and events**: the plan below.
4. Better than either: a "co-op guest" switch in BioRand. That needs its authors (the owner decides).

## Plan for R2: random enemies and events

Not built. The rule is the one of the whole mod: **the host's game decides, the joiner's shows it.** What was read in BioRand's source is marked (read).

| Step | What | Needs | Size |
|---|---|---|---|
| 0 | R1 played through the Guest House and the Main House by two people. The report must say `biorand_scripts_in_our_lua = true`: all of R2 below stands on that (a guess until then) | a real seed | - |
| 1 | **Timed groups, old Eveline's explosions:** idle on the joiner. BioRand keeps its objects in a local (read: `context.features`, no global), but each module is a class in `package.loaded["BioRand7/..."]`, and its `update` is looked up there on every call. Ours replaces `update` of `spawn_groups` and `em3300_explosions` by one that does nothing while this game is a connected joiner, and calls the original otherwise. No file is changed, and host and joiner may change places | step 0 | small |
| 2 | **Random events:** the order comes from the seed, the time from each game's own clock (read). The host's module runs; at each start it is told (kind 66, a new first letter, which older versions ignore) and the joiner calls the module's own `start(kind)`. Events on the player (blindness, freeze, size, ammo) then act on both. Events on enemies (speed, invisible, weak, strong, paused) only on the host; the joiner's copies follow. Invisible has to be passed on by itself | 1 | medium |
| 3 | **Swapped enemies, one kind for another:** the same PAK swaps them in both games, so the same enemy stands in the same place (guess). First only watch: log each enemy of a seed (kind, name, does the joiner's copy find it). Allow kinds that our enemy code knows, name the others in the launcher | a report from a seed with "random enemies" on | medium |
| 4 | **Extra enemies and the multiplier:** they come from the game's own generators, with names our code has never seen; how many live at once decides the frame rate and the messages. A limit, chosen by the owner after step 3 | 3 | large |
| 5 | **Bosses and fixed scenes** (Jack, Marguerite, Mia, the car, Mutated Lucas): refuse a seed that touches them until each has been played. Hard rules hold: no damage by script on Em8000 and Em8100, no jumps in level machines | 3 | large |
| 6 | Take the parts that work out of "not supported" in `about_settings()` and `B.unsupported_in`, one by one | each step | small |

Order: 1 and 2 are worth doing first; they need no new enemy code. Rejected: changing the joiner's `config.json` (BioRand's file, it breaks the check code, and the roles can change).

## When BioRand changes

- Another key item moves: compare `_supportedKeyItems` minus `_preservedVanillaKeyItemIds` in its `KeyItemLocationModifier.cs` with `CFG.biorand.MOVED` and `STAY` (and `tools/lua_1355_biorand.py`).
- New files in the ZIP: the launcher refuses the seed and names the file; add it to `wanted_name()`.
- New versions of its scripts: seeds then say "NOT ones this launcher knows". Add the SHA-256 (line ends as LF, first 32 digits) of each `_Data/reframework/autorun/**.lua` of the new commit to `kKnownScripts` in `biorand_seed.cpp`; numbers only, no text of theirs.
- Renamed options: `about_settings()` in `biorand_seed.cpp` and `B.unsupported_in` in the script.

## Tests

`py -3.12 tools/lua_1355_biorand.py` (the script); `RE7MP_ONLY_BIORAND=1 re7mp_tests` (the launcher, about 90 s, with launchers in mock lobbies; also the progress bars); `RE7MP_ONLY_INSTALLER=1` has the file part too. They use a made-up seed, never BioRand's files.
