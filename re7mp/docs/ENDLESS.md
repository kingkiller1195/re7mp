# Endless Nightmare: the plan

The owner's idea, 28 Dec 2026: "an endless mode for nightmare a bit like cod zombies". **Version one is built (13.122, 29 Dec): "Then", point 1 below: one player, a round counter, off by default, NOT released** (HANDOFF_NOTES, 13.122; the code: `CFG.endless`). Step 0 (the loop test) was run on 28/29 Dec on 13.117: **the loop works** without a reload, for one player. Result at the end of this file.

## How it should play
- Rounds 1 to 5 are Nightmare as it is. After the last rush of round 5 it goes on with round 6 instead of the results.
- Later rounds: the same waves again, harder: more health and damage, shorter waits. Not many more enemies at once (see "Limits").
- Boss rounds: a Jack comes in waves 2 and 5 already. Later both at once, if that turns out to be safe.
- Money is scrap, the shop is the workbench, as now. Prices go up with the rounds.
- Revives as now. Everybody down ends the run. The end shows the round, kills and revives; the best round is kept.
- Later, if wanted: a reward in `UNLOCKS.md` for a round reached.
- Not in the first version: mystery box, perks.

## What the game has (READ in the level's files, 28 Dec)
- One main script, `c07_3_MainFlow`, with steps that only go forward: 100 tutorial, 200 / 300 / 400 / 500 / 600 = waves 1 to 5, 250 / 350 / 450 / 550 / 650 = the end of each, 700 = results.
- Each wave has its own spawn groups (`Molded_Wave3`, `Molded_Wave3_Rush` ...), its own scripts (`wave03_EnemyFsm`, `Fsm_wave03_LastRush`) and a `300_WaveFolderControl` kind of switch.
- The last rush: respawning is forbidden for the wave's group, the light turns to night, and when all are dead `N_EnemyCheck_Activate` comes on. That starts `N_Fsm_FadeInOut`: clock, scrap bonus, clean-up.
- `NightmareGameManager.CurrentWaveState` (Wave1 to Wave5, Clear) is what traps, score and rewards listen to.
- So a second pass needs, for each wave: step flags off, main script back, wave scripts back at their first state, spawn points usable again, respawning allowed again.

## Step 0: the loop test
One copy of the private rig, nothing of the mod changed.
1. Reach the end of a wave the normal way, then send the main script back to an earlier wave.
2. Yes only if: Molded come out again and attack, the last rush comes, the wave ends by itself, scrap and clock work, and the next wave starts by itself.
3. Then the real case: from the end of wave 5 (650) back, without the results page.

Result: at the end of this file.

## Then
1. (BUILT, 13.122) **Loop, one player**: from 650 back instead of on to 700, with a round counter of the mod's own.
2. (BUILT, 13.123: health, hits and the boss rounds 11, 16, 21; and, 13.124, both Marguerites in rounds 6 and 26; NOT the waits and the prices) **Harder rounds**: health and damage through the balancing that exists (`BALANCING.md`), waits, prices.
3. (BUILT in 13.137, NOT TRIED in the game; without the two Marguerites) **Both players**: the host decides and tells the round; the joiner follows. The mod's story sharing only knows "forward" (`CFG.flow`, `CFG.waves`), so it must learn this one way back, and must not take the joiner's older step for a lag. Needs a message kind.
4. (BUILT in 13.137, NOT TRIED) **Retry, leaving, reconnecting**: a retry starts at round 1; who reconnects gets the round.
5. **End page, best round, a box in the menu** (BUILT, 13.123, as a line on the Nightmare tape).

## Limits
- The number of bodies is fixed (`EnemyPool`: 11 seen on the host). Adding to its list by hand froze a game. Later rounds get tougher and faster, not bigger.
- Missing Molded were a bug from wave 2 on (fixed in 13.99998, seen in two copies only). Long runs will test that much harder.
- Dead bodies, traps and dropped items pile up over a long run: memory and frame rate have to be watched.

## Result of the loop test (28/29 Dec, one copy, 13.117, test scripts only)
**SEEN**
- Wave 5 played to its real end (`650_EnemyCheck_Activate` came on), no results page, back to wave 1: announcement, clock, Molded, last rush, wave end, and wave 2 started by itself.
- Wave 4 back to wave 2: Molded, the last rush and Jack (full health, died) came again; wave 3 followed by itself with its enemies on its second visit.
- Jumps straight to any wave work too (100 to 600), and one from the middle of a wave with a Molded alive.
- After the jumps: memory 7.2 GB, no growth in 13 minutes; about 3,100 to 3,200 objects. No crash.
- When the player was dead (most likely the scissors Jack's execution), the normal results page came.

**What a jump back needs** (each one was needed; without it that part stayed dead)
1. The flags `c07_3_Main_WaveN-1End` / `-2End` of the wave and all later ones off (and `c07_3_Main_Last`).
2. Every object of those waves as it stood before the first visit (on / off), from a snapshot taken at step 100, and its script restarted (`Fsm.restart(ExecuteOn)`). 168 objects, 0.06 s. The enemy scripts have no step number in their name: found by their parents (`Wave3`, `wave03_EnemyFsm`).
3. `NightmareGameManager.CurrentWaveState` set by hand: `notifyCurrentWave` ignores a lower wave. Wave 1 is never told by a script of its own, so set 1 itself there; for the others one lower, their own script tells the rest.
4. About 0.5 s later the main script (`c07_3_MainFlow`) to the step: `setCurrentState("200")`.
5. On every visit of a wave's folder: its spawn points signed up again (`clearSpawnInfoTag`, then `entrySpawnInfoTag` for each `EnemySpawnInfoOptionDLC` of the folder `WaveN`) and `isForbidRespawn` off. They sign up only once by themselves; without this a wave ran through with no enemy at all.

`650_EnemyCheck_Activate` is the moment to jump. (13.122: the main script goes on to 700 within a quarter of a second of it: look often, or take 700 straight after 650 as well.) `650_DestroyCheck_Activate` and `650_SetBool` come on at the start of step 650: too early.

**Open:** in the repeated wave 1 two normal Molded (`SlowE03`, `SlowE04`) came out just as the wave ended, one was still alive when the clock came. Likely because the rush was called early and the small rush before it came late (a guess); look at it with a rush that comes by itself.

**NOT tried:** two players; a second or third full pass; real play (the last rushes were called early, Molded and Jacks were killed by script); traps, compactors, doors and the workbench after a jump; score and rewards over many rounds; Night Terror. The wave end clock starts again at midnight.

The game still holds unused flags for waves 6 to 9 (`Wave6-1End` ... `Wave9-2End`), but no scripts or spawn points for them were found.
