-- Checks of build 12.33 (release 0.12, alpha 9) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1233_file).
--   RE7MP_ONLY_1233=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- AS THE FAKE GAME ANSWERS; none of it has been seen in the real game. The player anchor (CFG.anchor): the other mod's "VrDummyPlayer", an invisible stand-in body made from
-- app.vr.VrManager.DummyPlayerPrefab. The owner (2 Dec): "start work on the player anchor from molded together so the cutscenes look better and we can have a stand in model for animations".
--   1. it is made once the other player is here and the game is quiet (set_Standby, get_Ready, instantiate(via.vec3)), kept undrawn (DrawSelf false), and listed in the debug file;
--   2. the scripted one-offs (sheet metal, fridge ...) are shared without the "Scripted one-offs" box: a press told by the other player points the object's player part (a
--      GameEventAction with isTargetPlayer) at the stand-in, presses the object, and gives the part back when the stand-in's event ends;
--   3. a scripted one whose player part cannot be found is not pressed (nobody is walked unasked); with no stand-in ready it waits instead.
-- (The animation copy onto the friend's body needs the real body and joints: not tested here.)
local H = ...
local check, Obj, make_go, vec = H.check, H.Obj, H.make_go, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, bump_remote, push_msgs, log_has = H.run_frames, H.run_ui, H.bump_remote, H.push_msgs, H.log_has

local function live(env, secs, step)
    step = step or 0.05
    for _ = 1, math.floor(secs / step + 0.5) do run_frames(env, step, step) bump_remote(env) end
end
local function health(env)
    live(env, 1.2)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    live(env, 0.6)
    return env.files["re7mp/debug.json"].health
end
local function has_text(list, needle)
    for _, t in ipairs(list or {}) do if tostring(t):find(needle, 1, true) then return true end end
    return false
end

-- the buttons (copied from lua_smoke_1229.lua): an app.InteractSendFsm each; sp.part = true gives the object a child with a player part (GameEventAction, isTargetPlayer)
local function setup_world(specs, with_vr)
    return function(env)
        env.buttons, env.btn_list, env.parts = {}, {}, {}
        for i, sp in ipairs(specs) do
            local b = { presses = 0 }
            local comps = {}
            local go = make_go(sp.name, vec(sp.x, 0.4, sp.z), comps)
            local c = Obj.new("app.InteractSendFsm", { get_GameObject = function() return go end,
                successInteract = function() b.presses = b.presses + 1 b.c.f.InteractSuccessCount = b.c.f.InteractSuccessCount + 1 end }, { InteractSuccessCount = 0 })
            b.c = c
            comps[1] = c
            env.buttons[i], env.btn_list[i] = b, c
            if sp.part then
                local gea = Obj.new("app.GameEventAction", { get_isTargetPlayer = function() return true end }, { SetTargetObj = false, TargetObjTemp = false })
                local pgo = make_go("InteractEventAction_Open_PL", vec(sp.x, 0.4, sp.z), { gea })
                go:call("get_Transform").m.get_Child = function() return pgo:call("get_Transform") end
                env.parts[i] = gea
            end
        end
        local orig = env.scene.m["findComponents(System.Type)"]
        env.scene.m["findComponents(System.Type)"] = function(self, t)
            if t == "app.InteractSendFsm" then return { get_elements = function() return env.btn_list end } end
            return orig(self, t)
        end
        if with_vr then
            -- the VR dummy prefab: set_Standby, get_Ready, instantiate(via.vec3) -> "VrDummyPlayer" with an event component; it starts undrawn
            local rec = { standby = nil, instances = 0, drawn = false, update_self = nil, eac_active = false }
            local eac = Obj.new("app.EventActionController", { get_isActive = function() return rec.eac_active end })
            local ago = make_go("VrDummyPlayer", vec(0, 0, 0), { eac })
            ago.m.set_UpdateSelf = function(_, v) rec.update_self = v end
            ago.m.get_DrawSelf = function() return rec.drawn end
            ago.m.set_DrawSelf = function(_, v) rec.drawn = v end
            local prefab = Obj.new("via.Prefab", {
                set_Standby = function(_, v) rec.standby = v end,
                get_Ready = function() return true end,
                ["instantiate(via.vec3)"] = function() rec.instances = rec.instances + 1 return ago end,
            })
            env.singletons["app.vr.VrManager"] = Obj.new("app.vr.VrManager", {}, { DummyPlayerPrefab = prefab })
            env.anchor_rec, env.anchor_go = rec, ago
        end
    end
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

local TOTAN, FRIDGE = "sm0003_Totan01A_Open", "sm0097_Refrigerator01A_HorrorEvent"
local TOTAN_KEY, FRIDGE_KEY = TOTAN .. "<@7.0,0.4,1.0", FRIDGE .. "<@3.0,0.4,1.0"
local SPECS = { { name = FRIDGE, x = 3, z = 1 }, { name = TOTAN, x = 7, z = 1, part = true } } -- the fridge has no player part, the sheet metal has one

-- =============================================================================================
-- 1 and 2. made, undrawn, and used for the sheet metal; a part given back afterwards
-- =============================================================================================
do
    local env = world("join", setup_world(SPECS, true))
    env.camera_pos = vec(6, 1.6, 0) -- my player is 1.4 m from the sheet metal
    live(env, 9)
    local rec = env.anchor_rec
    local d = health(env)
    local a = d.player_anchor
    check(a ~= nil and a.on == true and a.phase == "ready" and a.ready == true, "(12.33 anchor) the stand-in is made and ready: " .. tostring(a and a.phase) .. " / " .. tostring(a and a.why))
    check(rec.standby == true and rec.instances == 1, "(12.33 anchor) the prefab was asked to get ready and instantiated once: " .. tostring(rec.standby) .. " / " .. rec.instances)
    check(rec.drawn == false and rec.update_self == true, "(12.33 anchor) it is switched on for updating and left undrawn")
    check(a and a.event_component_found == true, "(12.33 anchor) its event component was found")
    check(has_text(d.button_sync.buttons_known, "Totan") and has_text(d.button_sync.buttons_known, "Refrigerator"),
        "(12.33 anchor) the scripted one-offs are tracked without ticking 'Scripted one-offs': " .. table.concat(d.button_sync.buttons_known or {}, " | "))

    -- the game turns the stand-in's body on during an interaction: hidden again within a quarter of a second
    rec.drawn = true
    live(env, 0.6)
    check(rec.drawn == false, "(12.33 anchor) a body switched on by an interaction is hidden again")

    -- the other player pressed the sheet metal
    push_msgs(env, { { 26, "p||1|" .. TOTAN_KEY } })
    live(env, 1.2)
    local gea = env.parts[2]
    check(env.buttons[2].presses == 1, "(12.33 press) the sheet metal is pressed here once: " .. env.buttons[2].presses)
    check(gea.f.SetTargetObj == env.anchor_go and gea.f.TargetObjTemp == env.anchor_go, "(12.33 press) its player part is pointed at the stand-in (SetTargetObj and TargetObjTemp)")
    -- the stand-in plays it, then it ends: the part is given back
    rec.eac_active = true
    live(env, 1.0)
    rec.eac_active = false
    live(env, 2.5)
    check(gea.f.SetTargetObj == nil and gea.f.TargetObjTemp == nil, "(12.33 press) when the stand-in's event is over, the player part is given back")
    local a2 = health(env).player_anchor
    check(a2.counts.events == 1 and a2.counts.parts_pointed == 1 and a2.counts.parts_given_back == 1 and a2.counts.events_finished == 1,
        "(12.33 press) the debug file counts one event, one part pointed, one given back, one finished: " .. tostring(a2.counts.events) .. "/" .. tostring(a2.counts.parts_pointed) .. "/"
        .. tostring(a2.counts.parts_given_back) .. "/" .. tostring(a2.counts.events_finished))
    check(has_text(health(env).button_sync.events, "played on the stand-in body"), "(12.33 press) the button sync's journal says it was played on the stand-in")
    check(not log_has(env, "script error"), "(12.33 anchor) no script error")

    -- 3. the fridge has no player part: not pressed (nobody is walked unasked)
    env.camera_pos = vec(3, 1.6, 0)
    push_msgs(env, { { 26, "p||1|" .. FRIDGE_KEY } })
    live(env, 2.0)
    local a3 = health(env).player_anchor
    check(env.buttons[1].presses == 0 and a3.counts.press_no_part >= 1, "(12.33 press) a scripted one with no player part found is not pressed, and says so: " .. env.buttons[1].presses .. " / " .. tostring(a3.counts.press_no_part))
end

-- =============================================================================================
-- 4. no stand-in (the game has no VR manager here): the scripted press waits and nobody is walked
-- =============================================================================================
do
    local env = world("join", setup_world(SPECS, false))
    env.camera_pos = vec(6, 1.6, 0)
    live(env, 5)
    push_msgs(env, { { 26, "p||1|" .. TOTAN_KEY } })
    live(env, 3)
    local d = health(env)
    check(env.buttons[2].presses == 0, "(12.33 no anchor) without a stand-in the sheet metal is not pressed (it would walk my player): " .. env.buttons[2].presses)
    check(d.player_anchor.ready == false and d.player_anchor.counts.press_waiting >= 1, "(12.33 no anchor) ...it waits for one: " .. tostring(d.player_anchor.why) .. " / waiting " .. tostring(d.player_anchor.counts.press_waiting))
    check(not log_has(env, "script error"), "(12.33 no anchor) no script error")
end

-- =============================================================================================
-- 5. switched off in the settings: nothing is made and the scripted ones are skipped as in 12.29
-- =============================================================================================
do
    local env = world("join", function(e) e.files["re7mp/settings.json"] = { player_anchor = false } setup_world(SPECS, true)(e) end)
    live(env, 8)
    local d = health(env)
    check(env.anchor_rec.instances == 0 and d.player_anchor.phase == "off", "(12.33 off) the box is off: nothing was made (" .. env.anchor_rec.instances .. ", " .. tostring(d.player_anchor.phase) .. ")")
    check(not has_text(d.button_sync.buttons_known, "Totan"), "(12.33 off) ...and the sheet metal is skipped as before")
end
