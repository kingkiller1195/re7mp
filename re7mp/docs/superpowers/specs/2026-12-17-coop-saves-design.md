# Co-op saves kept apart from single-player saves

Status: approved on 17 Dec, then **the Steam Cloud test failed the same day**. Nothing of this is built.

**Result:** with the files taken out, Steam downloaded them all again before RE7 opened (its log: "missing from disk"). A file that was changed instead of removed was left alone. So taking files out before the game starts does not work while Steam Cloud is on.

**Being tried now:** the engine's own save folder setting (`via.storage.saveService.SaveService.set_SaveMountPath`, which reads `./win64_save`), with `tools/probes/save_folder_test.lua`. If it works, co-op saves go to their own folder, no file is moved, and "How it works" below is written again. The owner decides after that test.

## Why
RE7 keeps every manual save and its one autosave in one folder, so playing co-op writes over the single-player autosave. Players must be able to play co-op without risking their own game, and must see at once which saves are co-op.

**Goals**
- Co-op never changes a single-player save or the single-player autosave.
- Co-op saves are clearly marked, in the launcher and in the game.
- No cost to the frame rate.
- A crash or power cut at any moment loses no save.

**Not part of this**
- Sending saves to the other player (stays off).
- The DLCs. Their progress is in other files (`data00-7x`, `8x`, `9x`) that stay shared for now. It has to be added before DLC co-op.
- Rewriting the game's own Load screen. The old labels did that, and cost up to 752.9 ms.

**It has failed if** somebody loses a save, even once.

## Approaches
- **A. Two save sets, swapped by the launcher (picked).** The only one that also protects the autosave. Needs care with crashes and Steam Cloud.
- **B. Reserved slots.** Simple, but the autosave stays shared and the Load screen lists only 15 saves.
- **C. Backup with a restore button.** Cheapest, but not separate, and the player has to remember it.

## What the player sees
1. **Start** puts the co-op saves in place, then starts RE7.
2. The Load screen holds only co-op saves, under a banner: **CO-OP SAVES**.
3. After RE7 is closed and **Stop** is pressed (or the launcher is closed), the single-player saves come back.

The launcher shows which set is in place and lists the co-op saves:

```
 Saves now in the game:  CO-OP    (your 16 single-player saves are put aside)

 CO-OP SAVES
   Autosave   with Sam    17 Dec 21:40
   Slot 3     with Sam    17 Dec 21:32
                         [ Copy a single-player save here... ]
```

**First time:** a window lists the current saves. The player ticks the co-op ones and those move over. The rest stay single-player. Saves already noted as co-op are ticked beforehand. With nothing ticked, co-op starts with an empty Load screen.

**Copy a single-player save here...** lets a pair start co-op from somebody's existing progress. It copies, so the original stays.

The tick box "Back up my saves" becomes **Keep co-op saves separate**, on by default. Off means today's behaviour: one shared set. The backup at Start is made either way.

## Rules
**Co-op saves stay in place while Start is on or RE7 is running.** RE7 closing is not enough by itself: after a game crash, players start RE7 again in the middle of a session and need the same saves.

| Situation | What happens |
|---|---|
| RE7 is already open when Start is pressed | No swap. The player can close RE7 and try again, or go on with the saves that are in place |
| Stop is pressed while RE7 is open | The launcher waits for RE7 to close, then swaps back |
| The launcher is closed while RE7 is open | It warns. The saves are put back the next time it opens |
| The PC crashes | The next time the launcher opens it finishes or undoes the swap, before anything else |
| RE7 is started from Steam after such a crash | The banner says co-op saves are in place. The single-player set is untouched |
| A file is locked or the disk is full | The swap is undone and Start stops, saying why |
| Steam is signed in to another account | Each account has its own sets. Only its own are touched |

## How it works
**Which files move:** `data000.bin` (autosave) and `dataNNNSlot.bin` (manual saves, any number). Game options and unlocks (`data00-1.bin` and the other `data00-N` files) stay, so they are shared.

**Where the other set waits:** `<steam>/userdata/<id>/418370/re7mp_saves/`, with `single/`, `coop/`, a `state.json`, and a plain `READ ME.txt` on putting saves back by hand. It is beside the folder Steam Cloud syncs, not in it. It is not in the game folder, because uninstalling RE7 would delete it. It is on the same drive as the saves.

**The one safety rule:** nothing is removed from the live folder until a complete copy exists elsewhere and has been read back the same.

A swap, with each step written to `state.json` before it starts:
1. Back up the live folder (the code from 12.156, newest 10 kept).
2. Copy the live set to `<set>.partial`, compare, rename to `<set>`.
3. Remove the live set, and copy the other set in.
4. Compare, then write down which set is now live. The waiting copy of the set that is now live stays until the next swap.

Recovery reads `state.json`. Stopped in step 1 or 2: the live folder is untouched, so drop the partial copy. Stopped in step 3 or 4: both sets are complete in the store, so do step 3 again.

**Parts**
- `src/save_sets.hpp/.cpp` (new): the swap, the recovery and the lists. No window and no Steam code, so it can be tested alone.
- `gui_win.cpp`: Start, Stop, closing and opening, the list, and the first-time window.
- `CoopManifest`: an entry for the autosave too (it has none today), and the manifest kept per set.
- `re7mp.lua`: the banner. It reads one flag of `app.SaveDataManager` (`_IsNowSaveFileMenuDisp`) a few times a second, and the launcher's status file only when the menu opens.

## Check first: Steam Cloud
Not known yet: whether Steam downloads the missing saves again when the single-player files are taken out, or shows its "cloud conflict" window. **This is the first thing to test**, on one PC with a backup, before anything else is built:
1. Take the saves out by hand, put one other save in, start RE7 from Steam, look at the folder and the Load screen, save, close.
2. Put the first set back, start RE7 again, look again.
3. In the same run, see whether "Continue" and the options still behave, because `data00-1.bin` stays shared.

If Steam brings files back, the fallback is asking the player to switch Steam Cloud off for RE7, explained in the launcher. That would be a question for the owner before building further.

## Tests
- Swap there and back: every file identical.
- Stop the swap after every single step, run the recovery, and compare: no file lost.
- Locked file, full disk, empty co-op set, two accounts, and saves above slot 15.
- In the game, one session: the Load screen, the banner, a game restart in mid-session, and the single-player autosave unchanged afterwards.

## Calls made here, for the owner to change
- Co-op saves come out after Stop, not the moment RE7 closes (reason above).
- One co-op set for all partners, with the partner's name on each row.
- Ethan's friend counts as co-op, because the mod changes the story there too. His rows say "with Ethan's friend".
- Separation is on by default for everybody.

## Left to the builder
The wording and layout of the windows, and the format of `state.json`.
