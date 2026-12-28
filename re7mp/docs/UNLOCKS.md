# Unlockable characters: the plan (28 Dec 2026, nothing built yet)

The owner's idea: beat the game on a balancing preset and earn a Molded to play as; the co-op saves say which balancing they were played on; no reward for lowering it mid run, and no false alarm.

| Beat the main game on | Earns |
|---|---|
| Two players preset | Molded |
| Nightmare preset, Normal | shielded Molded (which model: to be looked up) |
| Nightmare preset, Madhouse | fat Molded, scaled down |

A harder run earns the easier rewards too.

## What is there already
- The ending: `CFG.srun` knows it (chapter 17). Difficulty: `RE7.current_difficulty()` (0, 1, 2). The preset and its numbers: `CFG.bal`, the host's count. Labels in RE7's Load list: `re7mp_coop_labels.json`.
- Speedrun mode switches balancing off, so a run is one or the other.

## The run's record
- Made at a new game, kept with every co-op save: run id, preset, difficulty, players, parts passed. Loading an older save brings back the record it had then.
- **A record can only go down.** It holds the easiest setting that was really played. Lowering it does not spoil the run: it counts for the easier reward.
- What counts are the host's numbers in use, compared with the preset's. As hard or harder in every field is fine.
- A save without a record (older, or single player) is "not tracked" and earns nothing. The label says so from the start.

## No false alarms
- "Cannot be read" is never "changed": loading, the title, a lost connection and a closed launcher stop the check.
- A lower setting counts only after 30 s of play with control. Set back before that, nothing happened. The game says so while it runs.
- The launcher asks before a change that would lower a tracked run.
- An update that changes a preset's numbers: compare with the preset as it was at the start of the run (keep its numbers in the record).
- Every step down is written into the record with time and reason, for bug reports.

## Who earns it
- Each player for themselves, on their own PC: present for at least 6 of the 8 parts (the speedrun splits) and at the ending.
- The files are on the player's PC and can be edited. That cannot be stopped, and is not worth more than a simple check.

## Order
1. The record and the label (useful alone): built in 13.114, seen in one running copy. 2. The safeguard: built in 13.115, still to be tried in two copies (change, change back, disconnect, reload an older save). 3. The Molded as bodies: do they fit the player's skeleton and movements? The biggest unknown. 4. Rewards and the locked cards in the launcher.
