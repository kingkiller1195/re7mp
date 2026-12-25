# Splitscreen: frame limit and Light mode

25 Dec 2026. The owner picked "limit plus Light mode, each setting measured first". **Approved by the owner the same day, built in 13.994.**

## Why
Splitscreen runs one whole copy of RE7 per player. It should run well on weaker PCs without looking bad.

## Measured
Two copies side by side at 1280x1440 each, low textures, meshes and shadows. Light and normal copy at the same moment, in the same place; the wobble is about 1 %.

| Frame limit (both copies) | Processor |
|---|---|
| 120 (today's ceiling, reached 96) | 42 % |
| 60 | 27 % |
| 45 | 21 % |
| 30 | 14 % |

| Setting | Graphics work saved | Kept |
|---|---|---|
| Upscaler (FidelityFX) on Performance | **25 %**, indoors and outdoors | yes |
| All extras off together | about 6 on top of the upscaler, 12 without it | no |
| Reflections, god rays, bloom and flare, film grain, depth of field, moving, contact shadows, one at a time | 0 to 1 | no |
| Edge smoothing, skin light, coarse shading (VRS), one at a time | 1 to 2 | no |
| Render size (`ImageQualityRate`) | 0: ignored at start and while running | no |

Reserved memory is about 8 GB per copy with or without these. Not measured: 3 and 4 players, other graphics cards, a busy fight.

## What the player sees
On the Local / split screen page:
- **Frame limit:** 30, 40, 60 or 120. Starts at 60. The same for every player.
- **Light mode:** a box, off at first. "Less work for the graphics card, a slightly softer picture."

Both are remembered and can be changed while the games run (a few seconds).

## How
- Every player, player 1 too, runs from a copy. The owner's own game and its settings are never touched.
- The launcher writes both choices into `re7mp_local.json`, which each copy's script reads already.
- The script sets `via.Application.set_MaxFps` (never 0: that stops the game for good) and `UpscaleType` on the game's render options, in the game's own turn. With Light mode off, the copy gets back the value it started with.
- With 3 or 4 players the limit stays at 60 at most, as today.
- An older script or launcher without the new words works as before.

## Approaches
- Frame limit only: least work, does not help a weak graphics card.
- **Limit plus Light mode (picked).**
- Automatic choice by PC: needs numbers from weaker PCs first. Can be added later.

## Done when
Two copies started by the launcher show the chosen limit in both, Light mode saves about a quarter again and goes back when switched off, the choices survive a restart of the launcher, and the normal game's `re7_config.ini` is unchanged.

## Not part of this
Memory use, automatic choice, and the extras above.
