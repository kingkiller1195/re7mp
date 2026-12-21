# Balancing the game for two players: the plan

Status, 21 Dec (13.23): **Enemies and Boss fights are built, EXPERIMENTAL, off by default, not run in the game.** Launcher page (Balancing... beside Start) -> `re7mp_balance.json` -> `CFG.bal` in the script. Speed and Items are not built (greyed).

Steps: Normal / Hard (your hits x0.75, you take x1.25) / Very hard (x0.55, x1.5). The numbers are a first guess.

The owner: the game is easy with two people. Balancing is optional and has its own page, with choices for enemies, items, the speed of enemies and boss fights.

## Rules

- Off by default. Off means the game's own numbers, untouched.
- The host's choice counts for both players: the host runs the enemies. The joiner sees what is set, and cannot change it.
- Every change can be undone while playing. The game's own values are read once and put back when it is switched off, on a load, and when the other player leaves.

## What the game already has (from the engine dump; not tried in the game)

`app.EnemyRankParameter`, one set per rank, held by `app.BattleRankManager` and each enemy's `app.EnemyRankManager`:

| Field | Meaning (from its name) | Page row |
|---|---|---|
| `AttackRate` | how hard a **player** hits an enemy (read in re7.exe, `EnemyDamageController.calcDamage`; the name misleads) | Enemies, Boss fights |
| `DamageRate` | how much a **player** takes (`PlayerDamageController.calcDamage`) | Enemies, Boss fights |
| `StunRate` | how easily it staggers | Enemies |
| `AnimationSpeedRateForMove`, `...ForAttack` | how fast it walks and attacks | Enemy speed |

`app.MoldedCommonRankParameter` has the pauses between a Molded's grabs, slashes and threats. `app.GameManager` has the rank itself (`setForceRank`, `getGameRank`, `addRankPoint...`): the game gets harder when you play well.

There is ONE set in use at a time (`BattleRankManager.get_rankParameter`), so enemies and bosses cannot differ at the same moment: the boss choice is used while a boss is within 30 m of a player. So these fields are scaled in both games by the host's choice, not to change health. Health bars, the shared boss pool and scripted health limits then stay as they are.

## Steps

1. **Read only.** Put the live rank, and the parameters of each enemy in the room, in the debug file. This shows which enemies use them (Jack, Marguerite, Mia and Mutated Jack may have their own).
2. **Enemies and bosses.** Scale `DamageRate` and `AttackRate`. Check the joiner's hits: they go to the host's enemy by another way and may skip the rate.
3. **Speed.** Scale the two speed fields. The joiner's copies follow the host's clips, so their clip speed has to be told too, or they will drift. Grabs and scripted moves stay at normal speed.
4. **Items.** Each player gets their own copy of what is found, so two players find twice as much. Fewer: smaller stacks of ammunition, healing and scrap. Never keys or story items, and nothing already in a bag or box.
5. **The page.** Turn the choices on, write them to a file for the script like the death options, and show the host's choice to the joiner.

## For the owner to decide

- What the choices are: a few steps (Normal, Hard, Very hard) or sliders. Suggested: steps first.
- Whether more enemies should appear. Not suggested for the start: spawns are the most fragile part of the sync.
- Whether balancing goes back to normal while one player is spectating.
