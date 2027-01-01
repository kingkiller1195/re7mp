# Badges, rank card and own cassettes: the plan

29 Dec 2026, build 13.129. **The first version is built (13.129), the owner said yes; HANDOFF_NOTES says what was seen and what was not.** Pictures of the plan: `docs/badges/` (`badges.png`, `cassette.png`, `lobby.png`: drawn mock-ups, not the launcher; made with `mockup.html`).

The owner's idea: name badges that show ranks ("beating marge on endless or nightmare balancing on madhouse or even just having so and so hours in the game"), a part of the launcher for player rank cards, and cassettes everybody can colour and save.

Nothing here is forced on anybody: a badge changes nothing in the game, everybody dresses their own tape, and other players' tapes can be switched off.

## The page
A new tape in the menu, "Rank card", under "Character". Two tabs:
- **Badges:** your card as the others see it; under it all badges, the earned ones lit, the others grey with what they are earned for. Click an earned one to wear it, three at most.
- **Cassette:** your tape, large. Colours of the plastic, label, stripe and reels, and a line of your own on the label (24 characters). Up to 12 saved tapes: save, use, delete.

On the Play page each player's place in the lobby becomes their own tape: colours, label line, rank and worn badges. Clicking a tape shows that player's card.

## What points unlock (13.131)
The tab "Extras": six finishes and nine stickers, by points (numbers: `rank_card.hpp`, HANDOFF_NOTES 13.131). The tab "Pictures" (13.132): a photo of each of the 24 characters, 0 to 34 points, stands between the reels. Looks only, always.

The creator has a card of its own (13.133, HANDOFF_NOTES). So has a tester (13.152): every badge, a title and a silver star, with a pass the owner makes for one Steam account.

## The first badges (16)
Points: bronze 1, silver 2, gold 4.

| Badge | Earned by | Metal | Where the fact is today |
|---|---|---|---|
| Out of the house | finishing the main game together | bronze | `CFG.runs`: part 8 of 8 |
| Just the two of us | the same, preset "Two players" or harder | silver | the run's `rank` (1 to 3) |
| Nightmare | the same, preset "Nightmare", Normal or harder | gold | `rank` 3, `diff` 1 |
| Nightmare in the madhouse | the same, preset "Nightmare", Madhouse | gold | `rank` 3, `diff` 2 |
| Lights out | endless Nightmare: Marguerite beaten (round 6) | bronze | `CFG.endless`: round 7 reached |
| Heavy lifting | the fat Molded beaten (round 11) | bronze | round 12 reached |
| Good night, Jack | Jack beaten (round 16) | silver | round 17 reached |
| Snip | scissors Jack beaten (round 21) | silver | round 22 reached |
| Queen of the nest | mutated Marguerite beaten (round 26) | gold | round 27 reached |
| Still standing | round 30 reached | gold | the round |
| On tape 1 / 10 / 50 / 100 | hours played together with the mod | bronze, bronze, silver, gold | nobody counts them yet: the launcher will |
| Rewind | a valid speedrun finished | silver | `CFG.srun`, `re7mp/speedrun.json` |
| Fast forward | a valid speedrun under 4 hours | gold | the same file |

**20 more (13.149):** the tabs "Together" and "Versus"; the list with metals is `badges()` in `rank_card.hpp`, what counts is in HANDOFF_NOTES 13.149. Five of them wait for the versus mode.

**The rules**
- "Together" means a real second player. Ethan's friend counts as one in the run record today; the badges have to leave him out.
- The four story badges use the run record and its safeguard (UNLOCKS.md), and its rule: there for at least 6 of the 8 parts, and at the ending. So the run has to begin as a new game on 13.115 or later, and lowering the balancing or the difficulty gives the easier badge.
- Endless is for one player so far; Ethan's friend may be there.
- Speedruns finished earlier count: their times are on the PC already. Hours and endless rounds start at zero, nobody has written them down.
- Rank by points (13.187: nine ranks): **Visitor** 0, **Guest** 3, **Survivor** 8, **One of the family** 16, **Head of the house** 28, **Keeper of the farm** 42, **Blood of the Bakers** 56, **Eveline's favourite** 72, **The mold itself** every point there is (88 now; it rises with each new badge). Bronze 1, silver 2, gold 4, written on each badge. A rank once reached is kept (`best_rank`). Achievements on Steam give no points.

**Not proven yet**
- The run record reaching "part 8" at the ending: it is in the code, nobody has seen it in a game.
- The rounds after a real play of endless: seen by script and in tests, not by a player from round 1 to 27.

**Not in the first version, because nothing reads it yet:** finishing a DLC, helping a player up (needs a count per player), a run without going down, endless for two (does not exist yet), beating one boss of the main game on a preset.

## Where it is kept
- The script writes only facts into one small file in RE7's data folder (`re7mp_badges_out.json`): run finished with rank and difficulty, highest endless round. It never decides about a badge.
- The launcher reads them, decides, and keeps everything in `re7mp_card.json` beside `re7mp.ini`: badges with date, seconds played together, worn badges, saved tapes. An earned badge is never taken away.
- Written to a second file first, then swapped, with a `.bak` of the last good one. A checksum notices a damaged or hand-edited file: then the `.bak` is used.
- **Seen, not told (13.130):** a badge counts only when the launcher was open and saw it happen (rounds one by one, parts of the run with the other player's link up), and the other player's launcher can witness story and speedrun badges (a green tick). Rules and numbers: HANDOFF_NOTES, 13.130.
- **Honestly: it can still be cheated**, by changing the launcher or the script. The files are on the player's PC and the code is public, so a checksum stops only casual editing. It is a decoration, and nothing should ever depend on another player's badges.
- No Steam ID or name in the file. The bug report does not take it along.
- Splitscreen: the card belongs to the PC, and counts what player 1 does.

## How the others see it
- One line, launcher to launcher, the way the hours on RE7 travel since 13.88: a new type 65008, no script message kind.
  `card|1|<player id>|<rank>|<minutes>|<best round>|<up to 3 badges>|<4 colours>|<label line>`: under 200 bytes, the limit of a message.
- Sent when somebody new comes, when the card changes (there within 5 seconds), and every 30 seconds. The host passes the joiners' cards on, and only the host may speak for others.
- Read strictly: colours are six hex digits, the label line has no control characters and is cut to 24. Anything else: the plain tape.
- **Older launchers:** they send no card, so they get the plain tape of today. They hand an unknown type to the game's script, which ignores kinds it does not know. A launcher without a card in the same lobby is tested; a real old one is not.
- The name stays in the lobby's own message. Dark or light ink on a label is chosen by contrast, so a name can always be read.
- A box "Show the other players' tapes" (on by default): off = plain tapes for everybody but you.

## What is touched
- New: `src/rank_card.hpp` (badges, ranks, tapes, the file, the message; no Windows in it, so it can be tested), one page in `gui_look.inl`, controls in `gui_win.cpp`, the message in `engine.cpp`.
- `re7mp.lua`: one block of its own, `CFG.badges`, that reads `CFG.runs` and `CFG.endless` and writes the facts.
- Tests: the file (kept, damaged, edited), each badge's condition, the message with bad input, an older launcher, the private four-player lobby test, one script test for the facts.

## The order
1. **First version:** everything above.
2. The locked Molded characters (UNLOCKS.md, step 4) opened by the same facts.
3. Badges for the DLCs and for helping a player up; badge beside the name in the game, if wanted.

## Badges for Resident Evil 8 (built in 13.142, 30 Dec: HANDOFF_NOTES has the rules; below is the plan as it was)

The owner: "I can connect 8 to the launcher and people can earn badges and custom achievements for beating the harder difficulties and dlcs with friends". The maker of the RE8 co-op mod agreed.

- **Read for this plan:** RE8-coop v0.8.2 (`cba8410`, MIT). Read only: nothing of it was run, and nothing in it was changed.
- **What the mod knows already** (`reframework/autorun/`): story finished = `coop8_coopsave_ending()` (`app.EndingSaveFlow`; Shadows of Rose: `app.Ch10EndingSaveFlow`); chapter = `coop8_current_chapter()`; difficulty = `app.GameRecordManager.getDifficulty(false)`, names in `coop8_lobby.lua`; Mercenaries stage and end of a stage = `coop8_mercs.lua` (`STAGE_NAMES`, `coop8_mercs_at_result()`); somebody connected = `peer=` in `coopnet_status.txt`; the version = `coop8_version`.
- **What is not known yet:** the number for Village of Shadows (their table has only Casual, Standard and Hardcore); how to read the Mercenaries rank as a letter (the mod only finds the picture of it, `c_rank` in `app.GUIRogueClearResult`). Both need one look in the game.
- **What is missing:** the mod writes nothing for the launcher. One new small script in the RE8 mod (for example `coop8_badges.lua`) would write one file: version, a number for this run of the game, the time, players connected, difficulty, chapter, and a line for each thing that happened, with a number that only goes up. The launcher reads it while its window is open.
- **Careful with the ending:** `EndingSaveFlow` is there from the credits on. The script must have seen the last chapter being played with somebody connected in the same run of the game, or loading a finished save would earn the badge. How long the friend was there matters too: count the chapters played together, not only the last minute.
- **The witness is different here:** in RE7 the launchers ask each other. In RE8 they are not connected, the mod has its own link. The two games would have to tell each other (`coop8_send_event`) and write into the file that the other one saw it too.
- **The rules of the RE7 badges stay:** only what happened while the launcher was open, no old saves. The file can be written by hand, so the witness is what makes a badge worth something.
- **First badges (ideas, for the owner to choose):** the story together; on Hardcore; on Village of Shadows; Shadows of Rose together; a Mercenaries stage together; a high rank there; hours in RE8 together.
- **The card:** the same card and points for both games, with a small mark for RE8 badges. A launcher of today leaves out badges it does not know when it is shown another player's card (`parse_card`). NOT checked: whether it also drops them from the player's own file when somebody goes back to an old launcher.
- **The look:** chosen (13.141, molded medallions). The five ideas are drawn in it: `data/badges/re8.png`, with a small VIII.
