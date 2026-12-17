# Co-op saves kept apart from single-player saves

Status: second version, waiting for the owner's approval. The first version (the launcher swaps the files) was approved on 17 Dec and failed its Steam Cloud test the same day. Nothing is built.

## Why
RE7 keeps every manual save and its one autosave in one folder, so playing co-op writes over the single-player autosave. Players must be able to play co-op without risking their own game, and must see at once which saves are co-op.

**Goals:** co-op never changes a single-player file; co-op saves are clearly marked in the launcher and the game; no cost to the frame rate; a crash at any moment loses nothing.

**Not part of this:** sending saves to the other player (stays off), and rewriting the game's Load screen.

## What the tests of 17 Dec showed
- **Taking files out of the folder fails.** Steam downloaded them again before RE7 opened.
- **The engine has a save folder setting:** `via.storage.saveService.SaveService.set_SaveMountPath`, normally `./win64_save`. Set to `./win64_save_coop`, the Load screen was empty, RE7 made the folder itself, and a new game's autosave and options went into it. All 32 single-player files stayed identical to the backup.
- **Switching in the middle of a game is wrong.** After the new game the Load screen kept showing the old list, whatever the folder was. So the folder is chosen once, when RE7 starts.

## Approaches
- **A2. A co-op folder of its own, through the engine's setting (recommended).** No single-player file is moved or written. Needs the script to be loaded in time.
- **A1. The launcher swaps the files, and players turn Steam Cloud off for RE7.** Works only for players who do that by hand.
- **B. Reserved slots.** The autosave stays shared, and the Load screen has 15 rows.

## What the player sees
1. **Start** opens RE7 with the co-op saves. The Load screen holds only those, with **CO-OP SAVES** at the top.
2. RE7 started from Steam by itself shows the single-player saves, as always. Nothing has to be put back.

```
 CO-OP SAVES
   Autosave   with Sam    17 Dec 21:40
   Slot 3     with Sam    17 Dec 21:32
                         [ Copy a single-player save here... ]
```

**First time:** a window lists the current saves. The player ticks the ones to use in co-op, and they are **copied**. The originals stay where they are: Steam would bring them back anyway. Options and unlocks are copied too, so the game does not start with default settings.

The tick box "Back up my saves" becomes **Keep co-op saves separate**, on by default. Off means one shared set, as today. The backup of the single-player folder at Start is made either way.

| Situation | What happens |
|---|---|
| RE7 is already open when Start is pressed | The launcher asks to close it first. The player may go on, and is told that this session uses the single-player saves |
| The game or PC crashes | Nothing to repair. Start again gives the co-op saves, Steam alone gives the single-player ones |
| The launcher is closed while RE7 runs | The game keeps the folder it started with |
| The setting does not take | The script says **"Co-op saves are not separate in this session"** on screen, and the launcher logs it |
| The mod is removed | Single-player saves are untouched. The co-op ones stay in their own folder |

## How it works
**Launcher.** While Start is on it writes `re7mp_saveset.json` in the data folder, with the time, every 5 seconds, beginning before RE7 is started. It makes `win64_save_coop` beside `win64_save` the first time, with the copied files.

**Script.** When it loads, before RE7 has read any save, it looks at that file. If it is under 60 seconds old and asks for co-op, the script sets the folder and reads the setting back. It never changes the folder after the first save list was read. Reloading the scripts in mid-game leaves the folder as it is.

**Session notes.** The engine watches the co-op folder and notes partner and time for every save, the autosave included.

## Still to check
- Whether the script always loads before RE7 reads its options and the save list. In the test the list was still empty on the script's first frame. If it is sometimes too late, the list must be read again before the title menu opens.
- Whether Steam Cloud also keeps the co-op folder. It does not affect safety. If it does not, players are told that co-op saves are on this PC only.
- A manual save at a tape recorder in the co-op folder. Only the autosave was tried.

## Tests
- First-time copying: every copied file identical, the single-player folder unchanged, existing co-op saves never written over.
- In the game: start through the launcher, save both ways, restart RE7 in mid-session, then start from Steam alone. The single-player folder must be identical to before.

## Calls made here, for the owner to change
- One co-op set for all partners, with the partner's name on each save.
- Ethan's friend counts as co-op. His saves say "with Ethan's friend".
- Separation is on by default for everybody.
- DLC saves are in the same folder, so they are separated too. That is new compared with the first version.
