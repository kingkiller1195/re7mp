-- Checks of build 12.7 (release 0.12, alpha 2) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1207_file).
--   RE7MP_ONLY_1207=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- What the build changed (all of it AS THE FAKE GAME ANSWERS; nothing here has been seen in the real game):
--   1. THE HIT CRASH GUARD: when the game throws an exception inside a damage call (the 25 Nov 20:10 crash on Em8000), that enemy gets no second damage call, no direct health write and
--      no health read for 30 s. An enemy that only LACKS the method (no exception) keeps the old fallback chain (checked in lua_smoke.lua next to the old fallback checks).
--   2. THE TOP BOSS BAR: named bosses only, within 10 m (read from the script's own constants here; drawing is not run).
--   3. THE GIVE-BACK for a boss copy the host stopped listing (frozen Jack at the car): only syntax-checked, not run (see the notes).
local H = ...
local check, Obj, make_go, make_td, make_scene, vec = H.check, H.Obj, H.make_go, H.make_td, H.make_scene, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, bump_remote, push_msgs, log_has, calls_have, reset_calls = H.run_frames, H.bump_remote, H.push_msgs, H.log_has, H.calls_have, H.reset_calls
local function live(env, secs)
    for _ = 1, math.floor(secs / 0.05 + 0.5) do run_frames(env, 0.05) bump_remote(env) end
end

-- 1. the crash guard
do
    local name = "Em4800"
    local tn = "app." .. name .. "." .. name .. "DamageController"
    make_td("app.HealthInfo", { fields = { { "_CurrentHealth", "System.Single" }, { "_MaxHealth", "System.Single" } } })
    make_td(tn, { fields = { { "HealthInfo", "app.HealthInfo" } } })
    make_td("app." .. name .. "Status", { fields = { { "<isStarted>k__BackingField", "System.Boolean" } } })
    local hi = Obj.new("app.HealthInfo", {}, { _CurrentHealth = 200, _MaxHealth = 1000 })
    hi.m.set_health = function(_, v) H.log_call(name .. ".set_health " .. v) hi.f._CurrentHealth = v end
    local m = {
        getHealthInfo = function() return hi end,
        newFakeDamageInfo = function(_, dmg) H.log_call(name .. ".newFakeDamageInfo") return Obj.new("app.Collision.HitController.DamageInfo", {}, { dmg = dmg }) end,
        addManualDamage = function() H.log_call(name .. ".addManualDamage") error("Invoke threw an exception") end,
        addHitDamage = function() H.log_call(name .. ".addHitDamage") error("Invoke threw an exception") end,
    }
    local dc = Obj.new(tn, m, { HealthInfo = hi })
    local st = Obj.new("app." .. name .. "Status", { get_IsDead = function() return hi.f._CurrentHealth <= 0 end }, { ["<isStarted>k__BackingField"] = true })
    local l = Obj.new("via.motion.TreeLayer", { get_MotionBankID = function() return 3 end, get_MotionID = function() return 30 end, get_Frame = function() return 1.5 end })
    local mo = Obj.new("via.motion.Motion", { getLayer = function() return l end })
    local go = make_go(name, vec(4, 0, 4), { st, dc, mo })

    local env = new_environment()
    build_world(env)
    env.scene_objects[#env.scene_objects + 1] = go
    env.scene = make_scene(env.scene_objects)
    load_script(env)
    host_role_files(env, "host", "tcp")
    live(env, 3)
    reset_calls()
    push_msgs(env, { { 9, "x|Em4800|40|4.00|0.00|4.00" } })
    live(env, 0.5)
    check(calls_have("Em4800.addManualDamage") and not calls_have("Em4800.addHitDamage") and not calls_have("Em4800.set_health"),
        "(12.7) the game throws inside addManualDamage: no addHitDamage and no direct health write follow")
    check(hi.f._CurrentHealth == 200, "(12.7) ...and the health is untouched: " .. tostring(hi.f._CurrentHealth))
    check(log_has(env, "Em4800: addManualDamage threw") and log_has(env, "no more damage calls on it for 30 s"), "(12.7) ...and the log says what happened")
    reset_calls()
    push_msgs(env, { { 9, "x|Em4800|40|4.00|0.00|4.00" } })
    live(env, 0.5)
    check(not calls_have("Em4800.newFakeDamageInfo") and not calls_have("Em4800.addManualDamage") and hi.f._CurrentHealth == 200,
        "(12.7) the next hit within 30 s touches nothing in the game's damage code")
    live(env, 31)
    reset_calls()
    push_msgs(env, { { 9, "x|Em4800|40|4.00|0.00|4.00" } })
    live(env, 0.5)
    check(calls_have("Em4800.addManualDamage"), "(12.7) after 30 s the enemy is tried again")
end

-- 2. the top bar's constants and boss rule, read from the script text
do
    local f = io.open(arg and arg[1] or "lua/re7mp.lua", "rb")
    local text = f and f:read("*a") or ""
    if f then f:close() end
    check(text:find("BAR_RANGE = 10,", 1, true) ~= nil, "(12.7) the top bar's range is 10 m")
    check(text:find("not (fam and P.BOSS[fam])", 1, true) ~= nil, "(12.7) the top bar takes the named bosses only (no 'any enemy with 2000 health')")
    check(text:find("GIVE_BACK_S = 5", 1, true) ~= nil and text:find("my copy has its AI back", 1, true) ~= nil, "(12.7) the give-back for a boss copy the host stopped listing is in the script")
end
