-- Checks of build 12.20 (release 0.12, alpha 4) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1220_file).
--   RE7MP_ONLY_1220=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- What the build changed (as the fake game answers; not seen in the real game):
--   STORY FLAGS, "first look not done": the owner's 27 Nov file showed the first look at 4.4 s with the game's variable hub still EMPTY (0 sets, title screen). The reader marked itself
--   done with 0 flags and never looked again, so every flag the other player told was "not found here: given up". Now a look that finds no flag is not the first look: the hub is
--   asked again every 5 s (first 6 looks), then every 20 s, until flags are there; flags told in the meantime wait (they are kept for 600 s) and are switched on when found.
--   TWO-PLAYER FILES of 27 Nov (12.19): both games unsynced, buttons pressed by themselves, story parts left behind. Changes checked below:
--   BUTTONS: a told press is kept 20 s (was 600), so it cannot fire when my player walks up to the button much later; a press is NOT told again to a player who comes back;
--   a lock or chain is only set while my player is within 12 m of it (the lock tests with the walk-up are in lua_smoke_1218.lua).
--   FLAGS: the profile's own flags (unlocked difficulties, DLC, store, achievements, narration sounds) are never copied between two players.
--   STORY POINTS: the automatic check is every 5 s (was 10) and a part that fell (a load rewound it) is pulled forward again after 30 s if still behind (those tests are in lua_smoke_1206.lua).
local H = ...
local check, Obj, make_td, make_go, vec, messages_of_kind = H.check, H.Obj, H.make_td, H.make_go, H.vec, H.messages_of_kind
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, bump_remote, push_msgs, log_has = H.run_frames, H.run_ui, H.bump_remote, H.push_msgs, H.log_has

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
local function world(role, setup)
    local env = new_environment()
    build_world(env)
    if setup then setup(env) end
    load_script(env)
    host_role_files(env, role, "tcp")
    live(env, 1.5)
    return env
end

-- a hub whose sets can change while the game runs: h.sets is read again on every question, h.count_calls counts the "how many sets" questions
local function dynamic_hub(h)
    return function(env)
        local function built()
            local sets = {}
            for _, sd in ipairs(h.sets) do
                local vars = {}
                for _, name in ipairs(sd.vars) do
                    vars[#vars + 1] = Obj.new("via.userdata.Variable", {
                        get_Name = function() return name end,
                        get_Bool = function() return h.vals[name] == true end,
                        set_Bool = function(_, v) h.writes[#h.writes + 1] = name h.vals[name] = v end,
                    })
                end
                sets[#sets + 1] = Obj.new("via.userdata.VariablesSet", { get_Name = function() return sd.name end, getVariableCount = function() return #vars end,
                    getVariable = function(_, j) return vars[j + 1] end })
            end
            return sets
        end
        local cache, cache_n = nil, -1
        local function sets_now()
            if not cache or cache_n ~= #h.sets then cache, cache_n = built(), #h.sets end
            return cache
        end
        local hub = Obj.new("via.userdata.VariablesHub", {
            getUserVariablesCount = function() h.count_calls = h.count_calls + 1 return #sets_now() end,
            getUserVariables = function(_, i) return sets_now()[i + 1] end,
        })
        make_td("via.userdata.GlobalUserData", { methods = { get_VariablesHub = { static = true, params = {}, call = function() return hub end } } })
    end
end
local FULL = {
    { name = "ProgressiveNumber", vars = { "c03_2_Main" } },
    { name = "c03_2_Main_Flag", vars = { "c03_2_Main_OpenTrayInWorkshopKey", "c03_2_Main_GetCrestInFreezerRoom", "c03_2_Main_ThirdThing" } },
    { name = "c01_Flag", vars = { "c01_Mia_WakeUpEnd" } },
}

-- 1. the owner's case: the hub is empty at the start, the flags come later; a flag told in the meantime is kept and switched on once they are there
do
    local h = { sets = {}, vals = {}, writes = {}, count_calls = 0 }
    local env = world("join", dynamic_hub(h))
    live(env, 6)
    local d = health(env).story_flags
    check(d and d.baseline_done == false and d.counts.flags == 0, "(12.20 flags) an empty hub: no flag, the first look is not done")
    check(tostring(d.status):find("no flag in the game's variable hub yet", 1, true) ~= nil, "(12.20 flags) ...and the status says so instead of '0 flags in 0 sets': " .. tostring(d.status))
    check(h.count_calls >= 2, "(12.20 flags) ...and the hub is asked again, not once: " .. h.count_calls .. " questions in 10 s")
    push_msgs(env, { { 24, "g|c03_2_Main_Flag|ThirdThing" } })
    live(env, 4)
    d = health(env).story_flags
    check(#d.waiting_to_be_switched_on == 1 and d.counts.unknown == 0 and #h.writes == 0, "(12.20 flags) a flag told while the hub is empty waits (not given up): waiting " .. #d.waiting_to_be_switched_on .. ", unknown " .. tostring(d.counts.unknown))
    -- the game loads a save: the hub has its sets
    h.sets = FULL
    live(env, 8)
    d = health(env).story_flags
    check(d.baseline_done == true and d.counts.flags == 4, "(12.20 flags) the hub fills: the first look is done, " .. tostring(d.counts.flags) .. " flags")
    check(h.vals.c03_2_Main_ThirdThing == true and #h.writes == 1 and d.counts.applied == 1 and #d.waiting_to_be_switched_on == 0,
        "(12.20 flags) ...and the flag that was waiting is switched on, once: writes " .. #h.writes .. ", applied " .. tostring(d.counts.applied))
    check(not tostring(d.status):find("first look not done", 1, true), "(12.20 flags) the status no longer says the first look is not done: " .. tostring(d.status))
    local seen = false
    for _, e in ipairs(d.events) do if e:find("the flags were found on look", 1, true) then seen = true end end
    check(seen, "(12.20 flags) the journal says on which look they were found")
    check(not log_has(env, "script error"), "(12.20 flags) no script error")
end

-- 2. a hub with only sets that are left out (Weather) is the same as an empty one: not a first look
do
    local h = { sets = { { name = "Weather_Flag", vars = { "Weather_Rain" } }, { name = "ProgressiveNumber", vars = { "c03_2_Main" } } }, vals = {}, writes = {}, count_calls = 0 }
    local env = world("host", dynamic_hub(h))
    live(env, 8)
    local d = health(env).story_flags
    check(d.baseline_done == false and d.counts.flags == 0 and d.dead == false, "(12.20 flags) only left-out sets: still no first look, not dead")
    h.sets = FULL
    live(env, 8)
    d = health(env).story_flags
    check(d.baseline_done == true and d.counts.flags == 4, "(12.20 flags) ...and the flags are taken when the real sets come: " .. tostring(d.counts.flags))
end

-- 3. the looking is slow: five seconds apart for six looks, then twenty (an empty hub costs one question each time)
do
    local h = { sets = {}, vals = {}, writes = {}, count_calls = 0 }
    local env = world("host", dynamic_hub(h))
    live(env, 60)
    local n = h.count_calls
    check(n >= 6 and n <= 9, "(12.20 flags) 61 s of an empty hub cost " .. n .. " questions (6 quick looks, then one each 20 s), not one a frame or one each 5 s for ever")
    local d = health(env).story_flags
    check(d.dead == false and d.counts.errors == 0, "(12.20 flags) an empty hub is not an error and does not kill the reader")
end

-- 4. a hub that has its flags from the start is looked through once, as before
do
    local h = { sets = FULL, vals = { c03_2_Main_GetCrestInFreezerRoom = true }, writes = {}, count_calls = 0 }
    local env = world("host", dynamic_hub(h))
    live(env, 6)
    local d = health(env).story_flags
    check(d.baseline_done == true and d.counts.flags == 4 and h.count_calls == 1, "(12.20 flags) a full hub is looked through at once, with one question: flags " .. tostring(d.counts.flags) .. ", questions " .. h.count_calls)
end

-- =============================================================================================
-- (12.20) two-player files: buttons and the profile's flags
-- =============================================================================================
local BTN = "sm1874_ShipElevatorControlPanel01A_Push"
local KEY = BTN .. "<@2.0,0.4,1.0"
local function button_setup(specs)
    return function(env)
        env.buttons, env.btn_list = {}, {}
        for i, sp in ipairs(specs) do
            local b = { presses = 0 }
            local comps = {}
            local go = make_go(sp.name, vec(sp.x, 0.4, sp.z), comps)
            local c = Obj.new("app.InteractSendFsm", { get_GameObject = function() return go end,
                successInteract = function() b.presses = b.presses + 1 b.c.f.InteractSuccessCount = b.c.f.InteractSuccessCount + 1 end }, { InteractSuccessCount = sp.count or 0 })
            b.c = c
            comps[1] = c
            env.buttons[i] = b
            env.btn_list[i] = c
        end
        local orig = env.scene.m["findComponents(System.Type)"]
        env.scene.m["findComponents(System.Type)"] = function(self, t)
            if t == "app.InteractSendFsm" then return { get_elements = function() return env.btn_list end } end
            return orig(self, t)
        end
    end
end
local function live_without_peer(env, secs) -- the other player's game is gone: no heartbeat is answered
    for _ = 1, math.floor(secs / 0.05 + 0.5) do run_frames(env, 0.05) end
end

-- 5. a press told while my player is far from the button is not kept for ten minutes: after 20 s it is dropped (it fired by itself when the player walked up later)
do
    local env = world("join", button_setup({ { name = BTN, x = 2, z = 1 } }))
    env.camera_pos = vec(50, 1.6, 0)
    live(env, 3)
    push_msgs(env, { { 26, "p||1|" .. KEY } })
    live(env, 25)
    env.camera_pos = vec(0, 1.6, 0)
    live(env, 4)
    local d = health(env).button_sync
    check(env.buttons[1].presses == 0, "(12.20 button) a press told 25 s ago, while I was far away, is not made when I walk up now: " .. env.buttons[1].presses)
    check(d.counts.heard == 1 and d.counts.applied == 0, "(12.20 button) ...heard 1, pressed 0: " .. tostring(d.counts.heard) .. " " .. tostring(d.counts.applied))
end
do -- ...but a press told a few seconds ago still waits for the walk-up
    local env = world("join", button_setup({ { name = BTN, x = 2, z = 1 } }))
    env.camera_pos = vec(50, 1.6, 0)
    live(env, 3)
    push_msgs(env, { { 26, "p||1|" .. KEY } })
    live(env, 8)
    env.camera_pos = vec(0, 1.6, 0)
    live(env, 4)
    check(env.buttons[1].presses == 1, "(12.20 button) a press told 8 s ago is still made when I walk up: " .. env.buttons[1].presses)
end

-- 6. a press made here is told once; when the other player's game goes away and comes back it is NOT told again (the old press fired in a room nobody had touched)
for _, role in ipairs({ "host", "join" }) do
    local env = world(role, button_setup({ { name = BTN, x = 2, z = 1 } }))
    env.camera_pos = vec(0, 1.6, 0)
    live(env, 3)
    env.buttons[1].c.f.InteractSuccessCount = 1
    live(env, 2)
    check(#messages_of_kind(env, 26) == 1, "(12.20 button/" .. role .. ") my press is told once: " .. #messages_of_kind(env, 26))
    live_without_peer(env, 14)
    live(env, 12)
    check(#messages_of_kind(env, 26) == 1, "(12.20 button/" .. role .. ") ...and not told again when the other player's game comes back: " .. #messages_of_kind(env, 26))
    check(not log_has(env, "script error"), "(12.20 button/" .. role .. ") no script error")
end

-- 7. the profile's flags are not taken or copied: Hard_Unlocked, the DLC "Got", the store's "SaleNever", achievements, narration sounds
do
    local PROFILE = {
        { name = "ProgressiveNumber", vars = { "c03_2_Main" } },
        { name = "c03_2_Main_Flag", vars = { "c03_2_Main_OpenTrayInWorkshopKey", "c03_2_Main_GetCrestInFreezerRoom", "c03_2_Main_ThirdThing" } },
        { name = "c01_Flag", vars = { "c01_Mia_WakeUpEnd", "ClearHard_Unlocked", "DlcEpisode1_Got", "DlcEpisode1_SaleNever" } },
        { name = "RewardUnlocked_Flag", vars = { "ClearNormal" } },
        { name = "UnLockAchievement_Flag", vars = { "Ach01" } },
        { name = "NarrativeSound_Flag", vars = { "Snd01" } },
        { name = "StoreEpisodeSale_Flag", vars = { "Sale01" } },
    }
    local h = { sets = PROFILE, vals = { ClearHard_Unlocked = true, DlcEpisode1_Got = true, ClearNormal = true, Ach01 = true, c01_Mia_WakeUpEnd = true }, writes = {}, count_calls = 0 }
    local env = world("host", dynamic_hub(h))
    live(env, 6)
    local d = health(env).story_flags
    check(d.baseline_done == true and d.counts.flags == 4, "(12.20 flags) only the story's flags are taken from a hub that also holds the profile's: " .. tostring(d.counts.flags) .. " (4 expected: the 3 of c03_2_Main_Flag and c01_Mia_WakeUpEnd)")
    local told = messages_of_kind(env, 24)
    local text = table.concat(told, "\n")
    check(text:find("Unlocked", 1, true) == nil and text:find("DlcEpisode", 1, true) == nil and text:find("Ach01", 1, true) == nil and text:find("ClearNormal", 1, true) == nil,
        "(12.20 flags) nothing of the profile is told to the other player: " .. text:sub(1, 120))
    check(text:find("Mia_WakeUpEnd", 1, true) ~= nil, "(12.20 flags) ...while the story's own flag is: " .. text:sub(1, 120))
    push_msgs(env, { { 24, "g|c01_Flag|ClearHard_Unlocked,DlcEpisode1_SaleNever" }, { 24, "g|RewardUnlocked_Flag|ClearNormal" } })
    live(env, 4)
    d = health(env).story_flags
    check(#h.writes == 0 and d.counts.applied == 0, "(12.20 flags) a profile flag told by an older build is not switched on here: writes " .. #h.writes)
    check(not log_has(env, "script error"), "(12.20 flags) no script error")
end
