# 21 as versus: our own (29 Dec)

**(30 Dec, 13.156) Built at the real table: `CFG.vs21`, see HANDOFF_NOTES. Not by the steps 3 to 5 below: each game runs its own Survival table with one shared deck. The saw is in since 13.157.**

**Decided by the owner on 29 Dec: "I want it to be a vs".** The other modder did not answer; we build our own and use nothing of theirs. If they do turn up, the older page is below.

| Step | What | State |
|---|---|---|
| 1 | The referee: one deck, turns, trump cards, lives, over the net. Played on the title's Versus Mode line at a plain table | built in 13.137, not tried in the game |
| 2 | Write down what the real table does (types, calls, their order) | built in 13.137, needs one round of the tape in a report |
| 3 | The real table shows the referee's cards: after the game's own `shuffle` its cards get the referee's numbers. The joiner sees it from their side: their cards are the host's opponent's | needs 2 |
| 4 | The opponent does what the other player does: `thinkBankerTakeCardPhase` / `setBankerNoTakeCard` wait for the message; trump cards the same way | needs 2 |
| 5 | Lives, fingers and the machine from the referee; the loser's death must not take the winner along, Retry = a new game for both | needs 3 and 4 |

**Not known, and why 3 is not simply tried:** whether a card's picture follows its number once it is on the table; whether the game's turn machine can wait for a long time without falling into its next step (a wrong guess is a softlock at the table).

**For the owner later:** how many lives, how fast the bet grows, how many trump cards (`CFG.duel`: `LIVES`, `D.bet`, `D.deal`); whether the first game stays at the plain table once the real one works.

---

# If somebody's 21 mode is merged into the mod

25 Dec, Claude 2. **Nothing is decided and nothing is built.** Another modder has a 21 mode ready and is thinking about merging it (the owner, 25 Dec). We have not seen the code. 21 is the owner's (`DLC_PLAN.md`): what it becomes is decided by the owner and that modder, not by us. This page is what to ask, where it would plug in, and what of ours gets in its way.

## Ask first

1. **What is it?** Two players against each other, or together against the game's opponent? Survival and Survival+ too? More than two players, or somebody watching?
2. **What is it made of?** A REFramework Lua script, a C# or C++ plugin, changed game files? Which REFramework version?
3. **How do the two games talk?** Its own connection, or none yet? Who deals: does one game decide the cards for both?
4. **Which game version?** Ours is for the current ray tracing version only.
5. **May we use it, and how?** His own words on the licence (this repo is MIT), how he wants to be named, and who fixes it afterwards. No code goes in before that is written down. Did he use anybody else's code or pictures?
6. **What is known to be broken?**

## How it would plug in

- **As a file of its own**, like `addons/vr.lua`: `re7mp.lua` loads it with `require` and hands it `CFG.api` (`net_send`, `net_on`, `peer_present`, `player_object`, `say` and more). It keeps its own code and history, and `re7mp.lua` has no room for new top-level locals (limit 200).
- **Messages:** through `net_send` / `net_on`, so Steam, direct IP and the relay work without anything of his own. **Kinds 85 to 89 are kept free for it.** Each kind needs a line in `CFG.mp.ROUTES` if players 3 and 4 should hear it.
- **The way in:** the "21" tape (chapter 30), or the Versus Mode line on the menu's tape recorder, which only says "under construction" today. The owner's choice.
- **If it is a plugin** and not Lua: the launcher has to carry and install it, which is more work. Say so before promising a date.

## What of ours is active in 21 and may fight with it

- **Scenes:** the talk between turns (`c07e25_73`, `c07e25_91`) is started by hand in the other game, 12 to 37 s off, because the two tables are not at the same point.
- **Story steps and flags** of `c07_2_MainFlow` travel through the general sync.
- **Deaths:** a death counts for the other player when both are in the same episode (`CFG.episodes`). In a mode against each other the loser's death must not take the winner along.
- **Retry** is shared: one yes starts both again.
- **Nobody is teleported** in 21 (`CFG.tp.SEATED`): keep it.
- **Each game shuffles its own deck.** The game's own types, the places to write one deck and what is unknown: `DLC_PLAN.md`, "21: what a sync needs".

A switch "his mode is running" that turns the first four off is the likely answer. Decide it when the code is here.

## When the code comes

1. Read all of it before running it: what it writes to disk, what it opens on the network, whether it touches saves.
2. Run it alone in one copy, then in two copies without our mod if it can do that, so its own faults are known.
3. Put it in as an add-on on a branch of its own. In two copies: start, one full round, bets and trump cards, a loss, a win, Retry, leaving, one player closing the game. Then Bedroom and one main-game save, to see that nothing else changed.
4. Release only on the owner's word, first as experimental.
