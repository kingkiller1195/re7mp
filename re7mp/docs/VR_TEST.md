# VR test sheet: co-op with the hands (build 13.195)

Never run with a headset. Both players need build 13.201 (walls and the heal over the shoulder did nothing before). VR player: **VR support** ticked. A flat-screen partner needs no add-on. Any headset through SteamVR or OpenXR.

| | VR player does | Good is |
|---|---|---|
| A | Play about 20 seconds near the other player | After a subtitle, **their name and health float over their head**. Too big, small or high: Insert > Script Generated UI > RE7 Multiplayer: VR |
| B | Gun in hand. Left hand to the left hip, hold left grip, bring it to the gun | Ammunition in your hand, a buzz in both hands, the gun reloads. The other player saw it in your hand. The normal reload button still works |
| C | Right hand to right hip / left hip / right shoulder / left chest, press right grip | The weapon on the cross's Right / Down / Up / Left comes out (put weapons there in the inventory first) |
| D | Left hand on the chest, hold left grip. Right A = next item, B = put back. Let go at the other player | They get it |
| D2 | (13.190) Magazine from the hip, or item from the chest, in the left hand: reach out towards the other player, keep the grip held | They are offered it. Flat screen: a bar "Hold F / A to take ...". In VR: they close a hand on yours. Nobody has to let go |
| G | (13.190) Hold a gun for 2 seconds first. Then, left hand: grip = pointing; grip + trigger = thumbs up; also a thumb on X, Y or the stick = fist | Your fingers do it, and your body in the other game too. Fingers bend backwards: tick "My fingers bend the wrong way" |
| D3 | (13.191) Magazine or item in the left hand: swing it at the other player and let go of the grip in the swing | Both see it fly; it lies there as an ordinary pickup, for whoever takes it, and is gone in both games then. Let go slowly: it just goes back |
| H | (13.192) Torch on, somewhere dark. Move the left hand; then hold the gun with both hands; then let the left hand hang down | The beam follows the hand; then the gun; then it is on the head again. The other player sees a beam from your hand (their own torch has to have been on once) |
| I | (13.192) Raise the left hand and look at the wrist | Your health and "loaded + spare" ammunition, above it the other player. Too big or small: "Size of the words at the wrist" |
| J | (13.193) Look at an item or drawer until the game shows its button, put a hand on it, press that grip (13.194: the gun hand too, but right at it) | A tick when the hand is at it, then it is taken or opened. The normal button still works |
| K | (13.193) The same with a door or a button on a wall, but push it, no grip; then push with the gun | The door opens (the game's own movement) or the button is pressed, once |
| L | (13.193) (13.194) Left hand behind your head, over either shoulder: a tick, grip: a bottle (also the last one). Hold it over your right arm for half a second | Ethan heals. The RIGHT hand behind the head: REFramework's old heal no longer comes, words say to use the left |
| M | (13.193) Shoot a pistol, then a shotgun; get hit; have little health | A kick in the gun hand, stronger for the shotgun; a thump in both; a soft heartbeat |
| N | (13.193) Duck about 40 cm for 2 seconds, then stand up | Ethan crouches and stands up with you. Say if the view is too low or too high while you are down |
| O | (13.195) Lay an open, empty hand on a wall, push on through it, slide along, take it away. Then a table, a corner, a door | The hand stays on the surface, palm flat, fingers up; no shaking. With the grip held it is only stopped. The other player sees it too |
| P | (13.195) Press a button on a wall slowly with the hand, then let go | It goes in a little, works once, and comes out again with your hand. (Goes off but does not move: say which button) |
| E | Slap the other player's hand; then with the grips held, touch fists | One "High five!" / "Fist bump!" in both games, both VR players' hands buzz |
| F | Left arm stretched out, hold left grip a moment (trigger NOT held), point at something | The other player gets a ping there; in a headset "HERE" stands there |

Stop if it crashes: start again, the part that was being made switches itself off; send the report. Each part has its own box in that menu. Watch for: a weapon changing when you only wanted to aim with your hand at your hip (C), and pings you did not want (F).

*Reports:* `health.vr_addon.play` (`tag_why_not`, `tag_way`, `errors`, `switched_off`, `left_hand_from_head` = right, up, forward in metres, `gun_name`) and, on both sides, `health.vr_play`.

# VR test sheet (15 minutes)

Nobody has run co-op VR with a headset yet (the body with moving hands was seen in two copies with made-up hands, 13.86). One player wears a headset with its two controllers, the other plays on a normal screen and says what they see. Both need the same build. **If a step marked STOP fails, stop there and send the reports: everything after it depends on it.**

## Before you start (3 minutes)
1. VR player: in the launcher tick **VR support**, then **Install / update mod**. The other player ticks nothing.
2. **Connect the headset to the PC first** (SteamVR, Virtual Desktop, Link ...), then start the game. It looks for the headset once, at the start: connected too late = restart the game.
3. Load a save in the house together, with a gun, a knife and some health items. Stay in one quiet room. Keep the REFramework window (Insert) closed.

## What decides everything else (4 minutes)

| | VR player does | Good is |
|---|---|---|
| 1 **STOP** | Look around, walk with the stick, look at your hands | The game is in the headset and Ethan's hands are on your controllers. (If not, this is REFramework's VR, not the co-op) |
| 2 **STOP** | Look at the other player | You see their body, it moves, and the frame rate is bearable |
| 3 | Wait 10 seconds. The other player types a chat line | **You can READ it in the headset, as a subtitle.** (Also: is anything else of the mod to be seen, a name tag, a health bar? We think not) |
| 4 | Point, wave ONE hand, look up, down and to the sides | Your arms and head move the same way on the other screen, at once. (Both hands held up in front of you is REFramework's block) |

## The controls (3 minutes)
**Left hand over your head and hold the LEFT GRIP** (a short buzz, and words). Keep it there and:

| | VR player does | Good is |
|---|---|---|
| 5 | Pull the left trigger once | The other player sees where you are |
| 6 | Hold the left trigger 2 seconds, from another room | You are next to them, on the floor. **Was it black for a moment, everywhere or only on a floating picture?** |
| 7 | Press the left stick IN for 3 seconds; the other player does NOT press F2. Then the same again | They see your question; the second time takes it back |

## Playing (5 minutes)

| | VR player does | Good is |
|---|---|---|
| 8 | Hold the gun with one hand, then steady it with the left; aim at three things; reload | One gun, in your hand, pointing the same way on the other screen; the left hand is on it; the sleeves look normal |
| 9 | Shoot an enemy, then hit one with the knife. If the VR player is the one who JOINED, this matters most | It is hurt or dead in **both** games; the other player hears it |
| 10 | Kneel down for real, stand up, take three real steps | The body on the other screen kneels and walks; it does not float, sink or slide |
| 11 | Open a door, pick something up, open the inventory | As usual, and seen by the other player; your real arms come back after it |
| 12 | The other player goes down. **Three buzzes.** Hold grip with your hand on them for 3 seconds | Ticks in the hand, then they are up |
| 13 | Take the headset off for 5 seconds and put it on again | Your arms on the other screen go back to normal, and to your hands after it |
| 14 | Only if there is time: get killed and watch. Left stick, lean left and right | You fly, leaning moves the view, no shaking. Say so if it makes you sick |

## Then, both players
Press **Report a bug** in the launcher before you close the game. Write the numbers that did not work, which headset, how it is connected, and who hosted.

*For whoever reads the reports:* VR player's `health.vr_addon`: `runtime`, `hands_moment` (is the hand joint on the controller, and at which moment), `words.counts` (`shown` with nothing seen = the panel is wrong; `no_line` = it had no line), `counts.slept`, `errors`. The other player's `health.vr_hands`: `counts`, `rig.R_Wep_hangs_on`, `chest_check_deg`. No headset found: the `[VR]` lines in the VR player's `re2_framework_log.txt`.
