Updated by the senior with every release. The newest entry is first. Treat these as leads with evidence, not orders. If a file shows otherwise, say so in your report.

## 12.144 (alpha 98), 15 Dec

**Done in this build** (from the host's 12.141 file: 14 grabs on the stand-in; 12 ended in 0.2-6 s, Turn at 3317 stood at frame 125/125 for 276 s, Knee at 4327 for 49.9 s)
- An enemy in a grab started on the stand-in (`A.grab_watch[name]`) is not re-targeted until the grab ends, over the downed rule too (`A.update`, `n.grab_hold`). The host was down during the Knee grab: the downed rule (after `grab_block`) and `strike_tick` flipped Jack's target about 30 times in 7 s.
- Read-only: `enemy_aim.grab_study.grabs[]` now has `wait_on` (the half's `get_TargetGameObject` name), `stand_in` and `host_down`, and `wait_on` / `host_down` in every sample. Any grab over 20 s is kept in the report (at most 6), not only the first 3.

**Next step for open item 1:** compare `wait_on` of a stuck grab with one that ended. Don't try a fourth unstick before that.

## 12.143 (alpha 97), 14 Dec

**Done in this build**
- Garage switch scene `c03e02_10` now always forces (`CFG.story.FORCE_ALWAYS`).
- A scene played before the last load no longer blocks a replay (`CFG.story.seq_decide`).
- Every step of Jack's level machines is now logged (GS notes; any name holding "Jack").

**Done in 12.142, not yet seen in a file from that build**
- A woken copy is also shown (`enemy.wake`, the invisible Jack).
- Weapon copies let go during a load are taken down afterwards (`W.orphans`).
- Pause-menu methods are listed (`pause_note.pause_methods` in the debug file). The next step is to call the right one to open the other player's pause menu.

**Open, with what is known**
1. **Jack freezes in a grab on the stand-in (host).**
   - `CommonTurn_EM:Turn` waits for the grabbed half, which the stand-in never plays.
   - Don't retry these, both have failed:
     - `clearExternalTask` (12.112–12.113: froze him for minutes);
     - switching the grab half off (12.130).
   - The owner's idea: hand Jack to the joiner's game ONLY for the camera turn, because the joiner's own Jack did the turn fine (`LOCAL_GRAB`).
   - Warning: the old full hand-over (`CFG.own`) froze Em3000 on frame 125 after a Turn grab (12.69). Any new design must avoid the host's Jack sitting in the grab.
   - **Design work for the senior; don't implement alone.**
2. **Jack not switched off under the floor.**
   - `400_Jack_ActiveOffAIOff_EhtanUnderFloorIn` reached `FlagTest` on both games; nothing after that was logged.
   - Likely needs the host's own Ethan under the floor.
   - 12.143 logs every step. Read where it stops in the host's file.
3. **Garage car damage copy fails on the puppet car.**
   - `breakWindow n`, `breakOriginalLeftDoor` and the run-over hit all throw "Invoke threw an exception".
   - `breakFrontBody` / `breakRearBody` work.
   - Unknown why. Possibly the paused state machine, possibly the arguments. Read-only probing of the method parameters (`get_num_params`, parameter types) is a safe first step.
   - Grep: `mirrored %s`, `S.mirror`.
4. **Puppet car "keeps jumping".** No evidence yet; needs a mark.
5. **Enemy clips lag** (the host's Jack readying a grab, the joiner's copy still walking). No evidence yet.
6. **Steam invite accept** never reached the host's launcher (callback 337 not fired). Cause unknown.
7. **Chainsaw Jack** stuck-fight evidence is collected since 12.141: `still in stage`, `SILENCE Em8000`, `jack_stages.parts`.
