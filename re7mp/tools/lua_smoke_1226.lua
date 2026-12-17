-- Checks of build 12.26 (release 0.12, alpha 6) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1226_file).
--   RE7MP_ONLY_1226=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- Everything here is AS THE FAKE GAME ANSWERS; none of it has been seen in the real game. What the build changed (from the 28 Nov debug file of a Nightmare / Daughters session):
--   1. the DLC chapters name the player "Pl3100_Chapter7_3" (Nightmare), "_7_1", "_7_2"; the old name test took only digits after "Chapter", so no player object was found there
--   2. the flags with GameOver / BadEnd in the name (c07_4_GameOverEvent) are no longer copied to the other player (it started the death cutscene in the game that was told)
--   3. the Daughters lighter and the Bedroom lantern are each player's own (not shared by the item sync)
--   4. EVENT ENDS AND FIGHT ENDS (message kind 31): the game's sendEventEnded / sendBattleEnded are told to the other player and made there at a quiet moment, in the same chapter,
--      never in a tape, never twice, never echoed back. Switch (remembered): event_end_sync.
local H = ...
local check, Obj, make_td, make_go, make_scene, vec = H.check, H.Obj, H.make_td, H.make_go, H.make_scene, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, log_has, bump_remote, push_msgs, messages_of_kind = H.run_frames, H.run_ui, H.log_has, H.bump_remote, H.push_msgs, H.messages_of_kind

local BOX_EVEND = "STORY ENDS: when the game marks a story event or a boss fight as over here, mark it over for the other player too (a quiet moment, the same chapter, never in a tape). Remembered##evend"

local function live(env, secs, step)
    step = step or 0.05
    for _ = 1, math.floor(secs / step + 0.5) do
        run_frames(env, step)
        bump_remote(env)
    end
end
local function health(env)
    live(env, 1.2)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    live(env, 0.6)
    return env.files["re7mp/debug.json"].health
end

-- =============================================================================================
-- 1. THE DLC PLAYER NAME
-- =============================================================================================
do
    local function name_world(name)
        local env = new_environment()
        build_world(env)
        env.player.m.get_Name = function() return name end
        load_script(env)
        host_role_files(env, "host", "tcp")
        live(env, 1.5)
        return env
    end
    for _, n in ipairs({ "Pl3100_Chapter7_3", "Pl3100_Chapter7_1", "Pl3100_Chapter7_2" }) do
        local e = name_world(n)
        check(log_has(e, "player object: " .. n .. " (1 found)"), "(12.26 name) a player object called " .. n .. " is found")
    end
    local e2 = name_world("Pl0000_EventOnly")
    check(not log_has(e2, "player object: Pl0000_EventOnly"), "(12.26 name) the cutscene-only body Pl0000_EventOnly is still not the player")
    local e3 = name_world("Pl3400")
    check(log_has(e3, "player object: Pl3400 (1 found)"), "(12.26 name) (control) Zoe's Pl3400 still works")
    local e4 = name_world("Pl0000_Chapter1")
    check(log_has(e4, "player object: Pl0000_Chapter1 (1 found)"), "(12.26 name) (control) Pl0000_Chapter1 still works")
end

-- =============================================================================================
-- 2. THE GAME-OVER FLAGS ARE NOT COPIED (and an ordinary Daughters flag still is)
-- =============================================================================================
do
    local h = { vals = { c07_4_GameOverEvent = true, c07_4_BadEndClear = true, c07_4_Main_OpenDoor = true }, writes = {},
        sets = { { name = "c07_4_Main_Flag", vars = { "c07_4_GameOverEvent", "c07_4_BadEndClear", "c07_4_Main_OpenDoor", "c07_4_Main_Other" } } } }
    local function setup(env)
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
        local hub = Obj.new("via.userdata.VariablesHub", { getUserVariablesCount = function() return #sets end, getUserVariables = function(_, i) return sets[i + 1] end })
        make_td("via.userdata.GlobalUserData", { methods = { get_VariablesHub = { static = true, params = {}, call = function() return hub end } } })
    end
    local env = new_environment()
    build_world(env)
    setup(env)
    load_script(env)
    host_role_files(env, "host", "tcp")
    live(env, 8)
    local told = table.concat(messages_of_kind(env, 24), " / ")
    check(told:find("OpenDoor", 1, true) ~= nil, "(12.26 flags) an ordinary flag of the Daughters set is still told: " .. told)
    check(not told:find("GameOver", 1, true) and not told:find("BadEnd", 1, true), "(12.26 flags) the game-over and bad-ending flags are not told: " .. told)
    -- and one that the other player has is not switched on here either
    push_msgs(env, { { 24, "g|c07_4_Main_Flag|GameOverEvent,Other" } })
    live(env, 3)
    check(h.vals.c07_4_Main_Other == true and h.vals.c07_4_GameOverEvent == true and #h.writes == 1 and h.writes[1] == "c07_4_Main_Other",
        "(12.26 flags) a told game-over flag is not switched on here, an ordinary one is: " .. table.concat(h.writes, ","))
end

-- =============================================================================================
-- 3. THE LIGHTER AND THE LANTERN ARE EACH PLAYER'S OWN
-- =============================================================================================
do
    local env = new_environment()
    build_world(env)
    env.files["re7mp/settings.json"] = {}
    env.item_categories = { Lantern_C = 1, Lighter_Z = 1, Magnum = 1, Herb = 3 }
    load_script(env)
    host_role_files(env, "host", "tcp")
    live(env, 2)
    local addr = 0x60000
    local function pickup(id, i)
        local go = make_go("wp1226_" .. id .. "_Item", vec(i, 0, 1))
        local item = env.make_item(id, 1)
        item.m.get_GameObject = function() return go end
        addr = addr + 0x100
        item.addr = addr
        return env.hooks["app.Inventory.addItem(4)"]({ 0, env.inventory, item, env.player, false, nil })
    end
    for i, id in ipairs({ "Lantern_C", "Lighter_Z" }) do
        pickup(id, i)
        live(env, 0.4)
    end
    check(#messages_of_kind(env, 3) == 0, "(12.26 light) picking up the lantern or the lighter sends nothing: " .. #messages_of_kind(env, 3))
    pickup("Magnum", 3)
    pickup("Herb", 4)
    live(env, 0.6)
    check(#messages_of_kind(env, 3) == 2, "(12.26 light) (control) a Magnum and a herb are still shared: " .. #messages_of_kind(env, 3))
    check(log_has(env, "you picked up Lantern_C"), "(12.26 light) the log says the lantern was left alone")
end

-- =============================================================================================
-- 4. EVENT ENDS AND FIGHT ENDS (kind 31)
-- =============================================================================================
-- a fake story manager: st.ended.e / st.ended.b are the lists, st.made lists the calls the SCRIPT made. When the script calls sendEventEnded the fake fires the hook, as the game does.
local function game_world(role, st, settings)
    local env = new_environment()
    build_world(env)
    st.ended, st.made, st.asked = { e = {}, b = {} }, {}, 0
    st.chapter = st.chapter or 6
    local sig = { params = { "System.UInt32" } }
    make_td("app.GameFlowFsmManager", { methods = { sendEventEnded = sig, sendBattleEnded = sig, isEventEnded = { params = { "System.UInt32" }, ret = "System.Boolean" },
        isBattleEnded = { params = { "System.UInt32" }, ret = "System.Boolean" } } })
    local fm
    local function send(kind, hook_key)
        return function(self, hash)
            st.ended[kind][hash] = true
            if st.in_script then st.made[#st.made + 1] = kind .. string.format(":%08x", hash) end
            if st.fire_hook ~= false then env.hooks[hook_key]({ 0, self, hash }) end
        end
    end
    fm = Obj.new("app.GameFlowFsmManager", {
        sendEventEnded = send("e", "app.GameFlowFsmManager.sendEventEnded"),
        sendBattleEnded = send("b", "app.GameFlowFsmManager.sendBattleEnded"),
        isEventEnded = function(_, h) st.asked = st.asked + 1 return st.ended.e[h] == true end,
        isBattleEnded = function(_, h) st.asked = st.asked + 1 return st.ended.b[h] == true end,
    })
    env.singletons["app.GameFlowFsmManager"] = fm
    st.gm = Obj.new("app.GameManager", {}, { _CurrentChapter = st.chapter, ["<IsSceneLoading>k__BackingField"] = false, RequestChapterJump = false, RequestPlayerChange = false })
    env.singletons["app.GameManager"] = st.gm
    if settings then env.files["re7mp/settings.json"] = settings end
    load_script(env)
    host_role_files(env, role, "tcp")
    live(env, 14) -- past the quiet time after a load
    -- from here on a call to the manager counts as made by the script only when the test says so (the game's own end is not)
    return env, fm
end
-- the game ends an event by itself (as in play): the hook fires, nothing is "made by the script"
local function game_ends(env, fm, kind, hash)
    local k = kind == "e" and "sendEventEnded" or "sendBattleEnded"
    fm.m[k](fm, hash)
end

for _, role in ipairs({ "host", "join" }) do
    -- ---- told: an end that happens here is sent once, with the chapter ----
    local st = { chapter = 6 }
    local env, fm = game_world(role, st)
    check(env.hooks["app.GameFlowFsmManager.sendEventEnded"] ~= nil and env.hooks["app.GameFlowFsmManager.sendBattleEnded"] ~= nil, "(12.26 ends/" .. role .. ") both story-manager calls are hooked")
    game_ends(env, fm, "e", 0xC04E1201)
    game_ends(env, fm, "b", 0x0A0B0C0D)
    live(env, 1.5)
    local m = messages_of_kind(env, 31)
    check(#m == 2 and m[1] == "e|c04e1201|6" and m[2] == "b|0a0b0c0d|6", "(12.26 ends/" .. role .. ") an event end and a fight end here are told, with the chapter: " .. table.concat(m, " "))
    game_ends(env, fm, "e", 0xC04E1201)
    live(env, 1)
    check(#messages_of_kind(env, 31) == 2, "(12.26 ends/" .. role .. ") the same end again a moment later is not told twice: " .. #messages_of_kind(env, 31))

    -- ---- heard: made here once, not echoed back, with the ends already here left alone ----
    local st2 = { chapter = 6 }
    local e2, fm2 = game_world(role, st2)
    local sent_before = #messages_of_kind(e2, 31)
    st2.in_script = true
    push_msgs(e2, { { 31, "e|c04e1201|6" }, { 31, "b|0a0b0c0d|6" } })
    live(e2, 3)
    st2.in_script = false
    check(st2.ended.e[0xC04E1201] == true and st2.ended.b[0x0A0B0C0D] == true and #st2.made == 2, "(12.26 ends/" .. role .. ") a told event end and fight end are made here, once each: " .. table.concat(st2.made, " "))
    check(#messages_of_kind(e2, 31) == sent_before, "(12.26 ends/" .. role .. ") ...and not told back (the echo guard): " .. sent_before .. " -> " .. #messages_of_kind(e2, 31))
    push_msgs(e2, { { 31, "e|c04e1201|6" } })
    st2.in_script = true
    live(e2, 3)
    st2.in_script = false
    check(#st2.made == 2, "(12.26 ends/" .. role .. ") an end that is already over here is not made again: " .. #st2.made)
    local d = health(e2).event_ends
    check(d and d.on == true and d.counts.applied == 2 and d.counts.heard == 3 and d.counts.already == 1 and d.counts.echoes == 2 and d.counts.errors == 0,
        "(12.26 ends/" .. role .. ") the debug file: heard 3, made 2, already 1, echoes 2, no errors: " .. tostring(d and d.counts.heard) .. " " .. tostring(d and d.counts.applied) .. " "
        .. tostring(d and d.counts.already) .. " " .. tostring(d and d.counts.echoes) .. " " .. tostring(d and d.counts.errors))

    -- ---- another chapter waits (it is not made, not thrown away, and made when I arrive) ----
    local st3 = { chapter = 6 }
    local e3, fm3 = game_world(role, st3)
    st3.in_script = true
    push_msgs(e3, { { 31, "e|00000042|13" } })
    live(e3, 3)
    check(#st3.made == 0, "(12.26 ends/" .. role .. ") an end from another chapter is not made here")
    st3.gm.f._CurrentChapter = 13
    live(e3, 3)
    st3.in_script = false
    check(#st3.made == 1 and st3.ended.e[0x42] == true, "(12.26 ends/" .. role .. ") ...it is made when this game reaches that chapter: " .. #st3.made)

    -- ---- (12.27) the game ends the same event here by itself while the other player's end is still waiting: nothing is left to make ----
    local st3b = { chapter = 6 }
    local e3b, fm3b = game_world(role, st3b)
    push_msgs(e3b, { { 31, "e|00000077|13" } })
    live(e3b, 2)
    check(health(e3b).event_ends.waiting[1] == "e:00000077", "(12.27 ends/" .. role .. ") an end from another chapter waits in the list")
    game_ends(e3b, fm3b, "e", 0x77) -- the game ends it here itself (the other chapter came first in this game)
    live(e3b, 1)
    check(#health(e3b).event_ends.waiting == 0, "(12.27 ends/" .. role .. ") ...and leaves the list when the game ends the same event here itself")
    st3b.in_script = true
    st3b.gm.f._CurrentChapter = 13
    live(e3b, 3)
    st3b.in_script = false
    check(#st3b.made == 0, "(12.27 ends/" .. role .. ") ...so nothing is made when this game reaches that chapter: " .. #st3b.made)

    -- ---- never in a tape chapter ----
    local st4 = { chapter = 10 }
    local e4, fm4 = game_world(role, st4)
    st4.in_script = true
    push_msgs(e4, { { 31, "e|00000043|10" } })
    live(e4, 3)
    st4.in_script = false
    check(#st4.made == 0 and next(st4.ended.e) == nil, "(12.26 ends/" .. role .. ") in a tape chapter (10) a told end is not made")
    check(health(e4).event_ends.counts.tape_chapter == 1, "(12.26 ends/" .. role .. ") ...and the debug file counts it")

    -- ---- the quiet moment: a loading game makes nothing, and nothing is told ----
    local st5 = { chapter = 6 }
    local e5, fm5 = game_world(role, st5)
    st5.gm.f["<IsSceneLoading>k__BackingField"] = true
    st5.in_script = true
    push_msgs(e5, { { 31, "e|00000044|6" } })
    live(e5, 3)
    check(#st5.made == 0, "(12.26 ends/" .. role .. ") while the game loads, a told end is held: " .. #st5.made)
    st5.in_script = false
    game_ends(e5, fm5, "b", 0x00000099) -- (an end during the load is the load restoring things, not play)
    st5.in_script = true
    live(e5, 1)
    check(#messages_of_kind(e5, 31) == 0, "(12.26 ends/" .. role .. ") ...and an end that happens during a load is not told: " .. #messages_of_kind(e5, 31))
    st5.gm.f["<IsSceneLoading>k__BackingField"] = false
    live(e5, 16)
    st5.in_script = false
    check(#st5.made == 1 and st5.ended.e[0x44] == true, "(12.26 ends/" .. role .. ") ...and it is made once the load is over and quiet: " .. #st5.made)
end

-- ---- the switch: off = nothing told, nothing made; remembered; the panel has the box ----
do
    local st = { chapter = 6 }
    local env, fm = game_world("host", st, { event_end_sync = false })
    game_ends(env, fm, "e", 0x01010101)
    st.in_script = true
    push_msgs(env, { { 31, "e|02020202|6" } })
    live(env, 3)
    st.in_script = false
    check(#messages_of_kind(env, 31) == 0 and #st.made == 0, "(12.26 switch) with the remembered switch off nothing is told and nothing is made")
    check(health(env).event_ends.on == false, "(12.26 switch) the debug file says it is off")
    -- the panel's box turns it on (settings said off) and the choice is saved
    env.check_override[BOX_EVEND] = true
    run_ui(env)
    run_ui(env)
    check(health(env).event_ends.on == true, "(12.26 switch) the STORY ENDS box in the panel switches it on")
    st.in_script = true
    push_msgs(env, { { 31, "e|03030303|6" } })
    live(env, 3)
    st.in_script = false
    check(st.ended.e[0x03030303] == true, "(12.26 switch) ...and a told end is made again")
    check((env.files["re7mp/settings.json"] or {}).event_end_sync == true, "(12.26 switch) ...and the choice is saved: " .. tostring((env.files["re7mp/settings.json"] or {}).event_end_sync))
    -- a broken message and an unreadable one change nothing
    local st2 = { chapter = 6 }
    local e2 = game_world("host", st2)
    st2.in_script = true
    push_msgs(e2, { { 31, "garbage" }, { 31, "x|1|2" }, { 31, "e|zz|6" } })
    live(e2, 3)
    st2.in_script = false
    check(#st2.made == 0 and health(e2).event_ends.counts.bad_message == 3, "(12.26 switch) three broken messages change nothing and are counted: " .. tostring(health(e2).event_ends.counts.bad_message))
    check(not log_has(e2, "script error"), "(12.26 switch) no script error")
end

-- ---- a crash marker from the last session switches the copy off (read from the script text, as the 12.9 file does for its markers) ----
do
    local fh = io.open("lua/re7mp.lua", "rb")
    local text = fh and fh:read("a") or ""
    if fh then fh:close() end
    check(text:find('d.stage == "evend"', 1, true) and text:find("tracer.evend_suspect = true", 1, true), "(12.26 crash) the \"evend\" crash marker is read at the next start and switches the copy off")
    check(text:find('pcall(tracer.crumb, "evend"', 1, true) and text:find('pcall(tracer.crumb, "clean", "event end made")', 1, true), "(12.26 crash) the call that changes the story is wrapped by a marker and cleared")
    local st = { chapter = 6 }
    local env2 = game_world("host", st)
    check(health(env2).event_ends.crash_marker == nil, "(12.26 crash) with no marker the copy is on")
end

-- the labels the exe reads are unchanged
do
    local fh = io.open("lua/re7mp.lua", "rb")
    local head = fh and fh:read(16384) or ""
    if fh then fh:close() end
    check(head:find('BUILD = "12.67"', 1, true) and head:find('ALPHA = "107"', 1, true) and head:find('RELEASE = "0.12"', 1, true), "(12.26) release 0.12, alpha 6, build 12.26")
end
