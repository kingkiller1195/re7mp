-- Checks of build 12.10 (release 0.12, alpha 3) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1210_file).
--   RE7MP_ONLY_1210=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- What the build added (all of it AS THE FAKE GAME ANSWERS; nothing here has been seen in the real game):
--   TELEPORT TO THE OTHER PLAYER (panel button / F4): the player's Transform position is written to the other player's feet (their camera minus the eye height), so no wall is asked.
--   Refused while loading, when the other player has sent nothing, when already there, in another chapter, while down; a cutscene or a menu can be overruled by a second press.
--   Not run here: the chapter refusal (it needs the flow messages of both players) and the "down" refusal; they are read from the script text.
local H = ...
local check, Obj, make_go, make_td, make_scene, vec = H.check, H.Obj, H.make_go, H.make_td, H.make_scene, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, bump_remote, log_has, calls_have, reset_calls, ui_has = H.run_frames, H.run_ui, H.bump_remote, H.log_has, H.calls_have, H.reset_calls, H.ui_has

local BUTTON = "Teleport to the other player (F4)##tp_go"

local function live(env, secs)
    for _ = 1, math.floor(secs / 0.05 + 0.5) do run_frames(env, 0.05) bump_remote(env) end
end
local function world(setup)
    local env = new_environment()
    build_world(env)
    if setup then setup(env) end
    load_script(env)
    host_role_files(env, "host", "tcp")
    live(env, 3)
    return env
end
local function press(env)
    env.ui_press[BUTTON] = true
    run_ui(env)
    live(env, 0.1)
end
local function tp_report(env)
    live(env, 1.2)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    live(env, 0.6)
    return env.files["re7mp/debug.json"].health.teleport
end
local function game_setup(st, chapter)
    return function(env)
        st.n, st.playing = 0, true
        env.singletons["app.GameManager"] = Obj.new("app.GameManager", {}, { _CurrentChapter = chapter or 3, ["<IsSceneLoading>k__BackingField"] = false, RequestChapterJump = false, RequestPlayerChange = false,
            _GameEventMan = Obj.new("app.GameEventManager", {}, { RunningEventControllers = Obj.new("System.Collections.Generic.List`1<app.GameEventController>", { get_Count = function() return st.n end }) }) })
        env.singletons["app.MenuManager"] = Obj.new("app.MenuManager", { isPlayingEvent = function() return st.playing end })
    end
end

-- 1. the button: the player goes to the other player's feet (camera (3, 1.6, 4) minus the eye height 1.6, plus 5 cm), the debug file and the panel say so
do
    local env = world()
    reset_calls()
    press(env)
    check(calls_have("Pl0000.set_Position 3.00 0.05 4.00"), "(12.10 tp) the button writes the player's position to the other player's feet")
    check(log_has(env, "teleport: moved you 5 m to Bob's place"), "(12.10 tp) ...and the log says how far and to whom")
    local t = tp_report(env)
    check(t and t.done == 1 and t.refused == 0 and t.last and t.last.kept == true and t.last.via == "button", "(12.10 tp) the debug file: one teleport, kept, from the button: " .. tostring(t and t.done))
    check(ui_has(env, "moved you 5 m to Bob's place"), "(12.10 tp) the panel shows what happened")
    -- 3. already there
    reset_calls()
    live(env, 1.5)
    press(env)
    check(not calls_have("set_Position"), "(12.10 tp) pressed again at the same place: nothing is written")
    check(log_has(env, "not moved: you are already"), "(12.10 tp) ...and the reason is 'already there'")
    check(not log_has(env, "script error"), "(12.10 tp) no script error")
end

-- 2. the other player crouches: their camera is lower, so the feet are higher than camera minus the standing eye height
do
    local env = world()
    env.files["re7mp_in.json"].flags = 256 -- POSE_CROUCH
    live(env, 3)
    reset_calls()
    press(env)
    check(calls_have("Pl0000.set_Position 3.00 0.55 4.00") or calls_have("Pl0000.set_Position 3.00 0.54 4.00") or calls_have("Pl0000.set_Position 3.00 0.56 4.00"),
        "(12.10 tp) a crouching other player: the feet are worked out with the crouch drop (y 0.55, not 0.05)")
end

-- 4. loading: nothing is written while the game loads
do
    local st = {}
    local env = world(game_setup(st))
    local gm = env.singletons["app.GameManager"]
    gm.f["<IsSceneLoading>k__BackingField"] = true
    live(env, 1)
    reset_calls()
    press(env)
    check(not calls_have("set_Position"), "(12.10 tp) while the game loads nothing is written")
    check(log_has(env, "not moved: the game is loading here"), "(12.10 tp) ...and the reason is the load")
    gm.f["<IsSceneLoading>k__BackingField"] = false
    live(env, 4)
    press(env)
    check(calls_have("Pl0000.set_Position 3.00 0.05 4.00"), "(12.10 tp) after the load it works")
end

-- 5. the other player has been silent: no position to go to
do
    local env = world()
    run_frames(env, 8) -- no bump_remote: the packets stop
    reset_calls()
    env.ui_press[BUTTON] = true
    run_ui(env)
    check(not calls_have("set_Position"), "(12.10 tp) a silent other player: nothing is written")
    check(log_has(env, "not moved: the other player has sent no position for a while"), "(12.10 tp) ...and the reason is the silence")
end

-- 6. a cutscene is running: refused, and a second press within 6 s overrules it
do
    local st = {}
    local env = world(game_setup(st))
    st.n = 1
    live(env, 2)
    reset_calls()
    press(env)
    check(not calls_have("set_Position"), "(12.10 tp) in a cutscene the first press writes nothing")
    check(log_has(env, "Press it again within 6 s to go to Bob anyway"), "(12.10 tp) ...and says a second press overrules it")
    live(env, 1.5)
    press(env)
    check(calls_have("Pl0000.set_Position 3.00 0.05 4.00"), "(12.10 tp) the second press goes through")
    local t = tp_report(env)
    check(t and t.done == 1 and t.forced == 1 and t.refused == 1, "(12.10 tp) the debug file counts one forced teleport and one refusal: " .. tostring(t and t.forced))
    -- the arm runs out: after 7 s the same press asks again instead of going
    env.player.xf:call("set_Position", vec(0, 0, 0))
    live(env, 2)
    press(env)
    live(env, 7)
    reset_calls()
    press(env)
    check(not calls_have("set_Position"), "(12.10 tp) a second press after the 6 s have passed asks again instead of going")
end

-- 7. the game ignores the write: it is written once more, then the panel says it was not kept
do
    local env = world()
    local xf = env.player.xf
    local writes = 0
    xf.m.set_Position = function() writes = writes + 1 end
    press(env)
    live(env, 2.5)
    check(writes == 2, "(12.10 tp) a position the game does not keep is written once more and no more: " .. writes)
    local t = tp_report(env)
    check(t and t.not_kept == 1 and t.retried == 1 and t.last and t.last.kept == false, "(12.10 tp) the debug file says it was not kept")
    check(log_has(env, "the game did not keep the new place"), "(12.10 tp) ...and the log says so")
end

-- 8. F4 works; Alt+F4 does not
do
    local env = world()
    reset_calls()
    env.keys[0x12], env.keys[0x73] = true, true
    live(env, 0.3)
    env.keys[0x12], env.keys[0x73] = false, false
    live(env, 0.3)
    check(not calls_have("set_Position"), "(12.10 tp) Alt+F4 does not teleport")
    env.keys[0x73] = true
    live(env, 0.3)
    env.keys[0x73] = false
    live(env, 0.3)
    check(calls_have("Pl0000.set_Position 3.00 0.05 4.00"), "(12.10 tp) F4 teleports")
    local t = tp_report(env)
    check(t and t.last and t.last.via == "F4", "(12.10 tp) the debug file says it came from F4")
end

-- 9. a long jump: the floor there may not be loaded, so a fall is put back at the target (the story move's floor hold)
do
    local env = world()
    env.files["re7mp_in.json"].x, env.files["re7mp_in.json"].z = 60, 0
    live(env, 2)
    reset_calls()
    press(env)
    check(calls_have("Pl0000.set_Position 60.00 0.05 0.00"), "(12.10 tp) a 60 m jump goes there")
    env.player.xf:call("set_Position", vec(60, -5, 0)) -- the floor was not there: the player falls
    reset_calls()
    live(env, 0.5)
    check(calls_have("Pl0000.set_Position 60.00 0.05 0.00"), "(12.10 tp) a fall after a long jump is put back at the place")
end

-- 10. a crash in the last session: the suspect is named, and the button asks twice
do
    local env = new_environment()
    build_world(env)
    env.files["re7mp/lastcall.json"] = { stage = "tp", call = "set_Position to the other player (3.0, 0.1, 4.0), button", clock = 1, time = os.time(), session = "an earlier session" }
    load_script(env)
    host_role_files(env, "host", "tcp")
    live(env, 3)
    check(log_has(env, "moving the player to the other player's place"), "(12.10 tp) the crash marker of the last session is reported")
    reset_calls()
    press(env)
    check(not calls_have("set_Position"), "(12.10 tp) after a crash during a teleport the first press writes nothing")
    live(env, 1.2)
    press(env)
    check(calls_have("Pl0000.set_Position 3.00 0.05 4.00"), "(12.10 tp) ...and the second press does")
end

-- (12.60) the other player's back door locked behind them: their message brings me to their feet (the teleport of 12.10, at a quiet moment); a message for another flag does nothing
do
    local env = world()
    reset_calls()
    H.push_msgs(env, { { 34, "p|c01_Main_SomethingElse" } })
    live(env, 2)
    check(not calls_have("Pl0000.set_Position 3.00 0.05 4.00"), "(12.60 pull) a pull for a flag that is not on the list moves nobody")
    H.push_msgs(env, { { 34, "p|c01_Main_BackdoorLock" } })
    live(env, 2)
    check(calls_have("Pl0000.set_Position 3.00 0.05 4.00"), "(12.60 pull) 'p|c01_Main_BackdoorLock' moves me to the other player's feet")
    check(log_has(env, "locked behind Bob: you are brought to them") and log_has(env, "teleport: moved you 5 m to Bob's place"), "(12.60 pull) ...and the journal says why and how far")
    local t = tp_report(env)
    check(t and t.pull_on_flags and t.pull_on_flags.counts.heard == 1 and t.pull_on_flags.counts.moved == 1 and t.pull_on_flags.counts.not_ours == 1 and t.last.via == "the other player's c01_Main_BackdoorLock",
        "(12.60 pull) the debug file counts it: " .. tostring(t and t.pull_on_flags and t.pull_on_flags.counts.moved))
    check(not log_has(env, "script error"), "(12.60 pull) no script error")
end

-- (12.62, "dont allow a player to interact with anything while another playe is paused or in inventory") the other player's menu holds my interaction checks; a story trigger is left alone
do
    local env = world(function(e)
        H.make_td("app.InteractDoor", { methods = { isEnableInteract = { ret = "System.Boolean", params = {} }, successInteract = { params = {} } } })
        H.make_td("app.InteractAutoSendFsm", { methods = { isEnableInteract = { ret = "System.Boolean", params = {} } } })
    end)
    local door = env.posthooks["app.InteractDoor.isEnableInteract"]
    check(door ~= nil and env.posthooks["app.InteractAutoSendFsm.isEnableInteract"] == nil, "(12.62 lock) the door's check is hooked, the story trigger's is not")
    live(env, 1)
    check(door and door(true) == true, "(12.62 lock) nobody in a menu: the door answers as the game says")
    local told = false
    for _, m in ipairs(H.messages_of_kind(env, 35)) do if m == "m|-" then told = true end end
    check(told, "(12.62 lock) my own state is told to the other player (no menu: 'm|-')")
    H.push_msgs(env, { { 35, "m|InventoryMenu" } })
    live(env, 1)
    local r = door and door(true)
    check(type(r) == "table" and r.ptr == 0, "(12.62 lock) the other player is in the inventory: my door's check answers no")
    check(log_has(env, "opened InventoryMenu: interacting is held here"), "(12.62 lock) ...and the journal says so")
    H.push_msgs(env, { { 35, "m|-" } })
    live(env, 1)
    check(door and door(true) == true, "(12.62 lock) they closed it: the door answers as the game says again")
    H.push_msgs(env, { { 35, "m|PauseMenuGUI" } })
    live(env, 1)
    local r2 = door and door(true)
    check(type(r2) == "table" and r2.ptr == 0, "(12.62 lock) the pause menu holds it too")
    live(env, 7)
    check(door and door(true) == true, "(12.62 lock) a lock nobody refreshed runs out after 6 s (a lost message leaves nothing behind)")
    tp_report(env) -- (writes the debug file)
    local dj = env.files["re7mp/debug.json"]
    local rep = dj and dj.health and dj.health.interaction_lock
    check(rep and rep.counts.heard == 3 and rep.checks and #rep.checks == 1 and rep.checks[1].refused >= 2, "(12.62 lock) the debug file lists the hooked check and how often it said no: " .. tostring(rep and rep.checks and rep.checks[1] and rep.checks[1].refused))
    check(not log_has(env, "script error"), "(12.62 lock) no script error")
end

-- (12.64) the owner's cutscene rules (c03e01_00 moves and plays for both, c03e01_01 / _02 only play), the Mia walk message, and the "I am in a scripted interaction" bit
do
    local st = {}
    local env = world(game_setup(st, 3))
    st.playing = false
    env.check_override["Story sync: tell the other player when I start a cutscene, and show theirs (hooks app.GameManager.requestEvent). Not remembered"] = true
    run_ui(env)
    env.check_override["Story sync: tell the other player when I start a cutscene, and show theirs (hooks app.GameManager.requestEvent). Not remembered"] = nil
    live(env, 1)
    reset_calls()
    H.push_msgs(env, { { 12, "c03e01_00|10.00|0.00|10.00|10.00|0.00|10.00" } })
    live(env, 2)
    check(not calls_have("Pl0000.set_Position 10.00"), "(12.70 rules) c03e01_00 moves nobody")
    check(log_has(env, "c03e01_00: played for both, nobody is moved"), "(12.70 rules) ...and the journal says it is the owner's rule")
    H.push_msgs(env, { { 12, "c03e01_01|10.00|0.00|10.00|10.00|0.00|10.00" } })
    live(env, 2)
    check(calls_have("Pl0000.set_Position 10.00"), "(12.70 rules) c03e01_01 moves me, the host, with the move box off")
    H.push_msgs(env, { { 36, "go|1" } })
    live(env, 0.5)
    check(log_has(env, "mia walk: the other player's Mia set off, but her walk has not started here"), "(12.64 mia) a 'go' before her walk starts here changes nothing and says so")
    st.playing = true
    live(env, 1.5)
    local h = tp_report(env) and env.files["re7mp/debug.json"].health
    -- (12.69) the body pin is off by default now (the owner: "revert all of the position changes since the new position system"): nothing is read or told
    check(h and h.body_pin and h.body_pin.on == false and h.body_pin.counts.sent_busy_reads == 0, "(12.69 pin) the body pin is off by default and tells nothing")
    st.n = 1
    live(env, 2)
    h = tp_report(env) and env.files["re7mp/debug.json"].health
    check(h and h.body_pin and h.body_pin.i_am_busy_now == false, "(12.64 pin) a real cutscene is not an interaction")
    check(h and h.story and h.story.scene_rules and h.story.scene_rules.moved_by_rule == 1 and h.story.scene_rules.played_without_move == 1, "(12.64 rules) the debug file counts both rules")
    check(h and h.mia_walk and h.mia_walk.counts.not_walking_here == 1, "(12.64 mia) the debug file counts the early 'go'")
    check(h and h.dead_copies ~= nil and h.dead_copies.marked ~= nil, "(12.69) the debug file carries the dead-copy sweeper's counts")
    check(not log_has(env, "script error"), "(12.64) no script error")
    -- (12.65) the shared item box: the other player's box change is kept until my box is shut and it is a quiet moment
    H.push_msgs(env, { { 37, "b|HandgunBullet:+10;Remedy:-1" } })
    live(env, 0.5)
    check(log_has(env, "item box: Bob's box changed: HandgunBullet:+10, Remedy:-1 (applied here when your box is shut)"), "(12.65 box) the other player's box change is heard")
    h = tp_report(env) and env.files["re7mp/debug.json"].health
    check(h and h.item_box and h.item_box.counts.heard == 1, "(12.65 box) the debug file counts it")
    run_ui(env)
    check(not H.ui_has(env, "TAPES: when a tape goes in the video deck"), "(12.65) the tape tick is gone from the panel")
    -- (12.66) the other player's pause menu at the top centre, and the movies told
    H.push_msgs(env, { { 38, "p|pause" }, { 39, "v|on" }, { 39, "v|off|12" } })
    live(env, 0.5)
    h = tp_report(env) and env.files["re7mp/debug.json"].health
    check(h and h.pause_note and h.pause_note.other_now == "pause" and h.pause_note.counts.shown_frames > 0, "(12.66 pause) the other player's pause menu is shown here")
    check(h and h.movies and h.movies.counts.heard_on == 1 and h.movies.counts.heard_off == 1, "(12.66 movie) their movie's start and end are heard")
    H.push_msgs(env, { { 38, "p|-" } })
    live(env, 0.5)
    h = tp_report(env) and env.files["re7mp/debug.json"].health
    check(h and h.pause_note and h.pause_note.other_now == nil, "(12.66 pause) ...and taken away when they close it")
    -- (12.67) Marguerite's reply is played for both without moving anyone
    reset_calls()
    H.push_msgs(env, { { 12, "c07e10_80|10.00|0.00|10.00|10.00|0.00|10.00" } })
    live(env, 1)
    check(log_has(env, "c07e10_80: played for both, nobody is moved"), "(12.67 rules) Bedroom: Marguerite's reply is played for both, nobody is moved")
end
