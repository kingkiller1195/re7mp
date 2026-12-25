# The DLC: what is different, and what to do once it is installed

Written 24 Dec 2026 (build 13.88) from the engine dump and the game's code only. **Nothing here was run**; when it was written the DLC was not installed. What is a guess says so. The older list of hooks that Not a Hero and End of Zoe skip is in `ROADMAP.md`, "DLC".

## In short

| DLC | Number in our script | Distance from the main game | Main work |
|---|---|---|---|
| Daughters | 32 (`Chapter7_4`) | small: normal rooms, scenes, Jack and Marguerite of its own | scenes for both, who is chased, two endings |
| Nightmare | 31 (`Chapter7_3`) | medium: one manager runs waves, traps and score | the wave and the traps come from the host; scrap for each player |
| Bedroom | 29 (`Chapter7_1`) | medium: one manager runs the whole room | one room, one Marguerite, "who lies in the bed" |
| Not a Hero | 35 (`Chapter8`) | large: own enemies, spawner, player, save, missions | a second set of hooks |
| End of Zoe | 37 (`Chapter9`) | large: own enemies, player, save; fists | a second set of hooks, fist hits |
| 21 (30), Ethan Must Die, Jack's 55th | - | later | 21 is one player at a table |

**Order:** Daughters, Nightmare, Bedroom, Not a Hero, End of Zoe. (Daughters is now first: it is the closest to what already works, so it shows quickest what the main game's sync does in a DLC.)

## First look at the real files (24 Dec, both Banned Footage volumes are installed on the owner's PC now)

Read from the two paks, nothing run. The files have the same format as the main game's, so the same reader works.

| Pak | Episodes | Level scripts |
|---|---|---|
| 529930 | Bedroom (`Chapter7_1`), Nightmare (`Chapter7_3`) | 154, 42 |
| 530610 | 21 (`Chapter7_2`), Daughters (`Chapter7_4`) | 107, 70 |

**Daughters is built like the main house:** one story counter (`c07_4_Main`, 0 to 850), named flags (`c07_4_Main_GetRope`, `_UseRope`, `_GetClothes`, `_EnterMainHole`, `_LucasEvent` ...), scenes `c07e40` to `c07e48`, and separate scripts for Jack (`Em3002_Controll_*`) and Marguerite (`Em3102_Controll_*`).
**First to check in the game:** `GetKeyItem1`, `GetKeyItem2`, `MegGivesKey_Clone` (keys), `KidsRoom*` (clothes), `JackEnterPlayRoom` / `JackKnockDoor` (the hiding part), `StairsBlock`, `GarageEvent`, `EndSetUp` (which ending). The test copies do not have the DLC files yet (`twin.py provision`).

## Bedroom, read in the level's files (24 Dec, nothing run)

- **Who lies in the bed is about one player.** `PL_BedIn` (and `RestraintBeltReturn`, `MotherAttackOK`, `MotherComingSoon`) went through the flag sync: with A in the bed, B's game took B for lying in it. Not shared any more (13.94).
- **Marguerite's visits** are picked by `300_Mother_CentralPoint` when that game's own timer is over (`TimeOver`; `BedRoomManager`), or when a player solved something (`300_Common_ComeBack` the clock, `300_Fork_ComeBack` the plate, `300_Question_ComeBack` the bottle rack: shared since 13.94). It asks `PL_BedIn`: not in the bed = `DeadEvent`.
- **The check of the room:** each game asks its own things (`BedRoomMonitoringGimick.isMotherCheckOK`). `resetGimickAndInventory` takes the items of that game's player only. Best place: `checkGimickNG`, the joiner takes the host's answer.
- **Never set** (they move my own player): `FSM_PlayerBedAction`, `SetBedIn`, `BedOut`, `ArmLock`, `SetBedOut`.
- **Questions** `Question_01` to `_04`: `QuestionSelect` -> `Answer01`..`04`. The other game's choice menu (`BedRoomQuestionBehavior.ChoiceHandle`) would stay open: how to close it is not known.
- **The owner decided (24 Dec):** (1) "Both must lie down": whoever is not in the bed when she comes is caught, as in the normal game (rule `300_Mother_CentralPoint`, 13.94, NOT run yet); (2) a failed check hits BOTH: items, health, and the room put back in both games; (3) the one in the bed answers her. With both in the bed that is taken as: whoever lay down first (say so if it was meant otherwise). Built and seen in two copies (13.94, `CFG.bedroom`, kind 80): the joiner's bottle rack out of place was found in the host's game too; the first answer closes the other one's menu; who stood in the room was caught, the one in the bed was not, game over in both. Not seen: the punishment scene of a failed check, the items taken in both.

## 21: what a sync needs (24 Dec, read and looked at in two copies; NOTHING built)

(25 Dec) Somebody may merge a 21 mode of their own: `MERGE_21.md`.

**The owner has his own plans for 21: it is the last episode to be done. Do not design it without him.** His rule: nobody is teleported in 21 (`CFG.tp.SEATED`, 13.94).

- **Chapter 30**, `c07_2_MainFlow` (100 at the first table). Both games start in step (same scenes `c07e25_00` / `_01`, same story step), both sit at their own table at the same place (53.8, -0.6, 33.9).
- **Each game shuffles its own deck.** Round 1 in A: player 6 and 3, the other man 8 and 4; in B: 3 and 10 against 7 and 9.
- **The table:** three `app.CardGameMaster` under `CardGameManager`, only the drawn one is in use (`CardGameManager.NowMaster`). Bet types: finger, electric, saw.
  - Cards: `PlayerCardList`, `BankerCardList`, `StockCardList`; a card is `Number` (1 to 11), `Pos` (0 stock, 1 banker, 2 player), `Face` (0 down, 1 up). The order of the stock is the order they are drawn in.
  - Dealing: `startLayout(pl1, pl2, bk1, bk2)` calls `shuffle(...)` (the four numbers can be given). Best place to give both games one deck: after `shuffle`, write the host's order. Not tried.
  - Drawing: `CardGameManager.takeCard` -> `CardGameMaster.takeCard(PosType)` (also from the level's `CardGameTakeCard`). Standing: `setPlayerNoTakeCard`, `setBankerNoTakeCard`. The other man decides in `thinkBankerTakeCardPhase` (`BankerThinkResult`).
  - Round: `Round`, `setRoundStart`, `takeCardPhaseStart`, `openCard`, `setResult` (`PlayerResult`: none, win, lose, draw), `setTorture`, `setRoundEnd`. Turn machine: `CardGameTurnStart` (state `PL_Draw` = the player's turn).
  - Trump cards: `useItemPre` / `useItemMain(PosType, ItemType)`, `Status.UseItemList`, hands in `CardGameManager.PlayerHandItemList` / `BankerHandItemList`, target other than 21 = `burstNum`.
- **Bets and harm:** `CardGameManager.playerBet`, `bankerBet`, `playerLife`, `bankerLife`, `playerFingerCutNum`, `bankerFingerCutNum`, `playerElectricDamageLv`, `bankerElectricDamageLv`; the saw: `sawGauge`, `sawMachine`; `killCount`; `isLatestResultPlayerWin`.
- **A fault seen today:** the talk between the turns (`c07e25_73`, `c07e25_91`) is started in the other game by hand, 12 to 37 s off, because the two tables are not at the same point. In Bedroom scenes started like that had nobody in them (13.94, `SCENE_RULES` "own"); most likely the same cure here, whatever the plan is.
- **Not known:** whether one table's win moves the other game's `c07_2_MainFlow` on (it is a story counter, so the story sync most likely carries it); Survival and Survival+.

## What we already have

- The start of an episode waits for both players, and the Banned Footage menu is not taken for a start (12.54, 12.55).
- A DLC counts as its own story, not as a tape (`CFG.who.in_dlc`, 12.69), so scenes are played for both.
- Daughters: Jack catching Zoe is sent as a death (`c07e48_00`). The lighter and the Bedroom's lantern are not shared: each player has one.
- Bedroom: the first answer to Marguerite counts for both (`FG.ANSWER_WORDS`).
- The last real playtest was 6 Dec. Since then the host runs every enemy, so its fault list is partly out of date.
- **The script does not name a single one of the managers below.** Whatever works in them today works through the general sync only.

## Daughters (`Chapter7_4`)

- **Player:** Zoe (`Pl3400`). **Enemies:** Jack `Em3002`, with a brain, grab and doors of his own (rest, wander, "call from mother"); Marguerite before (`Em3800`) and Lucas (`Em3900`).
- **What decides the ending:** `Chapter7Manager.Chapter7_4_Memory` (`IsCheckKeyPick`, `IsCheckPC`, `IsCheckTrophy`, `IsBadEndCleared`, `IsTrueEndCleared`). The PC, the trophy and the key must be one for both, or the two games go to different endings.
- **Plan:** (1) the three flags through the flag sync, checked by name; (2) `Em3002` in the list of enemies the host runs, with his grab (`Em3002Grapple`) like Jack's in the main house; he changed games 14 times in 4 minutes on 6 Dec; (3) hiding: his search must know both players (`IsPLSafeZone`, `IsInPlayerExistAreaRestOrder` ask about "the player").
- **Both ends:** each game writes only its own clear data; nothing is copied into the other's save.

## Nightmare (`Chapter7_3`)

- **One boss of everything:** `Nightmare.NightmareGameManager`: `CurrentWaveState` (Wave1 to Wave5, Clear), `IsRush`, `IsWaveTransition`. The level script reports through `fsm.Nightmare.SendCurrentWaveState`, `SendWaveRushStart`, `SendWaveTransitionStart` / `End`.
- **Its enemies do not come through the action we hook.** The main game uses `fsm.EnemyGenerate`; here it is `fsm.Nightmare.NightmareEnemyGenerate` (not its child), which asks `EnemyGeneratorManager.requestSpawn` / `requestSuspend` / `requestResume` / `requestKill`. So the joiner's game most likely spawns its own wave besides the host's copies. **Check this first.**
- **Traps:** `NightmareTrapUnitBase.requestCraft` -> `isCraftAble` (fails with `Failed_Cost`) -> the trap object. Kinds: turret, wire, gas, oil can. `NightmareTrapManager` counts them (`DictTrapCraftNum`), and at a new wave `handlerOnChangeWaveState` runs. The trap's place is `TrapIndex`.
- **Money and score:** scrap is an item of its own in the game's screens (`JunkParts...`); the score comes from wave, kills, scrap left and items made (`makeResultScoreData...`).
- **Plan:** (1) the wave is the host's: the joiner's script waits at the wave step and takes the host's `WaveState`; (2) no spawns of its own on the joiner; (3) a trap made by one is made in the other game too, by `TrapIndex` + `TrapID`, without taking scrap there; trap hits and use go through the host; (4) each player has their own scrap, and both get the reward at the end of a wave (a proposal, for the owner to decide); (5) the last wave's clock (`LastWaveTime`) is the host's; (6) the workbench is a menu: nobody else is stopped by it.
- `CFG.bal` (two players) may be needed more here than anywhere: the waves are counted for one player.

## Bedroom (`Chapter7_1`)

- **One boss of everything:** `BedRoom.BedRoomManager`: `IsBedLoop` (lies in the bed), `IsArmLock` (tied), the timer until Marguerite comes back (`startMotherReturnTimer`, `getMotherTime`, `checkMotherTimerOver`), how often she hurt you (`addDamageCount`, `MaxDamageCount`).
- **How she checks the room:** each thing you can move has a `BedRoomMonitoringGimick` (`isMotherCheckOK`). `checkGimickNG` counts what is not as it was, and she goes to the one that matters most. After a failure `resetGimickAndInventory` puts the room back **and takes your items away**.
- **Questions:** `BedRoomQuestionBehavior` (three answers, one right).
- **Plan:** (1) one timer, the host's; (2) every movable thing is one state for both, so both games find the same faults; (3) **the bed rule:** the game knows one patient. Proposal: when she comes, one of the two must lie in the bed and the other one hides out of her sight or is caught; only the one in the bed is asked. This is the owner's decision; (4) a failure resets the room in both games in the same moment, and the items of both; (5) her visit is a scene per game today: she must be the host's Marguerite in both.
- **Danger:** a reset in one game only takes the key item from one player and leaves it in the other's room: a dead end. So (4) comes before anything nice.

## Not a Hero (`Chapter8`)

- **Player:** Chris (`Pl1000`). **Enemies of its own:** `CH8Em4000`, `4090`, `4100`, `4200`, `4400`, `4450`, `4460`, `4500` (the last is Lucas's changed form: a guess), with a `CH8EnemyGenerator`, `CH8EnemyPool` and `CH8EnemySpawnInfo`; the level script spawns them with `fsm.CH8EnemyGenerate` (not a child of ours: our hook never runs).
- **What the main game does not have:** air (`CH8PlayerAirController`: at zero the player dies by its own `doDie`), bad air in areas (`CH8GameManager._currentContaminationLevel`), night vision, turrets (`CH8Gunturret`), the tram, bombs on the arm with a clock, missions and a shop (`CH8MissionManager.buyArticle`), coins.
- **Plan:** (1) a table of hooks "main / CH8 / CH9" and only the row of the running chapter is installed; (2) spawns, deaths, player damage, guns (`CH8PlayerGun` replaces `shoot`, `tryAttack`, `tryAimStart`); (3) air and bad air stay each player's own; filters and air tanks for both; (4) missions, doors, lifts and the tram from the host; coins and the shop each their own; (5) the clocks are the host's.
- **Saves:** `CH8SaveManager` and `CH8SaveMenu` are not ours at all. Until they are looked at in the game, co-op in it writes nothing on the joiner.

## End of Zoe (`Chapter9`)

- **Player:** Joe (`Pl9000`). **Enemies of its own:** `CH9Em5700`, `5800`, `5850`, `5901`, `6400`, `6700`, `7500`, `7550`, `7700`, `7800`, `7900`. Which one is the swamp man and which the alligator has to be seen in the game.
- **Fists:** `CH9PlayerKnuckleWeapon` is a gun to the engine (child of `WeaponGun`), with `setLeftKnuckle`, `setRightKnuckle`, `setFootStomp`; the gauntlet changes the weapon number; finishing moves are chosen by `CH9PlayerFinishMoveChecker` (behind, on the ground).
- **Carrying Zoe:** `CH9PlayerEventActionManager.processCarryEm6800...`: one of the two carries her, the other sees it (as with Mia's scenes).
- **Also of its own:** things that break in stages (`CH9BreakGimmick`), item drops (`CH9ItemDropManager`), the boat, throwing spears, the timed extra missions (`CH9EverywhereManager`: leave out), `CH9SaveManager`.
- **Plan:** (1) the same hook table; (2) fist hits: does `DamageController.addDamageCore` see them? If yes, the damage works already and only the look is missing; (3) his fists on the other player's body; (4) spawns; (5) carrying Zoe; (6) the last fight.

## What to do on the day it is installed

Before anything: a copy of the save folder. A DLC never writes into the main game's co-op save.

1. **Say so, then** a new engine dump, the list of level files (`tools/research`), and for every DLC chapter the machines and scenes by name. (About the base game we know them; about the DLC nothing.) Half of the guesses above are settled there, without playing.
2. **One player alone, with the developer probe**, each episode once from start to end: which managers wake up, flags, scenes, enemies.
3. **Two linked copies on this PC**, per episode:

| Check | Daughters | Nightmare | Bedroom | Not a Hero | End of Zoe |
|---|---|---|---|---|---|
| Both start together, both see each other's body | x | x | x | x | x |
| Host's enemies on the joiner, none twice | Jack | wave 1 | Marguerite | first Molded | first Molded |
| The joiner's hit counts, the enemy dies in both | - | x | - | x | x (fists) |
| The enemy goes for the joiner too, grab seen by both | x | x | x | x | x |
| Scenes start together, skip together | x | - | x | x | x |
| The special rule | PC, trophy, key, both endings | wave number, trap, scrap, last clock | timer, room check, reset | air, bad air, clock, tram | carrying Zoe, break stages |
| Death, retry | both | both | both | both | both |
| No main save touched | x | x | x | x | x |

4. Fix per episode, one alpha each, then a playtest by two people.

## For the owner to decide (nothing waits on it now)

1. Nightmare: scrap for each player on their own, or one purse for both?
2. Bedroom: may the second player hide when Marguerite comes, or must they be tied up in a second bed (there is only one)?
3. 21: the second player watches, or leave it out?
4. Both players must own the DLC. Only one owner: refuse kindly at the start?
