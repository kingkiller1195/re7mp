-- Checks of build 12.48 (release 0.12, alpha 10) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1248_file).
--   RE7MP_ONLY_1248=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- AS THE FAKE GAME ANSWERS; none of it has been seen in the real game. What the build added (4 Dec), and where each part is tested:
--   * the friend's body stands 0.3 m further back at a phone or other prop of the world (slider, remembered)      -> here (the slider and the saved setting; the shift itself needs a real move list)
--   * my melee swings are sent to the host as hits with a short reach                                              -> here (the report's numbers; the swing itself needs a real clip)
--   * my copy of the host's Mia has her damage controller switched off                                             -> lua_smoke_1221.lua ("12.48 mia dc")
--   * Mia's weapon follows the one who runs her                                                                    -> lua_smoke_1221.lua ("12.48 mia weapon")
--   * the attic stairs button is pressed, not set, on the other game                                               -> lua_smoke_1218.lua ("12.48 stairs")
--   * the cupboard probe no longer looks at the neighbouring objects (off unless switched on)                      -> not testable here (it only reads)
local H = ...
local check, vec = H.check, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, bump_remote, log_has = H.run_frames, H.run_ui, H.bump_remote, H.log_has

local function live(env, secs)
    for _ = 1, math.floor(secs / 0.05 + 0.5) do run_frames(env, 0.05) bump_remote(env) end
end
local function world()
    local env = new_environment()
    build_world(env)
    load_script(env)
    host_role_files(env, "host", "tcp")
    live(env, 3)
    return env
end
local function health(env)
    live(env, 1.2)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    live(env, 0.6)
    return env.files["re7mp/debug.json"].health
end

-- 1. the prop slider: 0.3 m by default, remembered when moved
do
    local env = world()
    run_ui(env)
    live(env, 3)
    local st = env.files["re7mp/settings.json"]
    check(st and st.prop_back_m2 == 0.15, "(12.50 prop) the default is 0.15 m (settings prop_back_m2): " .. tostring(st and st.prop_back_m2))
    local env2 = world()
    env2.slider_override["Friend's body at the phone and other props: how far back (m)##prop_back"] = 0.7
    run_ui(env2)
    live(env2, 3)
    check(env2.files["re7mp/settings.json"] and env2.files["re7mp/settings.json"].prop_back_m2 == 0.7, "(12.50 prop) the slider is remembered: " .. tostring(env2.files["re7mp/settings.json"] and env2.files["re7mp/settings.json"].prop_back_m2))
    check(not log_has(env2, "script error"), "(12.48 prop) no script error")
end

-- (12.50) the 0.3 that 12.48 saved (key prop_back_m) must not override the new default: the setting is read from prop_back_m2 now
do
    local env = new_environment()
    build_world(env)
    env.files["re7mp/settings.json"] = { prop_back_m = 0.3 }
    load_script(env)
    host_role_files(env, "host", "tcp")
    live(env, 3)
    run_ui(env)
    live(env, 3)
    local st = env.files["re7mp/settings.json"]
    check(st and st.prop_back_m2 == 0.15, "(12.50 prop) a 0.3 saved by 12.48 under the old key is ignored: " .. tostring(st and st.prop_back_m2))
    check(not log_has(env, "script error"), "(12.50 prop) no script error with an old setting")
end

-- 2. the debug file carries the new 12.48 entries, with the numbers that are guesses written down
do
    local env = world()
    local h = health(env)
    local m = h.enemy_hits and h.enemy_hits.melee
    check(m ~= nil and m.reach_m == 2.6 and m.damage and m.damage.axe == 150 and m.counts and m.counts.swings == 0, "(12.48 melee) the report names the reach (2.6 m), the axe number (150) and no swings yet")
    check(h.ewpn ~= nil and h.ewpn.on == true and h.ewpn.counts and h.ewpn.counts.errors == 0, "(12.48 mia weapon) the report is there, on, no errors")
    check(h.enemy_copy_dc ~= nil and h.enemy_copy_dc.switched_off == 0, "(12.48 mia dc) the report is there and nothing was switched off in an empty world")
    check(not log_has(env, "script error"), "(12.48) no script error in a quiet world")
end
