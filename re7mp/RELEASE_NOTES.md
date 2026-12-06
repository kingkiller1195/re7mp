# Release notes

One short section per release, newest first, written for players. The heading is the release's title exactly as GitHub shows it (`## v0.12 alpha 16`, later `## v0.13` for a stable release). The automatic release uses only this file (`tools/release_alpha.py notes`) and adds the credits. Developer detail stays in CHANGELOG.md.

## v0.12 alpha 18

- **Your partner's body stays put while they use something.** Opening the fridge, a door, a drawer: their camera swings about during these, and their body used to swing with it. Now the body stays where they stood, the animation plays on it, and it eases back under their camera when they're done.
- **The cop at the window (chapter 3):** the main scene brings both players together and plays for both; the two short pieces around it play for both without moving anyone.
- **Mia leading the way (chapter 1):** when one player reaches Mia and she sets off, the other game's Mia is told to walk on too. This is a first try; the log says whether it worked.
- **Developer probe:** a deep look at enemy animations (every animation bank each enemy holds, which ones load and unload and when, and every clip played), a recorder for Mia's walk (how close you are when she sets off or waits), and Jack's-eyes readings now only for the boathouse Jack (they were firing on the main-house Jack).

## v0.12 alpha 17

The co-op script is the same as alpha 16. This release adds developer probe tools for the next playthroughs (the launcher's "Developer probe..." button; the probe only reads, it never changes the game):

- **Interaction trace** (button, 60 seconds): shows which of the game's checks run before a prompt appears and when something is used. It tells us where the alpha 16 interaction lock should take hold.
- **Enemy targets:** who each enemy is going after, with a line whenever that changes. This is groundwork for passing enemies between players and for waking Jack correctly.
- **Cutscenes and events:** every scripted event the game runs, when it starts and how long it lasts, to fine-tune when your partner's story progress is allowed through.
- **Crash safety:** the last 80 log lines are kept in a separate small file (`probe_tail.json`), rewritten every second, so a crash still leaves its last moments behind. The probe log now keeps 12,000 lines instead of 2,000.

## v0.12 alpha 16

- **No interacting while your partner is in a menu.** While the other player has the inventory, the pause menu, the item box or another menu open, doors, buttons, drawers, items and puzzles can't be used on your side until they close it. A line on screen says why. Story triggers you walk into are never held back, and if the connection drops the hold clears itself within 6 seconds.
- **New developer probe tools** (the launcher's "Developer probe..." button; the probe only reads, it never changes the game):
  - **Jack's eyes:** in the boathouse fight, his damage numbers and every eye or weak point on him, with the moment each one disappears.
  - **Item box:** the item boxes in the scene, and every time a menu (item box, inventory, pause...) opens or closes, with how many items the inventory holds at that moment.
  - **Objects near me:** everything within 10 m, watched for 3 minutes. It notes anything that moves, switches on or off, or disappears (crates, props, crows, scripted objects).
- **A lighter co-op script.** Seven old test probes (Jack's eyes, VR body, melee, crates, props, crows, scene actors) moved out of `re7mp.lua` into the developer probe. That's about 1,700 lines less in the co-op script, with the same co-op behaviour. Their buttons left the co-op panel; use the developer probe instead.
