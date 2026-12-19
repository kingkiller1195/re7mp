-- Checks of build 12.18 (release 0.12, alpha 4) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1218_file).
--   RE7MP_ONLY_1218=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- What the build added (all of it AS THE FAKE GAME ANSWERS; nothing here has been seen in the real game):
--   1. DRAWERS AND LOCKERS (kind 27 "d"): a drawer opened or shut here is told; the other player's change is set with SetSwitch once my player is within 20 m and the drawer has been seen
--      for 3 s; a locker left resting in ...PauseStart is thrown again.
--   2. SWITCHES ("s") the same, no distance rule.
--   3. BOXES ("b") and BREAKABLES ("k"): a smash is told, the other copy is hidden (DrawSelf off, colliders off, setAlreadyBreak, never setBreak); contents only when ticked.
--   4. LOCKS AND CHAINS (through the button sync, kind 26): the lock's success state is set (never successInteract); a stalled lock / an uncut chain is finished by hand.
--   Not run here: the real game's drawers, lockers, crates and locks.
local H = ...
local check, Obj, make_td, make_go, make_scene, vec = H.check, H.Obj, H.make_td, H.make_go, H.make_scene, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, ui_has, texts_have, log_has, calls_have = H.run_frames, H.run_ui, H.ui_has, H.texts_have, H.log_has, H.calls_have
local messages_of_kind, push_msgs, bump_remote = H.messages_of_kind, H.push_msgs, H.bump_remote

local BOX_LOOT = "Box contents: a smashed box's item is also made for the other player (off: only the one who smashed it has the contents)##boxcontents"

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
local function guid(n)
    return Obj.new("via.GUID", {}, { mData1 = 0x2000 + n, mData2 = 1, mData3 = 2, mData4_0 = 3, mData4_1 = 4, mData4_2 = 5, mData4_3 = 6, mData4_4 = 7, mData4_5 = 8, mData4_6 = 9, mData4_7 = n })
end
local function gid(n) return string.format("%08x-%04x-%04x-%s", 0x2000 + n, 1, 2, string.format("030405060708%02x%02x", 9, n & 0xFF)) end

-- a world of props. spec lists: drawers { n, x, z, open, fsm_state }, switches { n, x, z, on }, boxes { n, x, z, broken }, breaks { name, x, z, broken, noguid }, locks { name, x, z, count, chain, stall }
local function prop_setup(spec)
    return function(env)
        local types = H.get_types()
        for _, tn in ipairs({ "app.InteractDrawer", "app.InteractSwitch", "app.ItemDropDestruct", "app.Havok.RigidBodyDestruct" }) do types[tn] = types[tn] or make_td(tn) end
        env.drawers, env.switches, env.boxes, env.breaks, env.locks = {}, {}, {}, {}, {}
        local lists = { ["app.InteractDrawer"] = {}, ["app.InteractSwitch"] = {}, ["app.ItemDropDestruct"] = {}, ["app.Havok.RigidBodyDestruct"] = {}, ["app.InteractSendFsm"] = {}, ["app.InteractLongPressSendFSM"] = {} }
        env.set_calls_log = {}
        local function log(s) env.set_calls_log[#env.set_calls_log + 1] = s end
        local function drawable(go, name)
            go.draw = true
            go.m.get_DrawSelf = function() return go.draw end
            go.m.set_DrawSelf = function(_, v) go.draw = v log(name .. " DrawSelf " .. tostring(v)) end
        end
        for _, sp in ipairs(spec.drawers or {}) do
            local d = { n = sp.n, sets = {} }
            local comps = {}
            local go = make_go("sm0128_Cabinet_" .. sp.n .. "/InteractDrawer", vec(sp.x, 0.4, sp.z), comps)
            local c = Obj.new("app.InteractDrawer", { get_GameObject = function() return go end,
                ["SetSwitch(System.Boolean)"] = function(_, v) d.sets[#d.sets + 1] = v d.c.f.NowDrawerOpen = v end },
                { NowDrawerOpen = sp.open == true, SaveGUID = guid(sp.n) })
            d.c = c
            comps[1] = c
            if sp.fsm_state then -- a locker: the parent object has a state machine
                local pcomps = {}
                local pgo = make_go("sm1344_Locker03A_LvD_Clone" .. sp.n, vec(sp.x, 0.4, sp.z), pcomps)
                d.fsm = Obj.new("via.fsm.Fsm", { ["getCurrentState(System.UInt32)"] = function() return d.fsm.f.state end }, { state = sp.fsm_state })
                pcomps[1] = d.fsm
                go.xf.m.get_Parent = function() return pgo.xf end
            end
            env.drawers[sp.n] = d
            lists["app.InteractDrawer"][#lists["app.InteractDrawer"] + 1] = c
        end
        for _, sp in ipairs(spec.switches or {}) do
            local d = { n = sp.n, sets = {} }
            local comps = {}
            local go = make_go(sp.name or ("sm0900_Switch_" .. sp.n), vec(sp.x, 0.4, sp.z), comps)
            d.presses = 0
            d.c = Obj.new("app.InteractSwitch", { get_GameObject = function() return go end,
                successInteract = function() d.presses = d.presses + 1 d.c.f.NowSwitchOn = true end,
                ["SetSwitch(System.Boolean)"] = function(_, v) d.sets[#d.sets + 1] = v d.c.f.NowSwitchOn = v end },
                { NowSwitchOn = sp.on == true, SaveGUID = guid(100 + sp.n) })
            comps[1] = d.c
            env.switches[sp.n] = d
            lists["app.InteractSwitch"][#lists["app.InteractSwitch"] + 1] = d.c
        end
        for _, sp in ipairs(spec.boxes or {}) do
            local b = { n = sp.n, calls = {} }
            local comps = {}
            local name = "sm9133_BreakableVLongBox01A_RigidBodyDestruction"
            local go = make_go(name, vec(sp.x, 0.4, sp.z), comps)
            drawable(go, name .. sp.n)
            b.go = go
            b.colliders = Obj.new("via.physics.Colliders", { ["set_Enabled"] = function(_, v) b.colliders.f.on = v log("colliders " .. tostring(v)) end }, { on = true })
            b.rbset = Obj.new("via.dynamics.RigidBodySet", { ["set_Enabled"] = function(_, v) b.rbset.f.on = v log("rigidbodyset " .. tostring(v)) end }, { on = true })
            b.rb = Obj.new("app.Havok.RigidBodyDestruct", { setAlreadyBreak = function() b.calls[#b.calls + 1] = "setAlreadyBreak" end,
                setBreak = function() b.calls[#b.calls + 1] = "setBreak" error("setBreak must never be called") end,
                get_GameObject = function() return go end }, { SaveGUID = guid(200 + sp.n) })
            b.c = Obj.new("app.ItemDropDestruct", { get_GameObject = function() return go end,
                setItem = function()
                    b.calls[#b.calls + 1] = "setItem"
                    local itcomps = {}
                    local ig = make_go("Herb_drop", vec(0, 0, 0), itcomps)
                    drawable(ig, "Herb_drop")
                    ig.xf.m.set_Parent = function(_, p) b.calls[#b.calls + 1] = "item set_Parent " .. tostring(p) end
                    b.item = ig
                    b.c.f.DropItem = ig
                end },
                { IsBreaked = sp.broken == true, SaveGUID = guid(300 + sp.n), RigidBodyCompo = b.rb, IsDropItem = false })
            comps[1], comps[2], comps[3], comps[4] = b.c, b.rb, b.colliders, b.rbset
            env.boxes[sp.n] = b
            lists["app.ItemDropDestruct"][#lists["app.ItemDropDestruct"] + 1] = b.c
            if sp.twin ~= false then
                -- the box with an item also has a RigidBodyDestruct on the same object: it is the box, not a breakable of its own
                lists["app.Havok.RigidBodyDestruct"][#lists["app.Havok.RigidBodyDestruct"] + 1] = b.rb
                b.rb.m.get_IsBreak = function() return b.c.f.IsBreaked end
                b.rb.f["<IsBreak>k__BackingField"] = false
            end
        end
        for _, sp in ipairs(spec.breaks or {}) do
            local b = { calls = {} }
            local comps = {}
            local go = make_go(sp.name, vec(sp.x, 0.4, sp.z), comps)
            drawable(go, sp.name)
            b.go = go
            b.colliders = Obj.new("via.physics.Colliders", { ["set_Enabled"] = function(_, v) b.colliders.f.on = v end }, { on = true })
            local f = { IsSkipSave = false }
            if not sp.noguid then f.SaveGUID = guid(400 + #env.breaks + 1) end
            b.c = Obj.new("app.Havok.RigidBodyDestruct", { get_GameObject = function() return go end,
                get_IsBreak = function() return b.broken == true end,
                setAlreadyBreak = function() b.calls[#b.calls + 1] = "setAlreadyBreak" b.broken = true end }, f)
            b.broken = sp.broken == true
            if sp.noguid then b.c.f.SaveGUID = Obj.new("via.GUID", {}, { mData1 = 0, mData2 = 0, mData3 = 0, mData4_0 = 0, mData4_1 = 0, mData4_2 = 0, mData4_3 = 0, mData4_4 = 0, mData4_5 = 0, mData4_6 = 0, mData4_7 = 0 }) end
            comps[1], comps[2] = b.c, b.colliders
            env.breaks[#env.breaks + 1] = b
            lists["app.Havok.RigidBodyDestruct"][#lists["app.Havok.RigidBodyDestruct"] + 1] = b.c
        end
        for _, sp in ipairs(spec.locks or {}) do
            -- a lock (or a chain): an InteractSendFsm that counts a success, an ItemSelectReaction with a machine, and (a lock) a sibling InteractDrawer object that is not drawn while locked
            local L = { name = sp.name, presses = 0, states = {} }
            local root_comps = {}
            local root = make_go(sp.chain and "sm0250_ChainLocker01A_DrawerChainLock" or "sm1415_Table09A_Drawer", vec(sp.x, 0.4, sp.z), root_comps)
            drawable(root, "root")
            local comps = {}
            local go = make_go(sp.name, vec(sp.x, 0.4, sp.z), comps)
            drawable(go, sp.name)
            go.xf.m.get_Parent = function() return root.xf end
            local rxf = root.xf
            if not sp.chain then
                local dgo = make_go("InteractDrawer", vec(sp.x, 0.4, sp.z), {})
                drawable(dgo, "InteractDrawer")
                dgo.draw = false
                L.drawer_go = dgo
                rxf.m.get_Child = function() return dgo.xf end
                dgo.xf.m.get_Next = function() return nil end
            end
            L.root, L.go = root, go
            L.fsm = Obj.new("via.fsm.Fsm", {
                ["getCurrentState(System.UInt32)"] = function() return L.fsm.f.state end,
                ["hasState(System.String)"] = function() return true end,
                ["setCurrentState(System.String)"] = function(_, s)
                    L.states[#L.states + 1] = s
                    L.fsm.f.state = sp.stall and "Gimmick_Open_PauseStart" or s
                    if not sp.stall and not sp.chain and L.drawer_go then L.drawer_go.draw = true end
                    if not sp.stall and sp.chain then go.draw = false end
                end }, { state = "StateCheck_Close" })
            local fsm_go = make_go("FsmObj", vec(sp.x, 0.4, sp.z), { L.fsm })
            local rset = Obj.new("via.ReactionEntry", {}, { ItemID = "CylinderKey", StateName = "SelectSuccess", Result = 0 })
            local react = Obj.new("app.ItemSelectReaction", { get_GameObject = function() return go end,
                get_Count = nil }, { FsmObj = fsm_go, ReactionSettings = { call = nil } })
            react.f.ReactionSettings = Obj.new("System.List", { get_Count = function() return 1 end, get_Item = function() return rset end }, {})
            comps[1] = react
            local c = Obj.new("app.InteractSendFsm", { get_GameObject = function() return go end,
                successInteract = function() L.presses = L.presses + 1 error("successInteract on a lock must never be called") end }, { InteractSuccessCount = sp.count or 0 })
            L.c = c
            comps[2] = c
            env.locks[#env.locks + 1] = L
            lists["app.InteractSendFsm"][#lists["app.InteractSendFsm"] + 1] = c
        end
        local orig = env.scene.m["findComponents(System.Type)"]
        env.scene.m["findComponents(System.Type)"] = function(self, t)
            if lists[t] then return { get_elements = function() return lists[t] end } end
            return orig(self, t)
        end
        env.prop_lists = lists
    end
end
local function world(role, spec, near)
    local env = new_environment()
    build_world(env)
    prop_setup(spec)(env)
    load_script(env)
    host_role_files(env, role, "tcp")
    env.camera_pos = near or vec(0, 1.6, 0)
    live(env, 6) -- (each type of prop is looked for in turn, one a second: a round takes 4 s)
    return env
end
local function has_log(env, text)
    for _, s in ipairs(env.set_calls_log) do if s:find(text, 1, true) then return true end end
    return false
end
local function count_log(env, text)
    local n = 0
    for _, s in ipairs(env.set_calls_log) do if s:find(text, 1, true) then n = n + 1 end end
    return n
end

-- =============================================================================================
-- 1. drawers and lockers
-- =============================================================================================
do
    local env = world("host", { drawers = { { n = 1, x = 3, z = 1 } } })
    local d = health(env).world_sync
    check(d and d.known_by_kind.drawers == 1, "(12.18 drawer) the drawer is known: " .. tostring(d and d.known_by_kind.drawers))
    check(#messages_of_kind(env, 27) == 0, "(12.18 drawer) nothing is told before a change: " .. #messages_of_kind(env, 27))
    env.drawers[1].c.f.NowDrawerOpen = true
    live(env, 1.5)
    local m = messages_of_kind(env, 27)
    check(#m == 1 and m[1] == "d|" .. gid(1) .. "|1|", "(12.18 drawer) my opening is told once, with the drawer's SaveGUID: " .. #m .. " " .. tostring(m[1]))
    live(env, 3)
    check(#messages_of_kind(env, 27) == 1, "(12.18 drawer) ...and not told again while it stays open: " .. #messages_of_kind(env, 27))
    env.drawers[1].c.f.NowDrawerOpen = false
    live(env, 1.5)
    m = messages_of_kind(env, 27)
    check(#m == 2 and m[2] == "d|" .. gid(1) .. "|0|", "(12.18 drawer) my shutting is told: " .. #m .. " " .. tostring(m[2]))
    check(#env.drawers[1].sets == 0, "(12.18 drawer) my own change is never set again here")
    check(not log_has(env, "script error"), "(12.18 drawer) no script error")
end

for _, role in ipairs({ "join", "host" }) do
    local env = world(role, { drawers = { { n = 1, x = 3, z = 1 } } })
    push_msgs(env, { { 27, "d|" .. gid(1) .. "|1|" } })
    live(env, 3)
    check(#env.drawers[1].sets == 1 and env.drawers[1].sets[1] == true, "(12.18 drawer/" .. role .. ") the other player's opening is set once with SetSwitch(true): " .. #env.drawers[1].sets)
    live(env, 4)
    check(#messages_of_kind(env, 27) == 0 and #env.drawers[1].sets == 1, "(12.18 drawer/" .. role .. ") ...it is not told back, nor set again: " .. #messages_of_kind(env, 27))
    local d = health(env).world_sync
    check(d and d.counts.heard == 1 and d.counts.applied_drawer == 1 and d.counts.told == 0, "(12.18 drawer/" .. role .. ") the debug file: heard 1, set 1, told 0")
    check(not log_has(env, "script error"), "(12.18 drawer/" .. role .. ") no script error")
end

do -- a drawer that is far away waits; it is set once my player is near and it has been seen for a while
    local env = world("join", { drawers = { { n = 1, x = 60, z = 0 } } }, vec(0, 1.6, 0))
    push_msgs(env, { { 27, "d|" .. gid(1) .. "|1|" } })
    live(env, 3)
    local d = health(env).world_sync
    check(#env.drawers[1].sets == 0 and d.counts.too_far > 0, "(12.18 drawer) a drawer 60 m away is not set: " .. #env.drawers[1].sets)
    env.camera_pos = vec(50, 1.6, 0)
    live(env, 3)
    check(#env.drawers[1].sets == 1, "(12.18 drawer) ...it is set when my player comes within 20 m: " .. #env.drawers[1].sets)
end

do -- a change for a drawer that is not loaded here waits, and is set when its room loads
    local env = world("join", { drawers = {} })
    push_msgs(env, { { 27, "d|" .. gid(5) .. "|1|" } })
    live(env, 3)
    local d = health(env).world_sync
    check(d and #d.waiting == 1 and d.counts.not_loaded > 0, "(12.18 drawer) a drawer that is not here is remembered: " .. tostring(d and #d.waiting))
    -- the room loads: the drawer appears in the scene
    local lists = env.prop_lists
    local fresh = new_environment() -- (only to build the objects the same way)
    build_world(fresh)
    prop_setup({ drawers = { { n = 5, x = 2, z = 2 } } })(fresh)
    lists["app.InteractDrawer"][1] = fresh.prop_lists["app.InteractDrawer"][1]
    env.drawers[5] = fresh.drawers[5]
    live(env, 12)
    check(env.drawers[5] and #env.drawers[5].sets == 1, "(12.18 drawer) ...and set once the room is loaded: " .. tostring(env.drawers[5] and #env.drawers[5].sets))
end

do -- a locker left resting in PauseStart (flag open, door shut) is thrown again
    local env = world("join", { drawers = { { n = 1, x = 3, z = 1, fsm_state = "Gimmick_Open_PauseStart" } } })
    push_msgs(env, { { 27, "d|" .. gid(1) .. "|1|" } })
    live(env, 4)
    local sets = env.drawers[1].sets
    check(#sets >= 3 and sets[1] == true and sets[2] == false and sets[3] == true, "(12.18 locker) a locker resting in PauseStart is thrown again (false, then true): " .. #sets)
    check(#messages_of_kind(env, 27) == 0, "(12.18 locker) the throws are not told back: " .. #messages_of_kind(env, 27))
    live(env, 12)
    check(#env.drawers[1].sets <= 1 + 2 * 3, "(12.18 locker) it is thrown at most three times: " .. #env.drawers[1].sets)
    env.drawers[1].fsm.f.state = "Gimmick_Open_PauseEnd"
    local env2 = world("join", { drawers = { { n = 1, x = 3, z = 1, fsm_state = "Gimmick_Open_PauseEnd" } } })
    push_msgs(env2, { { 27, "d|" .. gid(1) .. "|1|" } })
    live(env2, 6)
    check(#env2.drawers[1].sets == 1, "(12.18 locker) a locker that rests in the open state is left alone: " .. #env2.drawers[1].sets)
end

-- =============================================================================================
-- 2. switches
-- =============================================================================================
do
    local env = world("host", { switches = { { n = 1, x = 40, z = 0 } } }) -- (far from my player: a switch has no distance rule)
    env.switches[1].c.f.NowSwitchOn = true
    live(env, 1.5)
    local m = messages_of_kind(env, 27)
    check(#m == 1 and m[1] == "s|" .. gid(101) .. "|1|", "(12.18 switch) a switch flipped here is told, however far it is: " .. #m .. " " .. tostring(m[1]))
    local env2 = world("join", { switches = { { n = 1, x = 40, z = 0 } } })
    push_msgs(env2, { { 27, "s|" .. gid(101) .. "|1|" } })
    live(env2, 3)
    check(#env2.switches[1].sets == 1 and env2.switches[1].sets[1] == true, "(12.18 switch) the other player's switch is set here: " .. #env2.switches[1].sets)
end

-- (12.48) the attic stairs button is PRESSED on the other game (successInteract), not set (SetSwitch); the button going back to off is not applied
do
    local env2 = world("join", { switches = { { n = 1, x = 40, z = 0, name = "sm307_StairsSwitchInteract" }, { n = 2, x = 41, z = 0 } } })
    push_msgs(env2, { { 27, "s|" .. gid(101) .. "|1|" } })
    live(env2, 3)
    check(env2.switches[1].presses == 1 and #env2.switches[1].sets == 0, "(12.48 stairs) the other player's stairs button is pressed here, not set: presses " .. env2.switches[1].presses .. ", sets " .. #env2.switches[1].sets)
    push_msgs(env2, { { 27, "s|" .. gid(101) .. "|0|" } })
    live(env2, 3)
    check(env2.switches[1].presses == 1 and #env2.switches[1].sets == 0, "(12.48 stairs) the button going back to off is not applied: presses " .. env2.switches[1].presses .. ", sets " .. #env2.switches[1].sets)
    push_msgs(env2, { { 27, "s|" .. gid(102) .. "|1|" } })
    live(env2, 3)
    check(#env2.switches[2].sets == 1 and env2.switches[2].presses == 0, "(12.48 stairs) any other switch is still set the old way: sets " .. #env2.switches[2].sets .. ", presses " .. env2.switches[2].presses)
end

-- =============================================================================================
-- 3. boxes and breakables
-- =============================================================================================
do
    local env = world("host", { boxes = { { n = 1, x = 3, z = 1 }, { n = 2, x = 4, z = 1, broken = true } } })
    local d = health(env).world_sync
    check(d and d.known_by_kind.boxes == 2 and d.known_by_kind.breakables == 0, "(12.18 box) two boxes known; the breaker of a box with an item is not a breakable of its own: "
        .. tostring(d and d.known_by_kind.boxes) .. "/" .. tostring(d and d.known_by_kind.breakables))
    check(#messages_of_kind(env, 27) == 0, "(12.18 box) a box already broken when first seen is not news: " .. #messages_of_kind(env, 27))
    env.boxes[1].c.f.IsBreaked = true
    live(env, 1.5)
    local m = messages_of_kind(env, 27)
    check(#m == 1 and m[1] == "b|" .. gid(301) .. "|1|", "(12.18 box) a box smashed here is told: " .. #m .. " " .. tostring(m[1]))
    env.boxes[1].c.f.IsBreaked = false
    live(env, 1.5)
    check(#messages_of_kind(env, 27) == 1, "(12.18 box) a box reading unbroken again (the room loading back) is not told: " .. #messages_of_kind(env, 27))
end

for _, role in ipairs({ "join", "host" }) do
    local env = world(role, { boxes = { { n = 1, x = 3, z = 1 } } })
    push_msgs(env, { { 27, "b|" .. gid(301) .. "|1|" } })
    live(env, 4)
    local b = env.boxes[1]
    check(b.go.draw == false and b.colliders.f.on == false and b.rbset.f.on == false, "(12.18 box/" .. role .. ") the box is hidden and its collision and physics are off")
    check(b.c.f.IsBreaked == true and #b.calls == 1 and b.calls[1] == "setAlreadyBreak", "(12.18 box/" .. role .. ") its flags are set with setAlreadyBreak, and setBreak is never called: " .. table.concat(b.calls, ","))
    check(b.item == nil, "(12.18 box/" .. role .. ") no contents are made while the box is not ticked")
    live(env, 4)
    check(#messages_of_kind(env, 27) == 0, "(12.18 box/" .. role .. ") ...and it is not told back: " .. #messages_of_kind(env, 27))
    check(not log_has(env, "script error"), "(12.18 box/" .. role .. ") no script error")
end

do -- contents when ticked
    local env = world("join", { boxes = { { n = 1, x = 3, z = 1 } } })
    env.check_override[BOX_LOOT] = true
    run_ui(env)
    run_ui(env)
    push_msgs(env, { { 27, "b|" .. gid(301) .. "|1|" } })
    live(env, 4)
    local b = env.boxes[1]
    check(b.item ~= nil and b.calls[1] == "setItem", "(12.18 box) with the contents box ticked the box's own drop is made: " .. table.concat(b.calls, ","))
    local parted, placed = false, false
    for _, c in ipairs(b.calls) do if c:find("item set_Parent nil", 1, true) then parted = true end end
    for _, c in ipairs(H.get_calls()) do if c:find("Herb_drop.set_Position 3.00 0.50 1.00", 1, true) then placed = true end end
    check(parted and placed and b.item.draw == true, "(12.18 box) ...it is cut loose from the box and put where the box stood: " .. tostring(parted) .. " " .. tostring(placed))
end

do -- breakables without an item: by SaveGUID, or by name and place within 1.5 m
    local env = world("host", { breaks = { { name = "sm9366_IronShelf01C", x = 5, z = 0 }, { name = "sm9365_Stretcher01B_RigidBody", x = 6, z = 0, noguid = true } } })
    local d = health(env).world_sync
    check(d and d.known_by_kind.breakables == 2, "(12.18 breakable) both breakables are known, one by SaveGUID and one by name and place: " .. tostring(d and d.known_by_kind.breakables))
    env.breaks[2].broken = true
    live(env, 1.5)
    local m = messages_of_kind(env, 27)
    check(#m == 1 and m[1]:find("^k|sm9365_Stretcher01B_RigidBody@6.0,0.4,0.0|1|") ~= nil, "(12.18 breakable) a breakable without a SaveGUID is told by its name and place: " .. tostring(m[1]))
    local env2 = world("join", { breaks = { { name = "sm9365_Stretcher01B_RigidBody", x = 6.8, z = 0, noguid = true } } })
    push_msgs(env2, { { 27, "k|sm9365_Stretcher01B_RigidBody@6.0,0.4,0.0|1|" } })
    live(env2, 4)
    check(env2.breaks[1].go.draw == false and env2.breaks[1].calls[1] == "setAlreadyBreak", "(12.18 breakable) the same breakable 0.8 m off is found and hidden here: " .. tostring(env2.breaks[1].go.draw))
    local env3 = world("join", { breaks = { { name = "sm9365_Stretcher01B_RigidBody", x = 9.5, z = 0, noguid = true } } })
    push_msgs(env3, { { 27, "k|sm9365_Stretcher01B_RigidBody@6.0,0.4,0.0|1|" } })
    live(env3, 4)
    check(env3.breaks[1].go.draw == true, "(12.18 breakable) one 3.5 m off is not taken for it")
end

do -- the box box off: nothing is tracked, told or hidden
    local env = world("join", { boxes = { { n = 1, x = 3, z = 1 } } })
    env.check_override["Box sync: a crate or breakable one of you smashes is gone for the other too (hidden; they get no pieces)##boxsync"] = false
    run_ui(env)
    run_ui(env)
    push_msgs(env, { { 27, "b|" .. gid(301) .. "|1|" } })
    live(env, 4)
    check(env.boxes[1].go.draw == true, "(12.18 box) with the box sync off the box stays")
end

do -- a malformed message is ignored
    local env = world("join", { drawers = { { n = 1, x = 3, z = 1 } } })
    push_msgs(env, { { 27, "x|nonsense" }, { 27, "d||1|" } })
    live(env, 2)
    local d = health(env).world_sync
    check(d.counts.bad_message == 2 and #env.drawers[1].sets == 0, "(12.18) a malformed message is counted and ignored: " .. tostring(d.counts.bad_message))
end

-- =============================================================================================
-- 4. locks and chains (the button sync with CFG.prop.apply_lock)
-- =============================================================================================
local LOCK = "sm2234_KeyPickLock02A_KeyLockSet"
local LKEY = LOCK .. "<sm1415_Table09A_Drawer@2.0,0.4,1.0"
do
    local env = world("host", { locks = { { name = LOCK, x = 2, z = 1 } } })
    local d = health(env).button_sync
    check(d and d.counts.tracked == 1, "(12.18 lock) a lock is known to the button sync now (it was skipped by name before): " .. tostring(d and d.counts.tracked))
    env.locks[1].c.f.InteractSuccessCount = 1
    live(env, 1.5)
    local m = messages_of_kind(env, 26)
    check(#m == 1 and m[1]:find("p||1|" .. LKEY, 1, true) == 1, "(12.18 lock) a lock picked here is told like a press: " .. #m .. " " .. tostring(m[1]))
end
for _, role in ipairs({ "join", "host" }) do
    local env = world(role, { locks = { { name = LOCK, x = 2, z = 1 } } })
    push_msgs(env, { { 26, "p||1|" .. LKEY } })
    live(env, 5)
    local L = env.locks[1]
    check(L.presses == 0, "(12.18 lock/" .. role .. ") successInteract is never called on a lock")
    check(#L.states == 1 and L.states[1] == "SelectSuccess", "(12.18 lock/" .. role .. ") the lock's own machine is set to its success state: " .. table.concat(L.states, ","))
    check(L.drawer_go.draw == true, "(12.18 lock/" .. role .. ") ...and the drawer under it is usable (the game's own change here)")
    live(env, 12)
    local d = health(env)
    check(d.world_sync.counts.lock_hand == 0, "(12.18 lock/" .. role .. ") a lock that opened itself is not touched by hand")
    check(not log_has(env, "script error"), "(12.18 lock/" .. role .. ") no script error")
end
do -- (12.20) a lock or chain far from my player is NOT set (the 27 Nov files: a chain changed in a room nobody was in); it is set once my player is within 12 m, while the press is fresh
    local env = world("join", { locks = { { name = LOCK, x = 2, z = 1 } } }, vec(60, 1.6, 0))
    push_msgs(env, { { 26, "p||1|" .. LKEY } })
    live(env, 5)
    local L = env.locks[1]
    check(#L.states == 0 and L.presses == 0, "(12.20 lock) a lock 60 m from my player is left alone: " .. #L.states)
    check(health(env).button_sync.counts.too_far > 0, "(12.20 lock) ...and the file counts it as too far")
    env.camera_pos = vec(0, 1.6, 0)
    live(env, 5)
    check(#L.states == 1 and L.states[1] == "SelectSuccess", "(12.20 lock) ...and it is set when my player comes within reach: " .. #L.states)
end
do -- a lock stalled in PauseStart is opened by hand after 8 s
    local env = world("join", { locks = { { name = LOCK, x = 2, z = 1, stall = true } } })
    push_msgs(env, { { 26, "p||1|" .. LKEY } })
    live(env, 5)
    check(env.locks[1].drawer_go.draw == false, "(12.18 lock) a lock still in PauseStart is given its time first")
    live(env, 14)
    check(env.locks[1].drawer_go.draw == true and env.locks[1].go.draw == false, "(12.18 lock) after 8 s in PauseStart the drawer is switched on and the lock off, by hand")
    check(health(env).world_sync.counts.lock_hand == 1, "(12.18 lock) counted once: " .. tostring(health(env).world_sync.counts.lock_hand))
end
do -- a chain: set to its success state; hidden by hand if it is not cut after 10 s
    local CH = "sm0316_CutChain01A_ChainCut"
    local CKEY = CH .. "<sm0250_ChainLocker01A_DrawerChainLock@2.0,0.4,1.0"
    local env = world("join", { locks = { { name = CH, x = 2, z = 1, chain = true } } })
    push_msgs(env, { { 26, "p||1|" .. CKEY } })
    live(env, 5)
    check(#env.locks[1].states == 1 and env.locks[1].go.draw == false, "(12.18 chain) the chain is set to its success state and cut by the game's own sequence: " .. #env.locks[1].states)
    local env2 = world("join", { locks = { { name = CH, x = 2, z = 1, chain = true, stall = true } } })
    push_msgs(env2, { { 26, "p||1|" .. CKEY } })
    live(env2, 5)
    check(env2.locks[1].go.draw == true, "(12.18 chain) a chain that has not been cut is given its time first")
    live(env2, 12)
    check(env2.locks[1].go.draw == false and health(env2).world_sync.counts.chain_hand == 1, "(12.18 chain) after 10 s the chain is hidden by hand")
    check(env2.locks[1].root.draw == true, "(12.29 cupboard) ...and the locker it hangs on is NOT hidden (the owner's 28 Nov note: \"the cupboard disappears\"; it was hidden with the chain until 12.28)")
end
do -- the cutters go through both syncs: the second leaves it alone
    local CH = "sm0316_CutChain01A_ChainCut"
    local CKEY = CH .. "<sm0250_ChainLocker01A_DrawerChainLock@2.0,0.4,1.0"
    local env = world("join", { locks = { { name = CH, x = 2, z = 1, chain = true, stall = true } } })
    push_msgs(env, { { 26, "p||1|" .. CKEY } })
    live(env, 3)
    check(#env.locks[1].states == 1, "(12.18 chain) set once by the button sync: " .. #env.locks[1].states)
    push_msgs(env, { { 25, "i|SelectSuccess||CutterItem|" .. CKEY } })
    live(env, 4)
    check(#env.locks[1].states == 1, "(12.18 chain) the item-use sync leaves a chain the button sync just set alone: " .. #env.locks[1].states)
end

-- =============================================================================================
-- 5. the panel and the file
-- =============================================================================================
do
    local env = world("host", { drawers = { { n = 1, x = 3, z = 1 } } })
    live(env, 1)
    run_ui(env)
    env.check_override["Drawer, locker and switch sync: a drawer, locker or switch one of you opens or shuts is opened or shut for the other too (once their player is within 20 m of the drawer)##worldsync"] = false
    run_ui(env)
    run_ui(env)
    env.drawers[1].c.f.NowDrawerOpen = true
    live(env, 2)
    check(#messages_of_kind(env, 27) == 0, "(12.18) with the drawer box off nothing is told: " .. #messages_of_kind(env, 27))
    local s = env.files["re7mp/settings.json"]
    check(s and s.world_sync == false and s.box_sync == true and s.box_contents == false, "(12.18) the choices are remembered in the settings file: " .. tostring(s and s.world_sync) .. " " .. tostring(s and s.box_sync) .. " " .. tostring(s and s.box_contents))
end
do -- a crash marker switches it off
    local env = new_environment()
    build_world(env)
    prop_setup({ drawers = { { n = 1, x = 3, z = 1 } } })(env)
    env.files["re7mp/lastcall.json"] = { stage = "world", call = "d sm0128", time = 1700000000, session = 1, clock = 1 }
    load_script(env)
    host_role_files(env, "join", "tcp")
    env.camera_pos = vec(0, 1.6, 0)
    live(env, 3)
    push_msgs(env, { { 27, "d|" .. gid(1) .. "|1|" } })
    live(env, 4)
    local d = health(env).world_sync
    check(#env.drawers[1].sets == 0 and d.crash_marker == true, "(12.18) after a crash inside it, nothing is set and the marker is shown: " .. tostring(d.crash_marker))
end
