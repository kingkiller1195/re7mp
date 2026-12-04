-- Checks of build 12.36 (release 0.12, alpha 9) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1236_file).
--   RE7MP_ONLY_1236=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- AS THE FAKE GAME ANSWERS; none of it has been seen in the real game. From the owner's 2 Dec test of 12.35 on two PCs:
--   * Mia's wall throw: the window "every game runs its own enemies" opened only on the game that STARTED the scene (the joiner's file: opened 1; the host's: opened 0), so the host's hand-over kept
--     running during the scene and switched Mia's AI off at 1558 s. It now opens on the game that HEARS about the scene too.
--   * the disk-stall report exists and is quiet on a PC without stalls.
local H = ...
local check, Obj = H.check, H.Obj
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, bump_remote, push_msgs = H.run_frames, H.run_ui, H.bump_remote, H.push_msgs

local function live(env, secs)
    for _ = 1, math.floor(secs / 0.05 + 0.5) do run_frames(env, 0.05) bump_remote(env) end
end
local function health(env)
    live(env, 1.2)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    live(env, 0.6)
    return env.files["re7mp/debug.json"].health
end
local STORY_BOX = "Story sync: tell the other player when I start a cutscene, and show theirs (hooks app.GameManager.requestEvent). Not remembered"
local function world(solo_on)
    local env = new_environment()
    build_world(env)
    load_script(env)
    host_role_files(env, "host", "tcp")
    live(env, 1.5)
    env.check_override[STORY_BOX] = true -- (the story sync is off in the fake game until the box is ticked, as in the 12.29 tests)
    run_ui(env)
    if solo_on ~= false then -- (12.37: the wall-throw window is a tick box, off by default; these tests are about the window itself, so they tick it)
        for label in pairs(env.seen_checks or {}) do
            local pre = "    Mia's wall throw (scene c01e04_00)"
            if label:sub(1, #pre) == pre then env.check_override[label] = true end
        end
        run_ui(env)
    end
    live(env, 0.5)
    return env
end

-- 1. the HOST hears that the joiner started Mia's wall throw (story message, kind 12): its window opens, and a second message for the same scene keeps the one window
do
    local env = world()
    local h0 = health(env)
    check(h0.solo_window and h0.solo_window.counts.opened == 0 and h0.solo_window.window_open == false, "(12.36) before any scene the wall-throw window is closed")
    push_msgs(env, { { 12, "c01e04_00|-2.8|0.0|0.7|" } })
    live(env, 1.0)
    local h1 = health(env)
    check(h1.solo_window.counts.opened == 1 and h1.solo_window.window_open == true and h1.solo_window.scene == "c01e04_00",
        "(12.36) the host that HEARS of c01e04_00 opens the wall-throw window (the story hook never fires for a scene played here for the other player)")
    push_msgs(env, { { 12, "c01e04_00|-2.8|0.0|0.7|" } })
    live(env, 1.0)
    local h2 = health(env)
    check(h2.solo_window.counts.opened == 1, "(12.36) the same scene heard twice within 10 s keeps its one window")
end

-- 2. another scene opens no window
do
    local env = world()
    push_msgs(env, { { 12, "c01e00_00|13.1|-6.8|5.8|" } })
    live(env, 1.0)
    local h = health(env)
    check(h.solo_window.counts.opened == 0, "(12.36) a scene that is not Mia's wall throw opens no window")
end

-- 2b. (12.37) with the box off (the default) the scene opens no window and the log says why
do
    local env = world(false)
    push_msgs(env, { { 12, "c01e04_00|-2.8|0.0|0.7|" } })
    live(env, 1.0)
    local h = health(env)
    check(h.solo_window.box_on == false and h.solo_window.counts.opened == 0 and h.solo_window.window_open == false and tostring(h.solo_window.last):find("the box is off", 1, true),
        "(12.37) with the wall-throw box off the scene opens no window and the log says the enemies are shared as always")
end

-- 3. the disk report is there and quiet on a PC without stalls; the pose pace is the normal one
do
    local env = world()
    local h = health(env)
    local d = h.disk_stalls
    check(d ~= nil and d.counts.stalls == 0 and d.slow_now == false and d.counts.slow_periods == 0, "(12.36) the disk-stall report is quiet when no file write stalled")
    check(d ~= nil and d.slow_gap_s > d.normal_gap_s, "(12.36) the slow pace is slower than the normal pace")
end

-- 4. (12.38) the crow probe is off until ticked, scans when ticked and finds nothing in a scene without crows; the ladder report is there
do
    local env = world()
    local h0 = health(env)
    check(h0.crow_probe ~= nil and h0.crow_probe.on == false and h0.crow_probe.counts.scans == 0, "(12.38) the crow probe is off by default and has not scanned")
    check(h0.motion_banks ~= nil and h0.motion_banks.scripted_moves ~= nil and h0.motion_banks.scripted_moves.ladder_back ~= nil and h0.motion_banks.scripted_moves.ladder_back.metres > 0 and h0.motion_banks.scripted_moves.ladder_back.biggest_m == 0, "(12.38) the ladder back-shift is reported and unused before any ladder move")
    check(h0.motion_banks.scripted_moves.gimmicks ~= nil and h0.motion_banks.scripted_moves.gimmicks.counts.probes == 0, "(12.39) the scripted-move prop probe is reported and has not run")
    for label in pairs(env.seen_checks or {}) do
        local pre = "    Crow probe (reads only)"
        if label:sub(1, #pre) == pre then env.check_override[label] = true end
    end
    run_ui(env)
    live(env, 6.5)
    local h1 = health(env)
    check(h1.crow_probe.on == true and h1.crow_probe.counts.scans >= 1 and h1.crow_probe.counts.errors == 0, "(12.38) ticked, the crow probe scans (and does not fail)")
end
