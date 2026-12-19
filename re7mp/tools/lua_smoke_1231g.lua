-- Checks of the 30 Nov round (build 12.31, seventh note: RE7_Bugs.docx) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1231g_file).
--   RE7MP_ONLY_1231G=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file
-- All of it AS THE FAKE GAME ANSWERS; nothing here has been seen in the real game. What is checked:
--   1. MORGUE COOLERS (message kind 32), ported from Molded Together's poll_trays: a tray's OpenEnd / CloseEnd state told when it changes, the other game uses its own tray until it matches.
--   2. BATHTUB (kind 33), ported from their saved story timelines: a saved timeline played here is told, the other game jumps its copy to the last frame.
--   3. CHAIN after an item use: a chain that stands after the other player's cutters is hidden by hand, and the locker it hangs on never is.
--   4. STUCK guards (their v0.69): a player left in a scene's part for 120 s is freed; a player locked 15 s with nothing going on is unlocked; neither when something IS going on.
--   5. KEY-ITEM NOTICE: a VHS tape / the cutters / a statuette picked up is told as a notice; nothing is removed from the other world.
local H = ...
local check, Obj, make_go, make_td, vec = H.check, H.Obj, H.make_go, H.make_td, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, bump_remote, push_msgs, log_has, messages_of_kind = H.run_frames, H.run_ui, H.bump_remote, H.push_msgs, H.log_has, H.messages_of_kind
local make_scene = H.make_scene

local function live(env, secs)
    for _ = 1, math.floor(secs / 0.05 + 0.5) do run_frames(env, 0.05) if env.files["re7mp_in.json"] then bump_remote(env) end end
end
-- bigger steps for the long waits (120 s): the script reads os.clock; 0.4 s keeps the other player's packets fresh (they go stale after 2 s)
local function slow(env, secs)
    for _ = 1, math.floor(secs / 0.4 + 0.5) do run_frames(env, 0.4) bump_remote(env) end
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
-- findComponents answers for one type
local function scene_answers(env, typename, list)
    local orig = env.scene.m["findComponents(System.Type)"]
    env.scene.m["findComponents(System.Type)"] = function(self, t)
        if t == typename then return { get_elements = function() return list end } end
        return orig(self, t)
    end
end
local function child_of(go, par)
    go.xf.m.get_Parent = function() return par.xf end
end

-- =============================================================================================
-- 1. THE MORGUE COOLERS
-- =============================================================================================
local TRAY = "sm1750_MoldedTray01A_EnemyTray01"
local function tray_setup(spec)
    return function(env)
        local t = { cur = spec.cur or "CloseEnd", uses = 0 }
        local fsm = Obj.new("via.fsm.Fsm", { ["getCurrentState(System.UInt32)"] = function() return t.cur end })
        local host = make_go(TRAY, vec(1, 0, 2), { fsm })
        local btn = make_go("InteractTray", vec(1, 0, 2), {})
        child_of(btn, host)
        local isf = Obj.new("app.InteractSendFsm", {
            get_GameObject = function() return btn end,
            successInteract = function()
                t.uses = t.uses + 1
                if not spec.stuck then t.cur = (t.cur == "OpenEnd") and "CloseEnd" or "OpenEnd" end
            end,
        })
        env.tray, env.tray_host = t, host
        -- a door's button that is not a cooler: must be left alone
        local other_host = make_go("sm9001_SomeDoorPanel", vec(5, 0, 5), { Obj.new("via.fsm.Fsm", { ["getCurrentState(System.UInt32)"] = function() return "CloseEnd" end }) })
        local other_btn = make_go("InteractPanel", vec(5, 0, 5), {})
        child_of(other_btn, other_host)
        local other = Obj.new("app.InteractSendFsm", { get_GameObject = function() return other_btn end, successInteract = function() env.other_used = true end })
        scene_answers(env, "app.InteractSendFsm", { isf, other })
    end
end
local KEY = "sm1750_MoldedTray01A_EnemyTray01@1.0,0.0,2.0"
do
    local env = world("host", tray_setup({}))
    live(env, 14) -- past the settle seconds after the load: this is the baseline
    check(#messages_of_kind(env, 32) == 0, "(12.31g coolers) the first reading is a baseline: nothing told")
    env.tray.cur = "OpenEnd"
    live(env, 2)
    local m = messages_of_kind(env, 32)
    check(#m == 1 and m[1] == "t|OpenEnd||" .. KEY, "(12.31g coolers) a tray that opens is told by name and state: " .. #m .. " " .. tostring(m[1]))
    env.tray.cur = "OpenStart" -- an animation step in between is not news
    live(env, 2)
    check(#messages_of_kind(env, 32) == 1, "(12.31g coolers) a state that is not an end state is not told")
    env.tray.cur = "CloseEnd"
    live(env, 2)
    m = messages_of_kind(env, 32)
    check(#m == 2 and m[2] == "t|CloseEnd||" .. KEY, "(12.31g coolers) and when it shuts again: " .. tostring(m[2]))
    check(not env.other_used, "(12.31g coolers) a door panel next to it is not touched")
    local d = health(env).morgue_coolers
    check(d and d.on == true and d.counts.told == 2 and #d.seen == 1, "(12.31g coolers) the debug file counts 2 told and lists the one tray it knows: " .. tostring(d and d.counts.told))
    check(not log_has(env, "script error"), "(12.31g coolers) no script error")
end
do
    -- the other game's tray is used until it matches; the echo is not told back
    local env = world("join", tray_setup({ cur = "CloseEnd" }))
    live(env, 14)
    push_msgs(env, { { 32, "t|OpenEnd||" .. KEY } })
    live(env, 3)
    check(env.tray.uses == 1 and env.tray.cur == "OpenEnd", "(12.31g coolers) the other player's open tray is used once here and matches: " .. env.tray.uses .. " " .. env.tray.cur)
    live(env, 12)
    check(#messages_of_kind(env, 32) == 0, "(12.31g coolers) what the other player's word did here is not told back")
    check(health(env).morgue_coolers.counts.matched == 1, "(12.31g coolers) the debug file counts it as matched")
    -- told again with the state it already has: nothing
    push_msgs(env, { { 32, "t|OpenEnd||" .. KEY } })
    live(env, 3)
    check(env.tray.uses == 1, "(12.31g coolers) a tray already in that state is left alone")
    push_msgs(env, { { 32, "t|Banana||" .. KEY } })
    live(env, 1)
    check(env.tray.uses == 1 and health(env).morgue_coolers.counts.bad_message == 1, "(12.31g coolers) a state that is not an end state is refused")
end
do
    -- a tray that will not move: three tries, then left as it is
    local env = world("join", tray_setup({ cur = "CloseEnd", stuck = true }))
    live(env, 14)
    push_msgs(env, { { 32, "t|OpenEnd||" .. KEY } })
    live(env, 20)
    local d = health(env).morgue_coolers
    check(env.tray.uses == 3 and d.counts.gave_up == 1, "(12.31g coolers) a tray that does not move is tried 3 times and given up: " .. env.tray.uses .. " tries, gave up " .. tostring(d.counts.gave_up))
end
do
    -- a machine with no state yet (the morgue is far) waits; the switch turns it all off
    local env = world("join", tray_setup({ cur = "" }))
    live(env, 14)
    push_msgs(env, { { 32, "t|OpenEnd||" .. KEY } })
    live(env, 4)
    check(env.tray.uses == 0, "(12.31g coolers) a tray with no state (nobody near) is not used yet")
    env.tray.cur = "CloseEnd"
    live(env, 4)
    check(env.tray.uses == 1, "(12.31g coolers) ...and is used as soon as it has one: " .. env.tray.uses)
    local off = world("join", tray_setup({ cur = "CloseEnd" }), { tray_sync = false })
    live(off, 14)
    push_msgs(off, { { 32, "t|OpenEnd||" .. KEY } })
    live(off, 4)
    check(off.tray.uses == 0, "(12.31g coolers) tray_sync=false: nothing is used")
end

-- =============================================================================================
-- 2. THE BATHTUB (a saved story timeline)
-- =============================================================================================
local function guid(n)
    return Obj.new("System.Guid", {}, { mData1 = n, mData2 = 1, mData3 = 2, mData4_0 = 3, mData4_1 = 4, mData4_2 = 5, mData4_3 = 6, mData4_4 = 7, mData4_5 = 8, mData4_6 = 9, mData4_7 = 10 })
end
local function timeline_setup(spec)
    return function(env)
        local kick = {}
        local go = make_go(spec.name or "ShallowWater_bath", vec(0, 0, 0), {})
        local k = Obj.new("app.TimeLineKicker", { get_GameObject = function() return go end, setLastFrame = function() kick.last = (kick.last or 0) + 1 end },
            { IsSave = true, PlayStamp = spec.played == true, SaveGUID = guid(0xBA7) })
        local unsaved = Obj.new("app.TimeLineKicker", { get_GameObject = function() return make_go("SceneLight", vec(0, 0, 0), {}) end, setLastFrame = function() kick.wrong = true end },
            { IsSave = false, PlayStamp = false, SaveGUID = guid(0x111) })
        kick.k = k
        env.kick = kick
        if not spec.absent then scene_answers(env, "app.TimeLineKicker", { k, unsaved }) end
        env.late_kicker = function() scene_answers(env, "app.TimeLineKicker", { k, unsaved }) end
    end
end
local TL_ID = "00000ba7-0001-0002-030405060708090a"
do
    local env = world("host", timeline_setup({}))
    live(env, 14)
    check(#messages_of_kind(env, 33) == 0, "(12.31g bathtub) a timeline that has not played tells nothing")
    env.kick.k.f.PlayStamp = true -- the tub is drained here
    live(env, 12)
    local m = messages_of_kind(env, 33)
    check(#m == 1 and m[1] == "g|" .. TL_ID .. "||ShallowWater_bath", "(12.31g bathtub) a saved timeline that is played here is told by its id and name: " .. #m .. " " .. tostring(m[1]))
    local d = health(env).saved_timelines
    check(d and #d.list == 1 and d.list[1]:find("ShallowWater_bath", 1, true) and d.counts.played_here == 1, "(12.31g bathtub) the debug file lists the one saved timeline (not the scene light) and counts it: " .. tostring(d and d.list and d.list[1]))
    check(not env.kick.wrong, "(12.31g bathtub) a timeline the game does not save is never touched")
end
do
    local env = world("join", timeline_setup({}))
    live(env, 14)
    push_msgs(env, { { 33, "g|" .. TL_ID .. "||ShallowWater_bath" } })
    live(env, 4)
    check(env.kick.last == 1 and env.kick.k.f.PlayStamp == true, "(12.31g bathtub) the other player's drain jumps this game's timeline to its last frame once and marks it played: " .. tostring(env.kick.last))
    live(env, 12)
    check(#messages_of_kind(env, 33) == 0, "(12.31g bathtub) ...and it is not told back")
    push_msgs(env, { { 33, "g|" .. TL_ID .. "||ShallowWater_bath" } })
    live(env, 3)
    check(env.kick.last == 1, "(12.31g bathtub) told twice, set once (already played here)")
    -- a timeline that is not loaded here waits, and is set when it appears
    local late = world("join", timeline_setup({ absent = true }))
    live(late, 14)
    push_msgs(late, { { 33, "g|" .. TL_ID .. "||ShallowWater_bath" } })
    live(late, 4)
    check(late.kick.last == nil, "(12.31g bathtub) a timeline that is not in this scene yet is not touched")
    late.late_kicker()
    live(late, 14)
    check(late.kick.last == 1, "(12.31g bathtub) ...and is set when the room loads: " .. tostring(late.kick.last))
end
do -- (12.52, 4 Dec: "the bath tub didnt work since I couldnt interact with the puzzle piece") the piece's parts are switched on after the other player's drain. Until 12.52 this step threw
   -- (comp_of_type is a local of the world-sync block, a nil global here; the pcall hid it): the 12.49 file's saved_timelines.piece has no "components" at all.
    local function comp(tn, on)
        local c = Obj.new(tn, {}, {})
        c.on, c.log = on, {}
        c.m.get_Enabled = function() return c.on end
        c.m.set_Enabled = function(_, v) c.on = v c.log[#c.log + 1] = v end
        return c
    end
    local col, label, item = comp("via.physics.Colliders", false), comp("app.ObjectLabel", true), comp("app.Item", false)
    local tub_label = comp("app.ObjectLabel", true)
    local tl = timeline_setup({})
    local env = world("join", function(e)
        tl(e)
        local piece = make_go("sm9092_ShadowPiece02_DetailSearchItem", vec(1, 0, 1), { col, label, item })
        local tub = make_go("sm1705_DirtyBathTub01A_ExitWater", vec(1, 0, 1), { tub_label })
        e.scene.m["findGameObject(System.String)"] = function(_, n)
            if n == "sm9092_ShadowPiece02_DetailSearchItem" then return piece end
            if n == "sm1705_DirtyBathTub01A_ExitWater" then return tub end
            return nil
        end
    end)
    live(env, 14)
    push_msgs(env, { { 33, "g|" .. TL_ID .. "||ShallowWater_bath" } })
    live(env, 4)
    check(env.kick.last == 1, "(12.52 piece) set-up: the drain is set here")
    check(col.on == true and item.on == true, "(12.52 piece) the piece's collider and item parts that were off are switched on: collider " .. tostring(col.on) .. ", item " .. tostring(item.on))
    check(label.on == false and #label.log == 1, "(12.53 piece) ...and its ObjectLabel is switched OFF, as the game's own drain leaves it (the owner's probe): " .. tostring(label.on))
    check(tub_label.on == false, "(12.53 piece) ...and so is the tub's own ObjectLabel")
    local pc = health(env).saved_timelines.piece
    check(pc and pc.components and pc.components["via.physics.Colliders"] and pc.components["via.physics.Colliders"].switched_on == true, "(12.52 piece) ...and the debug file lists the parts (it had none in 12.49)")
    check(not log_has(env, "script error"), "(12.52 piece) no script error")
    local off = world("join", timeline_setup({}), { timeline_sync = false })
    live(off, 14)
    push_msgs(off, { { 33, "g|" .. TL_ID .. "||ShallowWater_bath" } })
    live(off, 4)
    check(off.kick.last == nil, "(12.31g bathtub) timeline_sync=false: nothing is set")
    check(not log_has(env, "script error"), "(12.31g bathtub) no script error")
end

-- =============================================================================================
-- 3. A CHAIN THAT STANDS AFTER THE OTHER PLAYER'S CUTTERS
-- =============================================================================================
local CHAIN_KEY = "sm0316_CutChain01A_ChainCut<sm0250_ChainLocker01A_DrawerChainLock@1.0,2.0,3.0"
local function chain_setup(spec)
    return function(env)
        make_td("app.ItemSelectReaction", { methods = { tryUseItem = {} } })
        local st = { cur = "Idle", sets = {}, draws = {} }
        local fsm = Obj.new("via.fsm.Fsm", {
            ["getCurrentState(System.UInt32)"] = function() return st.cur end,
            ["hasState(System.String)"] = function(_, s) return s == "SelectSuccessA" end,
            ["setCurrentState(System.String)"] = function(_, s) st.sets[#st.sets + 1] = s st.cur = s end,
        })
        local locker = make_go("sm0250_ChainLocker01A_DrawerChainLock", vec(0, 0, 0), {})
        local chain = make_go(spec.chain_name or "sm0316_CutChain01A_ChainCut", vec(1, 2, 3), {})
        child_of(chain, locker)
        local function draws(go, label)
            local shown = true
            go.m.get_DrawSelf = function() return shown end
            go.m.set_DrawSelf = function(_, v) shown = v st.draws[#st.draws + 1] = label .. "=" .. tostring(v) end
        end
        draws(locker, "locker")
        draws(chain, "chain")
        local list = { Obj.new("app.ItemSelectReaction.ReactionSetting", {}, { ItemID = "ChainCutter", StateName = "SelectSuccessA", Result = 0 }) }
        local lst = { get_Count = function() return #list end, get_Item = function(_, i) return list[i + 1] end }
        local react = Obj.new("app.ItemSelectReaction", { get_GameObject = function() return chain end }, { ReactionSettings = Obj.new("System.Collections.Generic.List", lst), FsmObj = chain })
        local comps = {}
        comps[1], comps[2] = react, fsm
        chain.m["get_Components"] = function() return { get_elements = function() return comps end } end
        env.chain_state = st
        scene_answers(env, "app.ItemSelectReaction", { react })
    end
end
do
    local env = world("join", chain_setup({}))
    live(env, 14)
    push_msgs(env, { { 25, "i|SelectSuccessA||ChainCutter|" .. CHAIN_KEY } })
    live(env, 3)
    check(#env.chain_state.sets == 1, "(12.31g chain) the item-use sync puts the chain's machine in its success state: " .. #env.chain_state.sets)
    check(#env.chain_state.draws == 0, "(12.31g chain) ...and gives the game's own sequence its time first: nothing hidden after 3 s")
    live(env, 12)
    local joined = table.concat(env.chain_state.draws, ",")
    check(joined:find("chain=false", 1, true) ~= nil, "(12.31g chain) a chain still standing 10 s after it is hidden by hand: " .. joined)
    check(joined:find("locker=false", 1, true) == nil, "(12.31g chain) ...and the locker it hangs on is never hidden: " .. joined)
    local w = health(env).world_sync
    check(w.chain_after_item_use and w.chain_after_item_use.models[1] == "sm0316_CutChain01A_ChainCut", "(12.31g chain) the debug file names the chain model it watched: " .. tostring(w.chain_after_item_use and w.chain_after_item_use.models[1]))
    check(not log_has(env, "script error"), "(12.31g chain) no script error")
end
do
    -- the game's own sequence did hide the chain: nothing is done by hand
    local env = world("join", chain_setup({}))
    live(env, 14)
    push_msgs(env, { { 25, "i|SelectSuccessA||ChainCutter|" .. CHAIN_KEY } })
    live(env, 3)
    -- the game hides the chain itself
    local go_hidden = false
    for _, c in ipairs({}) do go_hidden = c end
    env.chain_state.cur = "SelectSuccessA_End"
    local scene_go
    -- reach the chain object through the reaction's own GameObject
    local react = env.scene.m["findComponents(System.Type)"](env.scene, "app.ItemSelectReaction").get_elements()[1]
    scene_go = react.m.get_GameObject()
    scene_go.m.set_DrawSelf(scene_go, false)
    local before = #env.chain_state.draws
    live(env, 12)
    check(#env.chain_state.draws == before, "(12.31g chain) a chain the game hid itself is not hidden again by the script")
end
do
    -- a gimmick whose objects have no chain in their names (a door): nothing is hidden
    local env = world("join", chain_setup({ chain_name = "sm0316_CutChain01A_ChainCut" }))
    live(env, 14)
    push_msgs(env, { { 25, "i|SelectSuccessA||ChainCutter|DoorThing<Hall@9.0,9.0,9.0" } })
    live(env, 14)
    check(#env.chain_state.draws == 0, "(12.31g chain) a gimmick that is not a chain is never hidden by hand")
end

-- =============================================================================================
-- 4. THE STUCK GUARDS
-- =============================================================================================
local function stuck_setup(spec)
    return function(env)
        local s = { part = spec.part == true, locked = spec.locked == true, event = spec.event == true, ended = 0, unlocked = 0, camera = 0 }
        local gea = Obj.new("app.GameEventActionController", {
            get_isPlay = function() return s.part end,
            get_isEndContinueAction = function() return s.part end,
            ["endCompleteAction(System.Boolean)"] = function(_, v) s.ended = s.ended + 1 s.part = false s.ended_arg = v end,
        })
        local po = Obj.new("app.PlayerOrder", {
            get_isPlayerNoneOperatable = function() return s.locked end,
            get_isCameraNoneOperatable = function() return s.locked end,
            ["switchPlayerOperatable(System.Boolean, app.PlayerDefine.OperationLayer)"] = function(_, v) s.unlocked = s.unlocked + 1 s.locked = false end,
            ["switchCameraOperatable(System.Boolean, app.PlayerDefine.OperationLayer)"] = function(_, v) s.camera = s.camera + 1 end,
        })
        local player = make_go("Pl0000", vec(0, 0, 0), { gea, po })
        env.stuck = s
        env.singletons["app.ObjectManager"] = Obj.new("app.ObjectManager", {}, { PlayerObj = player })
        env.singletons["app.MenuManager"] = Obj.new("app.MenuManager", { isPlayingEvent = function() return s.event end })
    end
end
do
    local env = world("host", stuck_setup({ part = true }))
    slow(env, 60)
    check(env.stuck.ended == 0, "(12.31g stuck) 60 s in a scene's part is not stuck yet")
    slow(env, 70)
    check(env.stuck.ended == 1 and env.stuck.ended_arg == false, "(12.31g stuck) 120 s in a scene's part ends it with endCompleteAction(false), once: " .. env.stuck.ended)
    local d = health(env).unstick
    check(d.counts.part_ended == 1 and d.on == true, "(12.31g stuck) the debug file counts it")
    check(not log_has(env, "script error"), "(12.31g stuck) no script error")
end
do
    -- left locked with nothing going on: unlocked after 15 s, with the camera
    local env = world("host", stuck_setup({ locked = true }))
    slow(env, 40)
    check(env.stuck.unlocked >= 1 and env.stuck.camera >= 1, "(12.31g stuck) a player locked with nothing going on is unlocked (player and camera): " .. env.stuck.unlocked .. "/" .. env.stuck.camera)
    -- something IS going on (the game says an event is playing): left alone
    local busy = world("host", stuck_setup({ locked = true, event = true }))
    slow(busy, 40)
    check(busy.stuck.unlocked == 0, "(12.31g stuck) a lock while an event plays is left to the game")
    -- the player that keeps being locked again right after the unlock is left alone after two tries
    local env3 = world("host", stuck_setup({ locked = true }))
    local s3 = env3.stuck
    local orig = s3
    local relock = 0
    for _ = 1, 350 do
        run_frames(env3, 0.4) bump_remote(env3)
        if s3.locked == false and relock < 6 then s3.locked = true relock = relock + 1 end
    end
    check(s3.unlocked >= 1 and s3.unlocked <= 3, "(12.31g stuck) a lock the game puts back at once is not fought for ever: " .. s3.unlocked .. " unlocks")
end
do
    -- no other player linked: the guards do nothing
    local env = new_environment()
    build_world(env)
    stuck_setup({ part = true, locked = true })(env)
    load_script(env)
    for _ = 1, 400 do run_frames(env, 0.4) end
    check(env.stuck.ended == 0 and env.stuck.unlocked == 0, "(12.31g stuck) alone in the game nothing is ended or unlocked: " .. env.stuck.ended .. "/" .. env.stuck.unlocked)
    local off = world("host", stuck_setup({ part = true }), { unstick_guard = false })
    slow(off, 130)
    check(off.stuck.ended == 0, "(12.31g stuck) unstick_guard=false: nothing is ended")
end

-- =============================================================================================
-- 5. THE KEY-ITEM NOTICE
-- =============================================================================================
do
    local CATS = { FoundFootage000 = 4, BoltCutters = 4, ChainCutter = 4, WoodenStatue = 4, OxStatuette = 4, EntranceHallKey = 4, Herb = 3, SaveTape = 4 }
    local function iworld(settings)
        local env = new_environment()
        build_world(env)
        env.files["re7mp/settings.json"] = settings or {}
        env.item_categories = CATS
        load_script(env)
        live(env, 2)
        return env
    end
    local addr = 0x70000
    local function floor_item(env, id, x, z)
        local go = make_go("wp1231_" .. id .. "_Item", vec(x or 2, 0, z or 1))
        local item = env.make_item(id, 1)
        item.m.get_GameObject = function() return go end
        addr = addr + 0x100
        item.addr = addr
        return item
    end
    local function pickup(env, item) return env.hooks["app.Inventory.addItem(4)"]({ 0, env.inventory, item, env.player, false, nil }) end

    local e = iworld()
    for i, id in ipairs({ "FoundFootage000", "ChainCutter", "WoodenStatue", "OxStatuette" }) do
        pickup(e, floor_item(e, id, i, 1))
        live(e, 0.4)
    end
    local m3 = messages_of_kind(e, 3)
    check(#m3 == 4, "(12.31g keys) a VHS tape, the cutters and two statuettes are each told once: " .. #m3)
    check(m3[1] and m3[1]:find("|notice$") ~= nil and m3[1]:find("^FoundFootage000|") ~= nil, "(12.31g keys) the message says notice (an older receiver ignores it): " .. tostring(m3[1]))
    pickup(e, floor_item(e, "SaveTape", 6, 1))
    pickup(e, floor_item(e, "Herb", 7, 1))
    live(e, 0.4)
    m3 = messages_of_kind(e, 3)
    check(#m3 == 5 and m3[5]:find("^Herb|") and not m3[5]:find("notice", 1, true), "(12.31g keys) the save tape is not told, a herb is shared as before: " .. #m3 .. " " .. tostring(m3[5]))
    local it = health(e).item_sync.key_item_notices
    check(it and it.told == 4 and it.by_id.ChainCutter == 1, "(12.31g keys) the debug file counts 4 notices by id")

    -- the receiver: said in words, nothing searched for, nothing removed
    local r = iworld()
    local comp = Obj.new("app.Item", { disableFromScene = function() H.get_calls()[#H.get_calls() + 1] = "Item.disableFromScene ox" end })
    local go = make_go("wp1231_OxStatuette_Item", vec(2, 0, 1), { comp })
    table.insert(r.scene_objects, go)
    r.scene = make_scene(r.scene_objects)
    push_msgs(r, { { 3, "OxStatuette|wp1231_OxStatuette_Item|2.00|0.00|1.00|notice" } })
    live(r, 0.5)
    check(not H.calls_have("Item.disableFromScene ox"), "(12.31g keys) the other player's statuette is NOT removed from this world")
    check(log_has(r, "OxStatuette. It is still where they found it"), "(12.31g keys) ...the player is told in words to pick it up as well")
    check(health(r).item_sync.key_item_notices.heard == 1, "(12.31g keys) the debug file counts it heard")
    local off = iworld()
    off.check_override = off.check_override or {}
    local f = iworld({ item_sync = false })
    pickup(f, floor_item(f, "OxStatuette", 2, 1))
    live(f, 0.4)
    check(#messages_of_kind(f, 3) == 0, "(12.31g keys) with the item sync off nothing is told")
end

-- =============================================================================================
-- 6. read from the script text: the crash markers, the update calls
-- =============================================================================================
do
    local f = io.open(arg and arg[1] or "lua/re7mp.lua", "rb")
    local text = f and f:read("*a") or ""
    if f then f:close() end
    check(text:find('d.stage == "tray"', 1, true) and text:find("tracer.tray_suspect = true", 1, true) and text:find('d.stage == "unstick"', 1, true) and text:find("tracer.unstick_suspect = true", 1, true),
        "(12.31g) the coolers / timelines and the stuck guards have crash markers")
    check(text:find("pcall(CFG.tray.update, now)", 1, true) and text:find("pcall(CFG.gtl.update, now)", 1, true) and text:find("pcall(CFG.unstick.update, now)", 1, true),
        "(12.31g) all three are updated every frame, each inside pcall")
    check(text:find('"video", "cooler", "freezer" }', 1, true), "(12.31g) the button sync leaves coolers to the tray sync")
end
