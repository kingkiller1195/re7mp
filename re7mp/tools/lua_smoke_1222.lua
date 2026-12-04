-- Checks of build 12.22 (release 0.12, alpha 4) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1222_file).
--   RE7MP_ONLY_1222=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- What the build changed (as the fake game answers; not seen in the real game). The owner (27 Nov 04:48): "the draws are not synced in the guest house, this could be like the
-- inventory issue because the game handles the logic between chapters differently". No file covers the inside of the guest house, so the drawer sync was made to survive the three
-- data gaps found in the code, and to say what it saw:
--   1. a drawer / switch / box with NO SaveGUID (or an all-zero one) is watched by its name, its parent's name and its place (it was skipped before; breakables had the fallback);
--   2. drawers that carry the SAME SaveGUID (a cabinet with two doors) are watched apart (the id gets the place);
--   3. a drawer's place is read again on every scan (first seen while its room was streaming in, it kept a wrong place and was never "near");
--   4. the file says what each scan saw (health.world_sync.last_scan_by_type: found, watched, without a SaveGUID, the nearest drawers with their id and state), why changes were held
--      (held_rounds) and every drop for "another chapter" with both numbers (chapter_drops, and a journal line).
local H = ...
local check, Obj, make_td, make_go, vec = H.check, H.Obj, H.make_td, H.make_go, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, log_has, messages_of_kind, push_msgs, bump_remote = H.run_frames, H.run_ui, H.log_has, H.messages_of_kind, H.push_msgs, H.bump_remote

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
local function zero_guid()
    return Obj.new("via.GUID", {}, { mData1 = 0, mData2 = 0, mData3 = 0, mData4_0 = 0, mData4_1 = 0, mData4_2 = 0, mData4_3 = 0, mData4_4 = 0, mData4_5 = 0, mData4_6 = 0, mData4_7 = 0 })
end
local function gid(n) return string.format("%08x-%04x-%04x-%s", 0x2000 + n, 1, 2, string.format("030405060708%02x%02x", 9, n & 0xFF)) end

-- drawers { n, x, z, open, noguid, guid (the number the SaveGUID is made from, default n) }: the drawer's own object is called InteractDrawer, its parent sm0128_Cabinet_<n>
local function prop_setup(spec)
    return function(env)
        local types = H.get_types()
        for _, tn in ipairs({ "app.InteractDrawer", "app.InteractSwitch", "app.ItemDropDestruct", "app.Havok.RigidBodyDestruct" }) do types[tn] = types[tn] or make_td(tn) end
        env.drawers = {}
        local lists = { ["app.InteractDrawer"] = {}, ["app.InteractSwitch"] = {}, ["app.ItemDropDestruct"] = {}, ["app.Havok.RigidBodyDestruct"] = {}, ["app.InteractSendFsm"] = {}, ["app.InteractLongPressSendFSM"] = {} }
        for _, sp in ipairs(spec.drawers or {}) do
            local d = { n = sp.n, sets = {} }
            local comps = {}
            local go = make_go("InteractDrawer", vec(sp.x, 0.4, sp.z), comps)
            local pgo = make_go("sm0128_Cabinet_" .. sp.n, vec(sp.x, 0, sp.z), {})
            go.xf.m.get_Parent = function() return pgo.xf end
            local c = Obj.new("app.InteractDrawer", { get_GameObject = function() return go end,
                ["SetSwitch(System.Boolean)"] = function(_, v) d.sets[#d.sets + 1] = v d.c.f.NowDrawerOpen = v end },
                { NowDrawerOpen = sp.open == true, SaveGUID = sp.noguid and zero_guid() or guid(sp.guid or sp.n) })
            d.c, d.go = c, go
            comps[1] = c
            env.drawers[sp.n] = d
            lists["app.InteractDrawer"][#lists["app.InteractDrawer"] + 1] = c
        end
        local orig = env.scene.m["findComponents(System.Type)"]
        env.scene.m["findComponents(System.Type)"] = function(self, t)
            if lists[t] then return { get_elements = function() return lists[t] end } end
            return orig(self, t)
        end
        env.prop_lists = lists
    end
end
-- the story number and the game singleton (with _CurrentChapter = 3) the world sync's chapter gate reads
local function chapter_setup(flow)
    return function(env)
        local flow_go = make_go("c01_MainFlow", vec(0, 0, 0), {})
        local ctrl = Obj.new("app.GameFlowActiveControl", { get_GameObject = function() return flow_go end, hasState = function(_, n) return n % 100 == 0 and n <= 1200 end,
            ["sendNo(System.Int32)"] = function() end }, { FlowEndNo = 1200 })
        local entry = Obj.new("Entry", {}, { key = 0x9fb77189, value = ctrl })
        local dict = Obj.new("System.Collections.Generic.Dictionary", {}, { _entries = { get_elements = function() return { entry } end }, _count = 1 })
        env.singletons["app.GameFlowFsmManager"] = Obj.new("app.GameFlowFsmManager", {
            ["getProgressiveNo(System.UInt32)"] = function() local n = flow.num return Obj.new("via.userdata.Variable", { get_CastS32 = function() return n end, get_S32 = function() return n end }) end,
            ["setProgressiveNo(System.UInt32, System.Int32)"] = function() end }, { Flows = dict })
        env.singletons["app.GameManager"] = Obj.new("app.GameManager", {}, { _CurrentChapter = 3, ["<IsSceneLoading>k__BackingField"] = false, RequestChapterJump = false, RequestPlayerChange = false })
    end
end
local function world(role, spec, near, extra)
    local env = new_environment()
    build_world(env)
    prop_setup(spec)(env)
    if extra then extra(env) end
    load_script(env)
    host_role_files(env, role, "tcp")
    env.camera_pos = near or vec(0, 1.6, 0)
    live(env, 6) -- (each type of prop is looked for in turn, one a second: a round takes 4 s)
    return env
end

-- 1. a drawer with no SaveGUID is watched by its names and place: told, and set on the other side (even when its place is 0.3 m off)
local FID = "InteractDrawer<sm0128_Cabinet_1@3.0,0.4,1.0"
do
    local env = world("host", { drawers = { { n = 1, x = 3, z = 1, noguid = true } } })
    local d = health(env).world_sync
    check(d and d.known_by_kind.drawers == 1, "(12.22 noguid) a drawer with an all-zero SaveGUID is known (it was skipped before): " .. tostring(d and d.known_by_kind.drawers))
    local look = d and d.last_scan_by_type and d.last_scan_by_type.drawers
    check(look and look.found == 1 and look.without_guid == 1 and look.without_guid_examples[1] == FID, "(12.22 noguid) the file says it had no SaveGUID and shows the id made: " .. tostring(look and look.without_guid_examples and look.without_guid_examples[1]))
    check(look and look.nearest[1] and look.nearest[1].watched == true and look.nearest[1].m < 4 and look.nearest[1].state == false, "(12.22 noguid) ...and lists the nearest drawer with its state and that it is watched")
    env.drawers[1].c.f.NowDrawerOpen = true
    live(env, 1.5)
    local m = messages_of_kind(env, 27)
    check(#m == 1 and m[1] == "d|" .. FID .. "|1|", "(12.22 noguid) my opening is told with the fallback id: " .. #m .. " " .. tostring(m[1]))
end
for _, off in ipairs({ 0, 0.3 }) do
    local env = world("join", { drawers = { { n = 1, x = 3 + off, z = 1, noguid = true } } })
    push_msgs(env, { { 27, "d|" .. FID .. "|1|" } })
    live(env, 4)
    check(#env.drawers[1].sets == 1 and env.drawers[1].sets[1] == true, "(12.22 noguid) the other player's opening is set here too (place " .. off .. " m off): " .. #env.drawers[1].sets)
    check(not log_has(env, "script error"), "(12.22 noguid) no script error")
end

-- 2. two drawers on one SaveGUID are watched apart
do
    local spec = { drawers = { { n = 1, x = 3, z = 2, guid = 7 }, { n = 2, x = 3, z = 5, guid = 7 } } }
    local env = world("host", spec)
    local d = health(env).world_sync
    check(d and d.known_by_kind.drawers == 2 and d.counts.same_guid == 2 or (d and d.counts.same_guid >= 2), "(12.22 same guid) two drawers with one SaveGUID are both watched: " .. tostring(d and d.known_by_kind.drawers) .. " (same_guid " .. tostring(d and d.counts.same_guid) .. ")")
    env.drawers[2].c.f.NowDrawerOpen = true
    live(env, 1.5)
    local m = messages_of_kind(env, 27)
    check(#m == 1 and m[1] == "d|" .. gid(7) .. "~3,5|1|", "(12.22 same guid) opening the SECOND is told with its place in the id: " .. #m .. " " .. tostring(m[1]))
    local env2 = world("join", spec)
    push_msgs(env2, { { 27, "d|" .. gid(7) .. "~3,5|1|" } })
    live(env2, 4)
    check(#env2.drawers[2].sets == 1 and #env2.drawers[1].sets == 0, "(12.22 same guid) ...and on the other side only the second is set: " .. #env2.drawers[2].sets .. " / " .. #env2.drawers[1].sets)
end

-- 3. a drawer first seen at a wrong place (its room was streaming in) is told once its place is read again
do
    local env = world("host", { drawers = { { n = 1, x = 200, z = 0 } } })
    env.drawers[1].go.xf:call("set_Position", vec(3, 0.4, 1)) -- the room has loaded: it is where the furniture stands
    live(env, 6) -- (the next scan of drawers reads the place again)
    env.drawers[1].c.f.NowDrawerOpen = true
    live(env, 1.5)
    check(#messages_of_kind(env, 27) == 1, "(12.22 place) a drawer first seen 200 m away that then stands 3 m away is told when opened: " .. #messages_of_kind(env, 27))
end

-- 4. a change from another chapter is dropped as before, but now it is said, with both numbers; the holds are counted
do
    local flow = { num = 100 }
    local env = world("join", { drawers = { { n = 1, x = 3, z = 1 } } }, nil, chapter_setup(flow))
    push_msgs(env, { { 27, "d|" .. gid(1) .. "|1|5" } })
    live(env, 4)
    local d = health(env).world_sync
    check(#env.drawers[1].sets == 0 and d.counts.other_chapter == 1, "(12.22 chapter) a change from chapter 5 is not set in chapter 3: " .. #env.drawers[1].sets .. " sets, other_chapter " .. tostring(d.counts.other_chapter))
    check(d.chapter_drops and d.chapter_drops[1] and d.chapter_drops[1].theirs == "5" and d.chapter_drops[1].mine == "3", "(12.22 chapter) ...the file lists it with both numbers: " .. tostring(d.chapter_drops and d.chapter_drops[1] and (d.chapter_drops[1].theirs .. "/" .. d.chapter_drops[1].mine)))
    check(log_has(env, "is from chapter 5 and this game is in chapter 3"), "(12.22 chapter) ...and the journal says so")
    push_msgs(env, { { 27, "d|" .. gid(1) .. "|1|3" } })
    live(env, 4)
    check(#env.drawers[1].sets == 1, "(12.22 chapter) a change from chapter 3 is set: " .. #env.drawers[1].sets)
    check(not log_has(env, "script error"), "(12.22 chapter) no script error")
end
