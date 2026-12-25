# Support for the non-RT version of RE7

25 Dec 2026. The owner: "I would also like to at some point make support for the non rt version of the game too". **A plan only. Nothing is built or tried.**

## What it is
Capcom kept the older DirectX 11 game as a Steam beta branch, `dx11_non-rt` (game Properties, Betas, no password). News sites reported in 2023 that it would no longer be kept up; players said later that it was still there. **To check: is it still offered?**

## Known
- REFramework no longer supports it: the current nightlies are one file for all games, without the old RE7. The last build for it is `RE7_TDB49.zip` (listed with v1.5.8). It would have to stay at that old version.
- The launcher installs `RE7.zip` or the new nightly `REFramework.zip`. Neither is for this version.
- The script names about 350 game types and 110 full method signatures. It has no line that needs ray tracing.

## Not known
- How many of those types, methods, animation numbers and level scripts are the same there. This decides everything.
- Whether the old REFramework has all the Lua calls the script uses.
- Whether saves can go from one version to the other. Until shown: never mix them, always a backup.
- Whether both versions can play together. Assume no: the launcher should refuse it with a clear line.

## Steps, each with a stop
1. **Look (small).** Get the old version into a folder of its own, next to the normal game. Put the old REFramework in, let it write its list of types, and compare it with the script by machine: what is missing, what is called differently. *Stop: if a large part is missing, it is a second mod, not a port.*
2. **Start.** The script loads, two copies link, both players see each other walk.
3. **Main parts.** Enemies, items, doors, story, saves, with the tests we have.
4. **Launcher.** It sees which version is installed, takes the right REFramework and keeps the two versions apart.
5. **Alpha for testers**, marked as experimental.

## Cost to keep in mind
Every later fix would need a test on both versions. Differences belong in one small table in the script, not spread over it.

## Suggested place in the order
**Last of all** (the owner, 25 Dec: no disk space for the second game at the moment). Do not start, not even step 1, and do not download anything until the owner brings it up.

## Needed from the owner
The old version is a download of the game through their Steam account. Switching the branch changes the installed game, so it needs their OK and a separate folder.
