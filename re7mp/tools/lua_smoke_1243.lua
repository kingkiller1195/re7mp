-- Checks of build 12.43 (release 0.12, alpha 10) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1243_file).
--   RE7MP_ONLY_1243=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- AS THE FAKE GAME ANSWERS; none of it has been seen in the real game. The debug file is short by default: zeros, off flags, empty lists and the "about" texts are left out (a missing key means
-- 0 / off / empty), positions and ids keep their zeros, and the panel box brings the long form back. The harness itself asks for the long form (RE7MP_TEST_FULL_DEBUG), so the older checks still read zeros.
local H = ...
local check = H.check
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, bump_remote = H.run_frames, H.run_ui, H.bump_remote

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
local function world(short)
    local env = new_environment()
    build_world(env)
    if short then env.G.RE7MP_TEST_FULL_DEBUG = nil end -- the player's own setting: the short file
    if short ~= nil then env.G.RE7MP_TEST_NO_EARLY = nil end -- ...and the player's own setting for the enemies: on until the wall throw
    load_script(env)
    host_role_files(env, "host", "tcp")
    live(env, 1.5)
    return env
end
local function count_keys(o, name, n)
    n = n or 0
    if type(o) == "table" then
        for k, v in pairs(o) do
            if k == name then n = n + 1 end
            n = count_keys(v, name, n)
        end
    end
    return n
end
local function count_values(o, pred, n)
    n = n or 0
    if type(o) == "table" then
        for _, v in pairs(o) do n = count_values(v, pred, n) end
    elseif pred(o) then
        n = n + 1
    end
    return n
end

do -- the short file (what a player has)
    local h = health(world(true))
    check(h and h.file_is_short ~= nil, "(12.43) the short debug file says that a missing key means 0 / off / empty")
    check(count_keys(h, "about") == 0, "(12.43) ...and has no 'about' texts: " .. tostring(count_keys(h, "about")))
    check(count_values(h, function(v) return v == false end) == 0, "(12.43) ...and no false values: " .. tostring(count_values(h, function(v) return v == false end)))
    check(h.solo_window ~= nil and h.solo_window.window_open == nil, "(12.43) ...a section is still there, with its off flag left out")
end

do -- the long file (the harness's default, and the panel's box)
    local h = health(world(false))
    check(h and h.file_is_short == nil, "(12.43) the long form has no 'short' note")
    check(count_keys(h, "about") > 10, "(12.43) ...and keeps the about texts: " .. tostring(count_keys(h, "about")))
    check(h.solo_window and h.solo_window.counts and h.solo_window.counts.opened == 0, "(12.43) ...and the zero counters")
end

do -- every game runs its own enemies until the wall throw: the box is on from a new game (the window itself is read by the enemy driver, which has nothing to do in this stand-in world)
    local h = health(world(true))
    local e = h.solo_window and h.solo_window.before_the_wall_throw
    check(e and e.box_on == true and e.wall_step == 800, "(12.43) a new game: the 'own enemies until the wall throw' box is on, the wall throw is step 800")
end

do -- (12.44) the puzzle census reads the scene every 5 s, solo or not, and the report names the classes it looks for
    local env = world(false)
    live(env, 12)
    local h = health(env)
    check(h.puzzle_census and h.puzzle_census.on == true and (h.puzzle_census.scans or 0) >= 1, "(12.44) the puzzle census has looked at the scene: " .. tostring(h.puzzle_census and h.puzzle_census.scans))
    check(h.puzzle_census and h.puzzle_census.per_class_here ~= nil and h.puzzle_census.per_class_here.InteractNumberLock == 0, "(12.44) ...and counts each puzzle class (none in the stand-in world)")
    check(h.puzzle_census and h.puzzle_census.vr_status ~= nil, "(12.44) ...and says whether the VR mod is there (read only)")
end
