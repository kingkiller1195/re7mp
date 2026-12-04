-- Checks of build 12.34 (release 0.12, alpha 9) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1234_file).
--   RE7MP_ONLY_1234=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- AS THE FAKE GAME ANSWERS; none of it has been seen in the real game. The bleed-out (pstat.bleed), from the owner's answers of 2 Dec: a downed player has 40 s (here the slider's
-- minimum, 10 s, to keep the test short); at 0 the game is over for BOTH; a player who is helped up has the timer reset; the helper's "reviving" message holds the clock.
local H = ...
local check, Obj = H.check, H.Obj
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, bump_remote, push_msgs, messages_of_kind, ui_has = H.run_frames, H.run_ui, H.bump_remote, H.push_msgs, H.messages_of_kind, H.ui_has

local function live(env, secs)
    for _ = 1, math.floor(secs / 0.05 + 0.5) do run_frames(env, 0.05) bump_remote(env) end
end
local function hit(env, new_hp) -- what the game does for a hit (as in scenario 8 of lua_smoke.lua)
    local hi = env.player_hi
    env.hooks["app.HealthInfo.set_health"]({ 0, hi })
    hi.f._CurrentHealth = new_hp
    env.posthooks["app.HealthInfo.set_health"](nil)
end
local function health(env)
    live(env, 1.2)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    live(env, 0.6)
    return env.files["re7mp/debug.json"].health
end
local function world(settings)
    local env = new_environment()
    build_world(env)
    env.files["re7mp/settings.json"] = settings or { death_mode_choice = 4, bleed_secs = 10 }
    load_script(env)
    host_role_files(env, "host", "tcp")
    live(env, 1.5)
    return env
end
local function has_payload(env, kind, needle)
    for _, m in ipairs(messages_of_kind(env, kind)) do if tostring(m):find(needle, 1, true) then return true end end
    return false
end

-- 1. nobody helps: after the seconds the game is over for me and the other game is told
do
    local env = world()
    hit(env, 0)
    live(env, 5)
    check(env.player_hi.f._CurrentHealth == 1, "(12.34 bleed) 5 s after going down I am still held at 1 health")
    check(has_payload(env, 7, "e|bleed|"), "(12.34 bleed) the other game is told the seconds left")
    live(env, 6.5)
    run_ui(env)
    check(ui_has(env, "You bled out"), "(12.34 bleed) after the 10 s my game is ended (the panel says I bled out)")
    check(has_payload(env, 4, "bleed"), "(12.34 bleed) ...and the other game is told I bled out (death message 'bleed')")
    local b = health(env).bleed_out
    check(b and b.counts.started == 1 and b.counts.bled_out == 1, "(12.34 bleed) the debug file counts one timer started and one bleed-out")
end

-- 2. helped up with time left: the timer is gone, and starts again at full the next time
do
    local env = world()
    hit(env, 0)
    live(env, 5)
    push_msgs(env, { { 7, "e|revive||2.00|1.60|0.00" } })
    live(env, 1.5)
    local b = health(env).bleed_out
    check(b and b.left_now == nil and b.counts.ended_with_time_left == 1, "(12.34 bleed) helped up: the timer is gone (ended with time left: " .. tostring(b and b.counts.ended_with_time_left) .. ")")
    live(env, 12)
    check(env.player_hi.f._CurrentHealth ~= 0 and not has_payload(env, 4, "bleed"), "(12.34 bleed) ...and nothing happens when the old 10 s would have run out")
    hit(env, 0)
    live(env, 3)
    local b2 = health(env).bleed_out
    check(b2 and b2.left_now and b2.left_now > 5 and b2.counts.started == 2, "(12.34 bleed) down again: a new timer, started at full again (left " .. tostring(b2 and b2.left_now) .. ")")
end

-- 3. the helper's "reviving" holds the clock
do
    local env = world()
    hit(env, 0)
    for _ = 1, 14 do
        push_msgs(env, { { 7, "e|reviving||2.00|1.60|0.00" } })
        live(env, 1.0)
    end
    check(env.player_hi.f._CurrentHealth == 1 and not has_payload(env, 4, "bleed"), "(12.34 bleed) while the helper's revive is heard the clock waits (14 s passed, 10 s timer)")
    live(env, 11)
    run_ui(env)
    check(ui_has(env, "You bled out"), "(12.34 bleed) when it stops being heard the clock runs on and my game is ended")
end

-- 4. the other player bled out: game over for me, down or not
do
    local env = world()
    push_msgs(env, { { 4, "bleed" } })
    live(env, 1.0)
    run_ui(env)
    check(ui_has(env, "bled out: the team is wiped"), "(12.34 bleed) their bleed-out ends my game even though I am not down")
end

-- 5. the box is off: no timer
do
    local env = world({ death_mode_choice = 4, bleed_on = false })
    hit(env, 0)
    live(env, 50)
    check(env.player_hi.f._CurrentHealth == 1 and not has_payload(env, 4, "bleed"), "(12.34 bleed) with the box off a downed player is not timed")
end
