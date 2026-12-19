-- Checks of build 12.9 (release 0.12, alpha 2) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1209_file).
--   RE7MP_ONLY_1209=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- What the build added (all of it AS THE FAKE GAME ANSWERS; nothing here has been seen in the real game):
--   1. STORY FLAG SYNC (message kind 24): a flag that turns on here is told; a flag told by the other player is switched on here (set_Bool(true)) and not told back;
--      names with LastBoss..., the sets Weather/UI/Tutorial..., and a message naming a flag this game does not have change nothing.
--   2. ITEM USE SYNC (message kind 25): a "success" answer of ItemSelectReaction.tryUseItem is told as the gimmick's state; the other game's machine is put in that state.
--   Not run here: the quiet-moment hold (loading / cutscene / menu) and the garage-fight hold; they are only syntax-checked and read from the script text.
local H = ...
local check, Obj, make_go, make_td, make_scene, vec = H.check, H.Obj, H.make_go, H.make_td, H.make_scene, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, bump_remote, push_msgs, log_has, messages_of_kind = H.run_frames, H.run_ui, H.bump_remote, H.push_msgs, H.log_has, H.messages_of_kind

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
local function world(role, setup, settings)
    local env = new_environment()
    build_world(env)
    if setup then setup(env) end
    if settings then env.files["re7mp/settings.json"] = settings end
    load_script(env)
    host_role_files(env, role, "tcp")
    live(env, 1.5)
    return env
end
local function any_has(list, text)
    for _, s in ipairs(list) do if tostring(s):find(text, 1, true) then return true end end
    return false
end

-- a fake variables hub: h.vals[name] is the flag's value, h.writes lists every set_Bool, h.refuse makes the game ignore it
local function hub_setup(h)
    return function(env)
        local sets = {}
        for _, sd in ipairs(h.sets) do
            local vars = {}
            for _, name in ipairs(sd.vars) do
                vars[#vars + 1] = Obj.new("via.userdata.Variable", {
                    get_Name = function() return name end,
                    get_Bool = function() return h.vals[name] == true end,
                    set_Bool = function(_, v) h.writes[#h.writes + 1] = name if not h.refuse then h.vals[name] = v end end,
                })
            end
            sets[#sets + 1] = Obj.new("via.userdata.VariablesSet", { get_Name = function() return sd.name end, getVariableCount = function() return #vars end,
                getVariable = function(_, j) return vars[j + 1] end })
        end
        local hub = Obj.new("via.userdata.VariablesHub", { getUserVariablesCount = function() return #sets end, getUserVariables = function(_, i) return sets[i + 1] end })
        make_td("via.userdata.GlobalUserData", { methods = { get_VariablesHub = { static = true, params = {}, call = function() return hub end } } })
    end
end
local function new_hub()
    return {
        vals = { c03_2_Main_GetCrestInFreezerRoom = true }, writes = {},
        sets = {
            { name = "ProgressiveNumber", vars = { "c03_2_Main" } },
            { name = "Weather_Flag", vars = { "Weather_Rain" } },
            { name = "c03_2_Main_Flag", vars = { "c03_2_Main_OpenTrayInWorkshopKey", "c03_2_Main_GetCrestInFreezerRoom", "c03_2_Main_ThirdThing", "c03_2_Main_LastBossDead" } },
            { name = "c03_1_Main_Flag", vars = { "c03_1_Main_SwitchOnGarageShutter" } },
        },
    }
end

-- 1a. what this game turns on is told; what it already had on is told once at the start (the catch-up); the false ones are not
do
    local h = new_hub()
    local env = world("host", hub_setup(h))
    live(env, 8)
    local m = messages_of_kind(env, 24)
    check(#m == 1 and m[1]:find("^g|c03_2_Main_Flag|") and m[1]:find("GetCrestInFreezerRoom", 1, true) and not m[1]:find("OpenTray", 1, true),
        "(12.9 flags) the flag that is already on is told once (catch-up), the others are not: " .. #m .. " " .. tostring(m[1]))
    h.vals.c03_2_Main_OpenTrayInWorkshopKey = true
    live(env, 2)
    m = messages_of_kind(env, 24)
    check(#m == 2 and m[2] == "g|c03_2_Main_Flag|OpenTrayInWorkshopKey", "(12.9 flags) a flag that turns on here is told, with the set's own beginning left out: " .. #m .. " " .. tostring(m[2]))
    h.vals.c03_2_Main_LastBossDead = true
    h.vals.Weather_Rain = true
    live(env, 2)
    check(#messages_of_kind(env, 24) == 2, "(12.9 flags) a name with LastBoss and a flag of the Weather set are not told: " .. #messages_of_kind(env, 24))
    check(#h.writes == 0, "(12.9 flags) nothing is ever written to a flag that is on here")
    local d = health(env).story_flags
    check(d and d.counts.flags == 4 and d.baseline_done == true and d.counts.told == 1 and d.counts.catch_told == 1, "(12.9 flags) the debug file: flags " .. tostring(d and d.counts.flags) .. " (the two denied ones and the Weather set are left out), told " .. tostring(d and d.counts.told))
    check(not log_has(env, "script error"), "(12.9 flags) no script error")
end

-- 1b. the other player's flag (as the joiner and as the host): switched on here with set_Bool(true), once, and not told back
for _, role in ipairs({ "join", "host" }) do
    local h = new_hub()
    local env = world(role, hub_setup(h))
    live(env, 8)
    local before = #messages_of_kind(env, 24)
    push_msgs(env, { { 24, "g|c03_2_Main_Flag|ThirdThing,OpenTrayInWorkshopKey" } })
    live(env, 3)
    check(h.vals.c03_2_Main_ThirdThing == true and h.vals.c03_2_Main_OpenTrayInWorkshopKey == true and #h.writes == 2,
        "(12.9 flags/" .. role .. ") both flags the other player has on are switched on here, two writes: " .. #h.writes)
    live(env, 3)
    check(#messages_of_kind(env, 24) == before, "(12.9 flags/" .. role .. ") ...and not told back: " .. before .. " -> " .. #messages_of_kind(env, 24))
    push_msgs(env, { { 24, "g|c03_2_Main_Flag|ThirdThing" } })
    live(env, 3)
    check(#h.writes == 2, "(12.9 flags/" .. role .. ") a flag that is already on here is not written again")
    -- a name the game does not have, a denied name, a flag of the garage fight's own and a broken message
    push_msgs(env, { { 24, "g|c03_2_Main_Flag|NoSuchFlag" }, { 24, "g|c03_2_Main_Flag|LastBossDead" }, { 24, "garbage" } })
    live(env, 3)
    check(#h.writes == 2 and h.vals.c03_2_Main_LastBossDead ~= true, "(12.9 flags/" .. role .. ") an unknown name, a LastBoss name and a broken message change nothing: " .. #h.writes)
    local d = health(env).story_flags
    check(d.counts.applied == 2 and d.counts.already >= 1 and d.counts.bad_message == 1 and #d.waiting_to_be_switched_on == 1,
        "(12.9 flags/" .. role .. ") the debug file: set " .. tostring(d.counts.applied) .. ", already " .. tostring(d.counts.already) .. ", bad " .. tostring(d.counts.bad_message) .. ", waiting " .. tostring(#d.waiting_to_be_switched_on))
    check(not log_has(env, "script error"), "(12.9 flags/" .. role .. ") no script error")
end

-- 1c. the game does not take the write: three tries, then given up (no loop)
do
    local h = new_hub()
    h.refuse = true
    local env = world("join", hub_setup(h))
    live(env, 8)
    push_msgs(env, { { 24, "g|c03_2_Main_Flag|ThirdThing" } })
    live(env, 8)
    local d = health(env).story_flags
    check(#h.writes == 3 and d.counts.gave_up == 1 and #d.waiting_to_be_switched_on == 0, "(12.9 flags) a flag the game will not take is tried 3 times, then given up: " .. #h.writes .. " writes, gave up " .. tostring(d.counts.gave_up))
end

-- 1d. the switch: with the box off nothing is read, told or written
do
    local h = new_hub()
    local env = world("join", hub_setup(h), { story_flag_sync = false })
    live(env, 8)
    push_msgs(env, { { 24, "g|c03_2_Main_Flag|ThirdThing" } })
    live(env, 4)
    check(#h.writes == 0 and #messages_of_kind(env, 24) == 0, "(12.9 flags) story_flag_sync=false: nothing told, nothing written")
end

-- 1e. a load turns flags on all at once: that is the game loading, so nothing is told for it (and nothing is read while it loads); a flag turned on later is told again
do
    local h = new_hub()
    local env = world("host", hub_setup(h))
    local gm = Obj.new("app.GameManager", {}, { ["<IsSceneLoading>k__BackingField"] = false, RequestChapterJump = false, RequestPlayerChange = false })
    env.singletons["app.GameManager"] = gm
    live(env, 8)
    local n0 = #messages_of_kind(env, 24)
    gm.f["<IsSceneLoading>k__BackingField"] = true
    live(env, 1)
    h.vals.c03_2_Main_ThirdThing, h.vals.c03_2_Main_OpenTrayInWorkshopKey = true, true -- the save's flags arrive
    live(env, 1)
    gm.f["<IsSceneLoading>k__BackingField"] = false
    live(env, 4)
    check(#messages_of_kind(env, 24) == n0, "(12.9 flags) flags that turn on while a save loads are not told: " .. n0 .. " -> " .. #messages_of_kind(env, 24))
    live(env, 8)
    h.vals.c03_1_Main_SwitchOnGarageShutter = true
    live(env, 2)
    local m = messages_of_kind(env, 24)
    check(#m == n0 + 1 and m[#m] == "g|c03_1_Main_Flag|SwitchOnGarageShutter", "(12.9 flags) a flag that turns on after the quiet seconds is told again: " .. #m .. " " .. tostring(m[#m]))
    local d = health(env).story_flags
    check(d.counts.load_flips == 2, "(12.9 flags) the debug file counts the two load flips: " .. tostring(d.counts.load_flips))
end

-- 2. item use: the game's success answer is told as the gimmick's state; the other game's machine is put in that state
local KEY = "InteractDogDoor<Hall@1.0,2.0,3.0"
local function reaction_setup(spec)
    return function(env)
        make_td("app.ItemSelectReaction", { methods = { tryUseItem = {} } })
        local fsm_states = { cur = spec.cur or "Idle", sets = {} }
        local fsm = Obj.new("via.fsm.Fsm", {
            ["getCurrentState(System.UInt32)"] = function() return fsm_states.cur end,
            ["hasState(System.String)"] = function(_, s) return s == "SelectSuccessA" end,
            ["setCurrentState(System.String)"] = function(_, s) fsm_states.sets[#fsm_states.sets + 1] = s fsm_states.cur = s end,
        })
        local comps = {}
        local go = make_go("InteractDogDoor", vec(1, 2, 3), comps)
        local par = make_go("Hall", vec(0, 0, 0), {})
        go.tr = go.tr or nil
        local list = { Obj.new("app.ItemSelectReaction.ReactionSetting", {}, { ItemID = "DogHeadA", StateName = "SelectSuccessA", Result = 0 }) }
        local lst = { get_Count = function() return #list end, get_Item = function(_, i) return list[i + 1] end }
        local react = Obj.new("app.ItemSelectReaction", { get_GameObject = function() return go end }, { ReactionSettings = Obj.new("System.Collections.Generic.List", lst), FsmObj = go })
        comps[1], comps[2] = react, fsm
        env.react, env.fsm_states, env.react_parent = react, fsm_states, par
        local orig = env.scene.m["findComponents(System.Type)"]
        env.scene.m["findComponents(System.Type)"] = function(self, t)
            if t == "app.ItemSelectReaction" then return { get_elements = function() return { react } end } end
            return orig(self, t)
        end
    end
end
do
    local env = world("host", reaction_setup({}))
    check(env.hooks["app.ItemSelectReaction.tryUseItem"] ~= nil, "(12.9 item use) the tryUseItem call is hooked")
    local item = Obj.new("System.String", { ["ToString()"] = function() return "DogHeadA" end })
    env.hooks["app.ItemSelectReaction.tryUseItem"]({ nil, env.react, item })
    env.posthooks["app.ItemSelectReaction.tryUseItem"](0)
    live(env, 2)
    local m = messages_of_kind(env, 25)
    check(#m >= 1, "(12.9 item use) the game's success answer is told to the other player: " .. #m)
    -- a refusal (a result other than 0) tells nothing
    local n0 = #messages_of_kind(env, 25)
    env.hooks["app.ItemSelectReaction.tryUseItem"]({ nil, env.react, item })
    env.posthooks["app.ItemSelectReaction.tryUseItem"](1)
    live(env, 2)
    check(#messages_of_kind(env, 25) == n0, "(12.9 item use) a refused use (result 1) tells nothing")
    check(not log_has(env, "script error"), "(12.9 item use) no script error")
end

-- 3. the other player's use: put into the same state once, a machine with no state yet waits, the same use twice is one change
do
    local env = world("join", reaction_setup({}))
    live(env, 3)
    local key = nil
    local env_h = world("host", reaction_setup({}))
    env_h.hooks["app.ItemSelectReaction.tryUseItem"]({ nil, env_h.react, Obj.new("System.String", { ["ToString()"] = function() return "DogHeadA" end }) })
    env_h.posthooks["app.ItemSelectReaction.tryUseItem"](0)
    live(env_h, 2)
    local m = messages_of_kind(env_h, 25)
    key = m[1]
    check(key and key:find("^i|SelectSuccessA||DogHeadA|") ~= nil, "(12.9 item use) the message names the state, the item and the gimmick: " .. tostring(key))
    if key then
        push_msgs(env, { { 25, key }, { 25, key } })
        live(env, 3)
        check(#env.fsm_states.sets == 1 and env.fsm_states.sets[1] == "SelectSuccessA", "(12.9 item use) the other player's use puts the gimmick's machine in SelectSuccessA once: " .. table.concat(env.fsm_states.sets, ","))
        check(#messages_of_kind(env, 25) == 0, "(12.9 item use) ...and it is not told back")
    end
    local env2 = world("join", reaction_setup({ cur = "" }))
    if key then
        push_msgs(env2, { { 25, key } })
        live(env2, 4)
        check(#env2.fsm_states.sets == 0, "(12.9 item use) a machine with no current state (the player is far) is not touched yet")
        env2.fsm_states.cur = "Idle"
        live(env2, 4)
        check(#env2.fsm_states.sets == 1, "(12.9 item use) ...and is set as soon as it runs: " .. #env2.fsm_states.sets)
    end
end

-- 3b. (12.43, the hallway chain cutter that "keeps forcing, never opens") a machine that is already PAST the wanted state is not set back to it, and the same state is not set again
do
    local envh = world("host", reaction_setup({}))
    envh.hooks["app.ItemSelectReaction.tryUseItem"]({ nil, envh.react, Obj.new("System.String", { ["ToString()"] = function() return "DogHeadA" end }) })
    envh.posthooks["app.ItemSelectReaction.tryUseItem"](0)
    live(envh, 2)
    local key = messages_of_kind(envh, 25)[1]
    if key then
        local env = world("join", reaction_setup({ cur = "Open" }))
        push_msgs(env, { { 25, key } })
        live(env, 4)
        check(#env.fsm_states.sets == 0, "(12.43 item use) a gimmick already in Open is not put back in SelectSuccessA: " .. table.concat(env.fsm_states.sets, ","))
        local env2 = world("join", reaction_setup({ cur = "SelectSuccessA" }))
        push_msgs(env2, { { 25, key } })
        live(env2, 4)
        check(#env2.fsm_states.sets == 0, "(12.43 item use) a gimmick already in the wanted state is not set again: " .. table.concat(env2.fsm_states.sets, ","))
    else
        check(false, "(12.43 item use) the host told nothing")
    end
end

-- 4. the parts that need the real game are read from the script text: the quiet-moment gate, the garage hold, the crash markers
do
    local f = io.open(arg and arg[1] or "lua/re7mp.lua", "rb")
    local text = f and f:read("*a") or ""
    if f then f:close() end
    check(text:find('return "loading"', 1, true) and text:find('"a load just ended"', 1, true) and text:find('"my own cutscene just ended"', 1, true), "(12.9) flags and item use wait for a quiet moment (loading, a load just ended, my own cutscene)")
    check(text:find('name == "c03_1_Main_SwitchOnGarageShutter"', 1, true) and text:find("GARAGE_LO = 800, GARAGE_HI = 1100", 1, true), "(12.9) the garage fight's own flags wait for steps 800 to 1099, the shutter switch flag does not")
    check(text:find('d.stage == "sflag"', 1, true) and text:find('d.stage == "iuse"', 1, true) and text:find("tracer.sflag_suspect = true", 1, true) and text:find("tracer.iuse_suspect = true", 1, true), "(12.9) both have a crash marker")
end
