# Balancing the game for co-op

Status, 23 Dec (13.55): **built, EXPERIMENTAL, off by default, never run in the game.** Launcher: Balancing... beside Start, tabs Presets and Advanced -> `re7mp_balance.json` -> `CFG.bal` in the script. Off = the game's own numbers, untouched.

"Read" below = read in re7.exe or in the game's own files. Everything else is marked as a guess.

## Rules

- The host's choice counts for everybody (kind 59). Joiners see it in the chat and in the script's menu.
- It works while playing. Every number is kept and put back exactly: switched off, during a load, the other player gone, the host silent for 25 s, scripts reset.
- Nothing of it goes into a save. Anything that would is not built.
- Health is never changed, so a scene that starts at a certain health still comes. No damage calls.
- The last fight (Eveline, Em89xx) always has the game's own numbers: a scripted end with little ammunition.
- A hit is scaled once (see below).

## What the game itself does: ten tested steps

`EnemyRankParameter00-09.user` (read). The game moves between them as you play: Easy 0 to 2 (starts at 1), Normal 3 to 6 (starts at 4), Madhouse 8 and 9 (starts at 8). 7 is not used.

| Step | 0 | 1 | 2 | 3 | **4** | 5 | 6 | 8 | 9 |
|---|---|---|---|---|---|---|---|---|---|
| Players' hits (`AttackRate`) | 2.4 | 1.6 | 1.2 | 1.3 | **1** | 0.85 | 0.7 | 0.6 | 0.5 |
| What players take (`DamageRate`) | 0.4 | 0.7 | 0.8 | 0.7 | **1** | 1.25 | 1.5 | 1.75 | 2 |
| Stagger (`StunRate`) | 1 | 1 | 1 | 1 | **1** | 0.9 | 1 | 1 | 1 |
| Enemy speed (three fields, same number) | 0.8 | 0.8 | 0.9 | 0.9 | **1** | 1 | 1.1 | 1.2 | 1.2 |
| Enemies attacking at once (`AttackPermitUserData`) | 1 | 1 | 1 | 1 | **1** | 2 | 2 | 3 | 5 |
| Pause before the next attack, seconds | 8 | 4 | 2 | 1.5 | **1** | 0.5 | 0 | 0 | 0 |

Ammunition: Madhouse halves every box, never below 1 (`ItemManagerSettings`: category 2, rate 0.5). Healing and crafting items come one at a time on every difficulty.

## The presets

Percent of whatever step the game is on. Bosses have their own numbers while one is within 30 m of a player.

| | Relaxed | **Two players (recommended)** | Hard | Nightmare |
|---|---|---|---|---|
| Your hits: enemies / bosses | 90 / 85 | **75 / 70** | 60 / 55 | 50 / 45 |
| Damage you take: enemies / bosses | 100 / 100 | **125 / 125** | 150 / 150 | 175 / 175 |
| Stagger: enemies / bosses | 90 / 95 | **75 / 85** | 65 / 75 | 50 / 65 |
| Speed: enemies / bosses | 100 / 100 | **100 / 100** | 110 / 105 | 115 / 110 |
| More attacking at once | 0 | **1** | 1 | 2 |
| Pause between attacks | 100 | **50** | 0 | 0 |
| Ammunition | 110 | **125** | 115 | 100 |

Why (the game's numbers are read; that they feel right for two is a guess until played):

- **Two players, attacks:** 2 at once and 0.5 s is the game's own step 5: one attacker for each player. Damage taken 125 is step 5 too.
- **Two players, hits 75:** two players deal about twice the damage. 50 would undo all of it, but the ammunition does not double: a pickup vanishes for the other player ("take" is the default), so both live off one supply. 75 = a third more shots, 125 ammunition pays for nearly all of them. Bosses 70: everybody shoots at the one target.
- **Stagger 75:** both players fill one meter on Jack since 13.54. Bosses only 85, because chainsaw Jack must be brought down by stagger AND hurt by hits: both numbers make that fight longer.
- **Hard:** the game's step 6 (0.7 / 1.5 / 1.1, 2 at once, no pause) with the second player on top: 0.7 x 0.85 = 0.6.
- **Nightmare:** step 8 (0.6 / 1.75 / 1.2, 3 at once, no pause) with the second player on top: 0.6 x 0.85 = 0.5. Speed 115, not 120: how the copies follow is untested. Ammunition 100, still twice what Madhouse gives.
- **Three and four players** (box, on by default): one player to two was x0.75; the same step again gives (n / 2) ^ -0.415 = 0.845 for three, 0.75 for four, on hits and stagger. Ammunition is divided by it, and one more enemy attacks for each player.

If "both players get it" is ticked for items, ammunition is doubled already: lower it to about 75.

**Limits.** The launcher and the script hold every choice to its range. What is written also stays near the game's own steps: hits not below 0.35, taken not above 3, speed 0.8 to 1.25, at most 5 at once.

## What can be balanced

| What | Where (host / both games) | State |
|---|---|---|
| Players' hits | `AttackRate`, both | **Built** |
| Damage players take, grabs included | `DamageRate`, both. Scripted deaths are not damage and stay | **Built** |
| Stagger | `StunRate`, both (`EnemyResistParameter.PartsUnit.evaluate`): every meter, torn off limbs too | **Built** |
| Enemy speed | the three speed fields, both; taken over at an enemy's next move. Read by Jack, chainsaw Jack, Mutated Jack, the Molded; not by chainsaw Mia or the insects | **Built**, copies follow (below) |
| Enemies attacking at once, pause | `AIWorldBlackBoard.attackPermitHolder`, host. Groups 0 to 3; 4 hardly changes in the game | **Built** |
| Ammunition | the number in the box as it is picked up (`InteractObjectBase.insertInventry`), each game its own | **Built** |
| Bleed-out time, revive time, distance, health | the mod's own | Exists: "When a player dies", the host's for all |
| Smarter enemies (dodges, counters, back attacks, waits) | `Em****BattleDirective_00-09`, host | Later: the biggest step to Madhouse, but hundreds of values, loaded per chapter, not tried |
| Pause between Molded grabs | `MoldedCommonRankParameter` (30, 10 or 7 s), host | Later: small effect |
| Fire and acid on enemies | `EnemySlipParameter`, both | Later: not read closely |
| Healing strength | `DamageController.recoveryHealth(float)` | Later: a hook would have to change a decimal argument, not proven here |
| Crafted ammunition | `ItemCombineData.ResultItemNum`, both | Later: also what the menu shows; does Madhouse's half apply to it? |
| One gun's damage, reload, player speed | weapon and `PlayerPassiveSkill` files | Later: the two games must agree, and it changes how the game feels to play |
| Healing and crafting items found | they come one at a time | Not useful: 1 cannot be made less without taking it away |
| Boxes and drop tables (`ReliefItemTable`) | both | No: the number of an item lying in the world is saved (`ItemSaveData.Stacknum`) |
| Enemy and boss health | - | No: scenes start at a health, and the shared boss pool compares it |
| The game's own difficulty step | `GameManager.RankPoint` | No: it is saved (`SaveData.RankPoint`) |
| More Molded | spawns | No: the most fragile part of the sync |
| Carrying limits, max health | - | No: saved |

## A hit is scaled once: every way a joiner's hit takes

| Way | Scaled |
|---|---|
| Normal hit (`HIT.R`, "r"): the joiner's game works the damage out, the host writes it into the health | once, by the joiner's game |
| The last blow of such a hit: the host's `addManualDamage` -> `addDamageCore` -> `calcDamage` (read) scales again | was twice; **fixed**: `CFG.bal.unscale` takes the host's part out first |
| Mutated Jack's eyes (`CFG.mjack`), the garage car | once: the joiner's loss is written over. The bursting blow asks for ten times what is left, enough at any setting |
| Stagger of Jack and chainsaw Jack ("j", `CFG.jackdo`) | once, by the joiner's game; the by-hand fallback had no scale and gets the host's (`CFG.bal.stun`) |
| An enemy's strike told to the joiner | once: a fixed number, scaled by the joiner's own `calcDamage` |
| The old guess ("x", `hit_gun_scale`) | not sent since 12.136. From an older joiner the host measures and cancels its own scale: not scaled |

## Speed: how the copies follow

On the host the actions set the clip's speed. A copy's actions do not run, so its clip plays at 1.0 and is put right once a second. While a speed is set, the joiner measures how the host's frame moves on (ten times a second, on the host's clock) and gives its copy 1.0 or the host's speed, whichever fits. Grabs stay at 1.0. The same drift is there today on Easy and Madhouse, where the game's own speed is not 1; that is left as it is.

## Old choices

The three steps of 13.23 keep their meaning (Hard 75 / 125, Very hard 55 / 150, all else 100) if balancing was on; they show as "Custom". If it was off, the recommended preset waits. An older joiner gets the nearest step, an older host's step is understood.

## Read in the next report

`health.balancing`: `preset` and `in_use` the same in both files; `written_now` (the game's number and ours); `counts`: `written`, `put_back`, `pickups_changed`, `last_blows`, `clip_speeds`; `log`; `enemies_with_another_clip_speed` (joiner, only with a speed set).

## For the owner to decide

- Are the presets right? Start with the recommended one on Normal; the first things to feel are the shots per Molded and the ammunition left.
- Should balancing go back to normal while a player is spectating? Now it stays.
