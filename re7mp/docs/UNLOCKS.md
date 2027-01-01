# Unlockable characters: what is built, and the plan of 28 Dec 2026

## What is built (13.187, 1 Jan 2027): who is earned for what

The owner's list. `character_unlocks()` and `RankCard::open_by` in `src/rank_card.hpp`; the words are in `src/character.hpp`. A badge earned earlier counts.

| Character | For | By |
|---|---|---|
| Molded / blade arm / fat Molded | the main game on Two players / Nightmare / Nightmare and Madhouse | badges `two`, `nig`, `mad` |
| Jack, Marguerite, Lucas (before) | Daughters with a friend, any ending (READ: the bad one is noted as cleared too) | badge `ddau` |
| Hoffman | one round of 21 won against a friend | `duel.rounds` |
| Lucas (Not a Hero) | Not a Hero with a friend | badge `dnah` |
| White Molded (slim, Em4600) | Not a Hero, balancing Hard or Nightmare | `open_by` |
| Fat white Molded (Em4400) | Not a Hero on Professional | `open_by` |
| Lucas (mutated) | Not a Hero, Professional and Nightmare balancing | `open_by` |
| Swamp Molded | End of Zoe with a friend | badge `deoz` |
| Swamp Man | End of Zoe, balancing Hard or Nightmare | `open_by` |

Free for everybody: Zoe (the house), Mia (Daughters), Mia (denim jacket), the bloody soldier, the soldier of End of Zoe.

**How hard it was** (`CFG.badges.follow`): the EASIEST balancing and difficulty the episode was really played on together (30 s on end or 150 s in all), kept over a closed game, begun anew with a new game. 10 minutes together at least. It can be edited on the player's own PC, like all badges.

---

The owner's idea: beat the game on a balancing preset and earn a Molded to play as; the co-op saves say which balancing they were played on; no reward for lowering it mid run, and no false alarm.

| Beat the main game on | Earns |
|---|---|
| Two players preset | Molded |
| Nightmare preset, Normal | shielded Molded (em4000 with the part em4050) |
| Nightmare preset, Madhouse | fat Molded |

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
- (13.157) A save that never had a record is followed from the part it is loaded in; that run needs the parts that were left, at most 6, and earns only the badge for finishing.
- The files are on the player's PC and can be edited. That cannot be stopped, and is not worth more than a simple check.

## Order
1. The record and the label (useful alone): built in 13.114, seen in one running copy. 2. The safeguard: built in 13.115, seen in one running copy; still to be tried with two players. 3. The Molded as bodies: they fit; built in 13.116 as locked characters. 4. Rewards and the locked cards in the launcher.

## The Molded as bodies: measured on 28 Dec 2026 (one copy, save 5, Ethan's friend as player two; nothing in the script)
- **Normal (Em4000): stands and walks.** Head 1.58 m (player 1.60): no scaling. 31 of the player's 158 joints, among them hips, neck, forearms, hands, thighs, shins, feet; hands and feet swing with the player's clips. Hands hang 0.61 m high (Ethan 0.87).
- **No weapon joint (R_Wep, L_Wep) and no fingers.** A gun needs a place of its own on R_Hand. Aiming was NOT seen: the friend did not raise its gun.
- **Fat (Em4200): not loaded.** The name is tried every 10 s, there is never a body (`CFG.body.xf` nil). Its files are in the paks (em4200/em4200/em4200.mesh and .mdf2). `CFG.bm.status` says source "scene": find out why its files are not used.
- **Shielded: which model it is, is open.** The game's name Em4000Blade is known, the arm is not in em4000.mesh (materials: skin, mouth), no file for it found yet.
- One's own hands as a Molded: not tried. Without fingers and weapon joint: better only for what the others see.
- The launcher and `bot_logic` refuse unknown keys: for a test set `CFG.who.remote` and `remote_at` in the running copy (`private-tests/twin/molded_add.lua`, `molded_meas.lua`, `gait.lua`).

### The second round (28 Dec, the same evening): this corrects the first
- **The test copy had `CFG.load.on = false`** (loading model files by path). That, not the model, kept the fat one and the gun away. With it on both load.
- **Normal and fat: walk, and hold a gun out in front** (right hand 1.3 m high, 0.55 m forward, state "gunwalk"). The gun hangs on R_Hand as `W.pick_joint` does already: same place and angle as on Ethan (R_Wep has no offset to R_Hand). Fat: 29 of the 158 joints.
- **Too big, as the owner said:** drawn 1.97 m (normal) and 1.99 m (fat) tall, 1.2 m wide; Ethan 1.65 and 0.81. At 0.85: 1.70 m. `B.scale` scales the gun too: its own scale has to be 1 / size and its place divided by the size (tried in the running copy: `private-tests/twin/mgun.lua`, `show.lua`).
- Not seen yet: aiming itself, crouching, being down, a real second player. Shielded: still no model found.

### Decided by the owner (28 Dec, looking at both in the running copy)
- **Size: 100 % for both, no scaling** (85 % was too small; 92 % tried). Drawn 1.97 m and 2.0 m tall. So the gun needs no handling of its own either.
- To build it: `CFG.load.KNOWN` has em4000 already, add em4200 (`em4200/em4200/em4200.mesh`); two rows in `CFG.who.LIST`, `character.hpp` and `character_card.hpp`; for the others only (own hands stay Ethan's: no fingers).
- Still open: feet 5 cm under the ground point (the owner did not mention them), door frames, aiming, crouching, being down, a real second player, the shielded one's model.

### The shielded one is found (28 Dec)
- **em4000 + the part `Character/Enemy/em4000/em4050/em4050.mesh`** (22 joints, R_Shoulder to R_Hand8). The game's `Em4000BladeDeadBody` prefab is built from exactly these two; `app.Em4000BladeController` moves it on a living one.
- `CFG.load.KNOWN.em4000` has had em4050 as its part all along: a Molded made from files IS the shielded one. The plain one is the same body with `parts = {}`. So what the owner judged as "normal" before (with `CFG.load.on`) was most likely the shielded one.
- To build it: two entries, em4000 with and without the part (the key of KNOWN is the file's family, so the plain one needs a way of its own to leave the part out).
- The blade is on the RIGHT arm, the gun's hand. Both seen drawn at once in the running copy; how that looks is the owner's to judge (`private-tests/twin/show2.lua`: both in turn).

### Decided by the owner (28 Dec): the shielded one holds its gun in the LEFT hand
- The blade is on the right arm. Normal and fat keep the gun in the right hand.
- How (tried in the running copy, `private-tests/twin/left.lua`): the gun hangs on `L_Hand` with the right hand's grip mirrored: place (-px, py, pz), turn (qw, qx, -qy, -qz). The two hands' axes are mirror images with no turn between them (measured: fits 1.00), so nothing else is needed. `CFG.wmesh.apply_grip` sets it; `pick_joint` has to name L_Hand for this character.
- Known and accepted: the game's clips raise the RIGHT arm for a drawn gun, so the blade goes up in front and the gun stays down at the left side. Seen by the owner standing only, not walking or aiming.
- Two-handed weapons (shotgun, machine gun) and the knife: not tried in the left hand.
