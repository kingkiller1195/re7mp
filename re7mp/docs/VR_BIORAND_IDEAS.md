# Ideas: more VR, VR Reloaded, a smoother BioRand 7 (1 Jan 2027, Claude J)

Ideas for the owner to choose from. **Nothing here is built.** "Read" = from our earlier notes (`ROADMAP.md`, VR; `BIORAND.md`; `HANDOFF_NOTES.md`, 25 Dec), not checked again. Nobody has sent a report from a co-op session with a headset or with a real seed that is known here.

## VR

| | Idea | Why | Needs |
|---|---|---|---|
| V1 | **Name tag and health of the other player in the world** | What the mod draws is on the monitor only (read); in the headset the partner has no name and no health | A real object in the world (text or a bar on the stand-in), made inside the game's own turn. Try it in the simulator |
| V2 | **Hand something over by hand**: hold the item out, the other one grips it | The most "co-op" thing VR can do; today it is the inventory's Discard | The giving exists; new is the gesture and a check that both agree |
| V3 | **High five, fist bump, thumbs up** (a buzz for both) | Cheap and fun; both hands are sent already | Distance of two hands; only the buzz and a sound |
| V4 | **Point to ping**: the left hand's call marks what the hand points at | Today it marks where the player is | A ray from the hand |
| V5 | **A wrist watch menu** (revive, go to them, both stuck) | The hand over the head has to be learnt | More work; after V1 |
| V6 | **Two VR players** | Each game sends and shows hands, so it may work already | Two headsets, or one and the simulator |

Proposed order: one session with `VR_TEST.md` first, then V1, V3, V2.

## VR Reloaded

Known (read, version 1.0.3): it replaces `dinput8.dll`, `re8_vr.lua`, `openxr_loader.dll` and two utility files; the launcher recognises it and leaves these alone; the names our VR add-on reads are in its `re8_vr.lua` too; the add-on knows when one of its magazines is in a hand. **The two have never run together.**

1. **Without its author:** run both together and repair what breaks on OUR side; say on the launcher's VR page "VR Reloaded found, its files are left alone"; show its reloads to the other player (they see no reload clip, because it blocks the game's).
2. **With its author's permission:** ask for one stable thing to read: what each hand holds, and when a reload begins and ends. Then the partner sees the magazine in the hand.
3. **Never:** copy from it or ship its files.

## BioRand 7

Already there: add a seed ZIP, the host's seed for everybody with one click, the check that both have the same one.

| | Idea | Why | Needs |
|---|---|---|---|
| B0 | **One real seed played by two** through the Guest House and the Main House | All below stands on it; no real seed was ever used | A seed from the site with random enemies, extra enemies and random events OFF |
| B1 | **Drag the ZIP onto the launcher**, and offer a new seed ZIP found in Downloads | Fewer steps | Small, launcher only. Looking into Downloads only after a yes |
| B2 | **A co-op profile to copy**: the settings that work, beside the button that opens BioRand's site | Its default profile has random enemies on, which we do not support (read) | Small. Whether the site can take a profile from a file or a link is not known |
| B3 | **A save knows its seed** | A save of seed A loaded with seed B says "same seed" today | Medium: the check code in the co-op saves' list |
| B4 | **Timed groups and random events follow the host** (R2, steps 1 and 2) | They need no new enemy code | After B0 |
| B5 | **Random enemies** (R2, steps 3 to 5) | What people like most in a randomiser | Large; first a report from such a seed |
| B6 | **A "co-op guest" switch in BioRand itself** | Better than working around it | Its authors; the owner would ask |

Proposed order: B0, then B1 to B3 together, then B4.

## Questions for the owner

1. Is there an answer from VR Reloaded's author?
2. Can somebody make one seed with enemies and random events off?
3. Who can wear a headset for the 15 minutes of `VR_TEST.md`?
