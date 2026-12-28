# Balancing the game for co-op

Status, 23 Dec (13.55, reviewed in 13.60): **built, EXPERIMENTAL, on by default since 13.9994 (the owner's word; off before).** Launcher: Balancing... beside Start, tabs Presets and Advanced -> `re7mp_balance.json` -> `CFG.bal` in the script. Off = the game's own numbers, untouched.

"Read" below = read in re7.exe or in the game's own files. Everything else is marked as a guess.

## Rules

- The host's choice counts for everybody (kind 59). Joiners see it in the chat and in the script's menu.
- It works while playing. Every number is kept and put back exactly: switched off, during a load, the other player gone, the host silent for 25 s, scripts reset.
- Nothing of it is written into a save. Anything that would be is not built. One thing follows from it, though: the game's own difficulty points (`GameManager.RankPoint`, saved) rise with the damage a player does and fall with the damage a player takes (read), so harder numbers lead the game to ease off by itself.
- Health is never changed, so a scene that starts at a certain health still comes. No damage calls.
- **Paused while one player is left** (13.60, the owner's decision): when a player has been dead and spectating for 10 s and only one is alive, every number but the ammunition is the game's own again; 2 s after somebody is back alive the chosen ones return. Being down does not count, nor does a load or a stall. Decided by the host; with three or four players only the last one alive pauses it.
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
| Your hits: enemies / bosses | 90 / 85 | **75 / 80** | 60 / 55 | 50 / 45 |
| Damage you take: enemies / bosses | 100 / 100 | **125 / 115** | 150 / 150 | 175 / 175 |
| Stagger: enemies / bosses | 90 / 95 | **75 / 90** | 65 / 75 | 50 / 65 |
| Speed: enemies / bosses (13.86) | 103 / 100 | **108 / 105** | 115 / 110 | 120 / 115 |
| Marguerite in the old house and the pit, toughness (13.86) | 120 | **150** | 150 | 140 |
| Mia, toughness / her hits (13.9996, the owner) | 100 / 100 | **125 / 125** | 100 / 100 | 100 / 100 |
| More attacking at once | 0 | **1** | 1 | 2 |
| Pause between attacks | 100 | **50** | 0 | 0 |
| Supplies found (ammunition, healing, crafting) | 130 | **160** | 140 | 115 |

Why (the game's numbers are read; that they feel right for two is a guess until played):

- **Two players, attacks:** 2 at once and 0.5 s is the game's own step 5: one attacker for each player. Damage taken 125 is step 5 too.
- **Two players, hits 75:** two players deal about twice the damage. 50 would undo all of it, but the ammunition does not double: a pickup vanishes for the other player ("take" is the default), so both live off one supply. 75 = a third more shots, 125 ammunition pays for nearly all of them. Bosses 80 (13.60, was 70): a quarter more shots, which 125 ammunition pays for exactly. Why not lower: see below.
- **Stagger 75:** both players fill one meter on Jack since 13.54. Bosses only 90, because chainsaw Jack must be brought down by stagger AND hurt by hits: both numbers make that fight longer.
- **Hard:** the game's step 6 (0.7 / 1.5 / 1.1, 2 at once, no pause) with the second player on top: 0.7 x 0.85 = 0.6.
- **Nightmare:** step 8 (0.6 / 1.75 / 1.2, 3 at once, no pause) with the second player on top: 0.6 x 0.85 = 0.5. Speed 115, not 120: how the copies follow is untested. Ammunition 100, still twice what Madhouse gives.
- **The percent come on top of the step the game is on, and that is not always 4** (13.60, next section). At step 6 the recommended preset gives hits 0.53, taken 1.9 and three attackers with no pause: about Madhouse. Hard gives 0.42 and 2.25; Nightmare 0.35 and 2.5, both held by the limits.
- **Three and four players** (box, on by default): one player to two was x0.75; the same step again gives (n / 2) ^ -0.415 = 0.845 for three, 0.75 for four, on hits and stagger. Ammunition is divided by it, and one more enemy attacks for each player.

(13.86) The owner: "she needs more health on the pit fight", "the balancing should add more enemy speed to the mix". Her health itself stays the game's (scenes start at a health); 150 = she takes one and a half times the shots. Saved settings that were just an older preset become today's (`balance_refresh`).

(13.65) The owner did not feel 125 % of ammunition: in a session of 28 minutes seven boxes were changed, mostly by one bullet. Hence 160 and all supplies.

If "both players get it" is ticked for items, ammunition is doubled already: lower it to about 75.

**Limits.** The launcher and the script hold every choice to its range. What is written also stays near the game's own steps: hits not below 0.35, taken not above 2.5 (13.60, was 3: a strike of 350 would take 1050, all of a player's health), speed 0.8 to 1.25, at most 5 at once.

## Presets of your own (13.65)

On the Presets tab: change numbers on the other two tabs, type a name, Save. Up to 20, in `re7mp.ini` (`[balance_presets]`), listed under the built-in ones; the same name writes over it, "Delete this preset" takes it away. The name is what both players read in the game. Only the host's launcher keeps them. A saved built-in preset with the supplies of before 13.65 becomes today's (`balance_refresh`), not "Custom".

## Each boss (13.63)

The owner: Molded are right for two players, chainsaw Jack is far too easy. Every boss has two numbers of his own on top of the numbers for boss fights: how tough (50 to 250 %) and how hard he hits (50 to 200 %). Hits on him are divided by the first; his stagger only by its root, because chainsaw Jack must be hurt AND staggered. Only chainsaw Jack is changed in the presets: 130/110, **160/120**, 160/120, 150/115. That is a first guess, no fight was measured. Molded and other enemies never use these numbers. With two bosses near, the nearer one counts. Launcher: Balancing, tab "Each boss".

## Supplies and players apart (13.998)

| Option (key in `re7mp_balance.json`) | Range, neutral | How |
|---|---|---|
| Ammunition, healing, crafting (`ammo`, `heal`, `craft`) | 50-200 %, 100 | at the pickup, each game its own; an older file has one number for all three |
| Each kind of ammunition (`t_hand`, `t_shot`, `t_magnum`, `t_mg`, `t_gren`) | 50-200 %, 100 | on top of `ammo`; told with kind 84 |
| Pause between the Molded's grabs (`grab`) | 25-400 %, 100 | host only: `GrappleIntervalTime` of the Molded's board (7 s on the step tried) |
| Friendly fire (`ff`) | 0-200 %, 0 = off | the shooter works out the damage; never below 1 health |
| Bleed-out, revive time, health after it (`bleed_s`, `rev_s`, `rev_hp`) | 40 s, 3 s, 30 % | at these three numbers every player's own from the in-game menu counts |
| Both players get every item (`both`) | off | wins over each player's own item setting while balancing is on |

**Chainsaw Jack's open core** uses a damage sum of its own that knows no multiplier (`Em8010Core.calcDamage`): scaled by `CFG.bal.core_install` since 13.998. Up to 13.997 his "tougher" was only felt in the stagger.

## What two games showed (reports of 23 Dec, build 13.57, two players, balancing off)

- **Two good players push the game to its hardest Normal step by themselves.** The host's game took 0.70 of what it was handed, on three kinds of enemy (150 -> 105, 40 -> 28, 18 -> 13; host 1544 to 1956 s): only step 6 has 0.7. The joiner's hits of 70, 35, 18 and 27 fit 0.7 too, and are 100, 50, 30 after the fight with Mutated Marguerite, where both went down (the last part is a guess from the sizes). Each game counts its own points, so the two players can be on different steps.
- **Mutated Marguerite (Em3600, 15000 health): 279 s; the joiner did 5300, the host 9600. Five times somebody was down** (joiner 3, host 2), all in this fight. At 70 / 125 it would have taken about 400 s with a quarter more damage taken: too much for the preset everybody is told to use, so 80 / 115 / 90 (about 350 s).
- **Nobody went down in the 30 minutes before it**: the old house, Marguerite (Em3100, two meetings), the nests (Em5510: 11 to 84 s each) and the insects. The numbers for enemies stay.
- A Molded (Em4000, 3000 health): half of it gone in 15 s, 600 by the joiner and 900 by the host. At 75 about 40 s for a whole one.
- Chainsaw Jack: the log begins in the middle of the fight. No numbers.

One session of one pair: enough to correct a number, not to prove one.

## What can be balanced

| What | Where (host / both games) | State |
|---|---|---|
| Players' hits | `AttackRate`, both | **Built** |
| Damage players take, grabs included | `DamageRate`, both. Scripted deaths are not damage and stay | **Built** |
| Stagger | `StunRate`, both (`EnemyResistParameter.PartsUnit.evaluate`): every meter, torn off limbs too | **Built** |
| Enemy speed | the three speed fields, both; taken over at an enemy's next move. Read by Jack, chainsaw Jack, Mutated Jack, the Molded; not by chainsaw Mia or the insects | **Built**, copies follow (below) |
| Enemies attacking at once, pause | `AIWorldBlackBoard.attackPermitHolder`, host. Groups 0 to 3; 4 hardly changes in the game | **Built** |
| Ammunition, healing and crafting items | the number as it is picked up (`InteractObjectBase.insertInventry`), each game its own. Healing and crafting since 13.65: they lie there one at a time but stack in the bag (herb 5, bottle 3, gunpowder 10), so the part over adds up to a second one | **Built** |
| Bleed-out time, revive time, distance, health | the mod's own | Exists: "When a player dies", the host's for all |
| Smarter enemies (dodges, counters, back attacks, waits) | `Em****BattleDirective_00-09`, host | Later: the biggest step to Madhouse, but hundreds of values, loaded per chapter, not tried |
| Pause between Molded grabs | `MoldedCommonRankParameter` (30, 10 or 7 s), host | Later: small effect |
| Fire and acid on enemies | `EnemySlipParameter`, both | Later: not read closely |
| Healing strength | `DamageController.recoveryHealth(float)` | Later: a hook would have to change a decimal argument, not proven here |
| Crafted ammunition | `ItemCombineData.ResultItemNum`, both | Later: also what the menu shows; does Madhouse's half apply to it? |
| One gun's damage, reload, player speed | weapon and `PlayerPassiveSkill` files | Later: the two games must agree, and it changes how the game feels to play |
| Fewer healing and crafting items | they come one at a time | Not useful: 1 cannot be made less without taking it away |
| Boxes and drop tables (`ReliefItemTable`) | both | No: the number of an item lying in the world is saved (`ItemSaveData.Stacknum`) |
| Enemy and boss health | - | No: scenes start at a health, and the shared boss pool compares it |
| The game's own difficulty step | `GameManager.RankPoint` | No: it is saved (`SaveData.RankPoint`) |
| More Molded | spawns | No: the most fragile part of the sync |
| Carrying limits, max health | - | No: saved |

## A hit is scaled once: every way a joiner's hit takes

| Way | Scaled |
|---|---|
| Normal hit (`HIT.R`, "r"): the joiner's game works the damage out, the host writes it into the health | once, by the joiner's game |
| The last blow of such a hit: the host's `addManualDamage` -> `addDamageCore` -> `calcDamage` (read) scales again | was twice; **fixed**: `CFG.bal.unscale` takes the host's part out first (13.60: the whole number, the game's own step in it). With balancing off it is still twice (x0.7 at step 6): the kill sync then ends the enemy a moment later |
| Mutated Jack's eyes (`CFG.mjack`), the garage car | once: the joiner's loss is written over. The bursting blow asks for ten times what is left, enough at any setting |
| Stagger of Jack and chainsaw Jack ("j", `CFG.jackdo`) | once, by the joiner's game; the by-hand fallback had no scale and gets the host's (`CFG.bal.stun`) |
| An enemy's strike told to the joiner | once: a fixed number, scaled by the joiner's own `calcDamage` |
| The old guess ("x", `hit_gun_scale`) | not sent since 12.136. From an older joiner the host measures and cancels its own scale: not scaled |

## Speed: how the copies follow

On the host the actions set the clip's speed. A copy's actions do not run, so its clip plays at 1.0 and is put right once a second. While a speed is set, the joiner measures how the host's frame moves on (ten times a second, on the host's clock) and gives its copy 1.0 or the host's speed, whichever fits. Grabs stay at 1.0. The same drift is there today on Easy and Madhouse, where the game's own speed is not 1; that is left as it is.

## Old choices

The three steps of 13.23 keep their meaning (Hard 75 / 125, Very hard 55 / 150, all else 100) if balancing was on; they show as "Custom". If it was off, the recommended preset waits. An older joiner gets the nearest step, an older host's step is understood.

## Read in the next report

`health.balancing`: `preset`, `paused` and `in_use` the same in both files; `counts.pauses`; `written_now` (the game's number and ours); `counts`: `written`, `put_back`, `pickups_changed`, `last_blows`, `clip_speeds`; `log`; `enemies_with_another_clip_speed` (joiner, only with a speed set).

## For the owner to decide

- Are the presets right? Start with the recommended one on Normal; the first things to feel are the shots per Molded and the ammunition left.

## The DLCs (13.107)

A tab of their own, "how tough" and "how hard they hit" (50 to 250 % and 50 to 200 %, 100 in every preset):

| Row | Key | Counts when |
|---|---|---|
| Not a Hero: enemies | `nah` | chapter 35, no boss near; on top of the numbers for enemies |
| Not a Hero: Lucas | `lucas` | Em4500 within 30 m; on top of the numbers for boss fights. Before 13.107 he had those of ordinary enemies (he is in no boss list) |
| End of Zoe: enemies | `zoe` | chapter 37 |
| End of Zoe: the swamp man | `swamp` | Em6400. His ship fight ends with the grapple, not with his health |
| Nightmare: Molded | `night` | chapter 31 |
| Nightmare: both Jacks | `njacks` | Em3001, Em8001 |

Bedroom, Daughters, 21, Ethan Must Die and the birthday have no row: nothing there to balance, or a mode with rules of its own. Tougher means hits divided by it and stagger by its root, as for the bosses.
