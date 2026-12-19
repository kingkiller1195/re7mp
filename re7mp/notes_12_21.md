# Build 12.21 (27 Nov 2026): boss ends, my own event owns a boss copy, the enemies split evenly by proximity, kills of handed-over enemies both ways, a message backlog for loads

Script only (`lua/re7mp.lua`, `data/re7mp/defaults.json` = build 12.21); rebuild `re7mp.exe` so it carries the new script. Release 0.12, alpha 4, protocol v6. **Nothing here has been tried in the real game**; the checks run against the fake game (`tools/lua_smoke_1221.lua`, 37 checks, `RE7MP_ONLY_1221=1`).

## Requests

27 Nov 03:42, with `27a5cdcb-debug.json` (HOST the other tester), `327247cc-debug.json` (JOINER kingkiller1195) and both framework logs (build 12.20): "when I the runner or joiner has an enemy and kills it, it doesnt kill it for the [other] and when it hands off the strong shielded it walked through the wall, when jacks health reaches 0 or mias health reaches 1, allow my game to handle it individually, some draws and boxes work and some dont. check for any frame dips and performance potential fixes ... sometimes we are lagging a bit connection wise when new areas are loading, maybe making a cache system for the connection can solve it? ... we are using steam relay at the moment".

03:45: "when I go down the stairs as the joiner, the mia cutscene in the guest house will break where she is on the host mias position but doesnt do anything because her AI is switched off, is there any documented detections for switching it on or off?"

03:48: "the host should not be the only one to run bosses and the handover should happen more frequently, when 2 enemies are there it should evenly split who gets what enemies and decide based on proximity, like molded in the basement".

## What the files showed

- Hand-over (12.20): the host offered 12 enemies in 33 minutes, the joiner took 4, all Molded. The rule was: the joiner 3 m nearer for a full second, 6 s between changes of one enemy, a 30 s ban after a take-back. The files show no kill event for a handed-over enemy at all, so the failing path is not proven; the code had gaps (see 4 below).
- Jack: the host's Em3000 was at 0, mine was held at 1 for the whole finish (the pool never writes below 1).
- Frame costs: the host's `net: inbox read` took up to 1116 ms in one frame at the end of a load (the joiner 112 ms): the messages the other game said while this one was frozen were all handled in one frame. The joiner's pose file read cost 3.4 ms, about 28 times a second (9 % of every frame). The host also had file-I/O stalls up to 1 s (the disk or a virus scanner; not provable). Both had bursts of `get_Transform` exceptions (source not found).
- Drawers and boxes: every journaled change was told, heard and applied. Differences: `box_contents_for_both` was off on the host and on for the joiner; twin objects are skipped by design; objects never seen changing are never told.
- Walk-through-wall at the hand-off: `enemy_walls` was off in both files and no position is logged at the hand-off. Not fixed; the journal line of an offer now carries the distances.

## What 12.21 changes

1. **Boss end** (`CFG.pool.follow`, `P.BOSS_END_HP = 1`): a boss whose host health is at or below 1 is released: no write, no hit, my copy keeps its own number and my own game ends it. Followed again if the host's number rises. `boss_pool.counts.boss_released`; the journal "left to my game from now on".
2. **My event owns a boss copy** (the enemy driving loop): while the quiet check says "an event just started", "a cutscene is playing" or "a cutscene just ended", a copy of a boss family (not a Molded) gets its disabled components back, `CFG.eanim.release` runs and it is not moved; it is driven again when quiet. Journal "my game plays an event ... my copy has its AI back". Answer to the 03:45 question: the documented detections are `CFG.guard.why` (loading, an event just started, a cutscene is playing, a cutscene just ended), the 12.7 give-back rule (a boss copy gets its AI back 5 s after the host stops listing it, `enemy.GIVE_BACK_S`) and the `CFG.aioff` end-state holds (Eveline 160 hp, boathouse Jack 25 %); none looked at my game's own event, which was the gap.
3. **Even split + faster** (`CFG.own`): `SHARE` on; `O.balance`; the biggest gain goes first (`top_name`); an enemy is offered only after the host has seen it `SETTLE_S` 1.6 s; MARGIN 3 -> 2, HOLD_S 1.0 -> 0.6, MIN_FLIP_S 6 -> 4, BAN_AFTER_BACK_S 30 -> 12. Counts `shared_out`, `shared_back`. The rule: counts within one of each other; the nearer player gets each; when the host has 2 or more than the joiner and none is clearly nearer the joiner, the host's enemy nearest the joiner relative to the host (at most 28 m from the joiner and 14 m further than from the host) is offered; the reverse is taken back; an enemy going for the host within 6 m stays. **Bosses are not shared.** A boss turn needs its own design: boss health and end-state rules assume host authority and the old crashes were with bosses; the old mod's rule was after 20 s with a player, within 12 m, never during a cutscene, an end phase or the garage car fight. That is the next step if you want it (opt-in).
4. **Kills both ways** (`O.kill_my_body`, `O.on_dead`, message kind 20 `x|name`): the joiner reports a death after `DEAD_KEEP_S` 1.5 s (was 7); the host finishes its own body with `CFG.kill.host_kill` (up to 3 hits) when the joiner says it died or its state is dead for 1.2 s; when the host's body of an enemy the joiner runs is dead for 0.5 s the host tells the joiner (`x|name`) and the joiner finishes its own. Counter `kills_made`.
5. **Message backlog** (`read_messages`, `run_message_queue`, `CFG.bridge.msg.BUDGET_S` 0.004): the messages read from the file wait in a queue and are handled in order for at most 4 ms a frame (one at least); the file is not read again while the queue waits. Test global `RE7MP_TEST_BUDGET`. `bridge_reads.message_inbox_poll`: `handling_budget_ms_per_frame`, `frames_with_messages_left_for_the_next`, `longest_queue`, `waiting_now`.
6. **Pose read gap** (the frame loop): a running average of the read cost (starts at 0); 0.03 s as before under 1.5 ms, 0.04 s above 1.5 ms, 0.05 s above 2.5 ms. `bridge_reads.pose_file_read`.

On the "cache for the connection" idea: the exe already writes its files atomically and keeps only the newest pose and snapshot; with Steam relay a queue in the exe would not help because the delay is the game being frozen on a load. The backlog queue in the script is the useful form of it.

## Tests

`tools/lua_smoke_1221.lua`, 37 checks: boss end (Jack at 0 in the garage fight, Mia at 1), the event hold, the even split (two enemies both near the joiner, two near the host, a joiner too far), kills both ways (the host's body dies first; the joiner's enemy dies), the backlog (budget 0: one message a frame, ten answered, none dropped), the pose gap (reads of 4 ms give 0.05 s). With the even split reverted on purpose 7 checks fail, with the budget ignored 2 fail. The label pins moved from 12.20 to 12.21 in `lua_smoke.lua` and the 10xx / 12xx side files.

## What to send back next time

Both `debug.json` files and both framework logs. In them: `boss_pool.counts.boss_released`, the journal lines "left to my game" and "my game plays an event", `enemy_handover` (`counts.shared_out`, `shared_back`, `kills_made`, the "an even split" lines and their distances), `bridge_reads.message_inbox_poll.longest_queue`, `bridge_reads.pose_file_read`. For a drawer that fails: its name and where it is. For the shielded enemy at the wall: the time, and the offer line from the journal.
