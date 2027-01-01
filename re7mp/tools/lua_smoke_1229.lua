-- Checks of build 12.29 (release 0.12, alpha 6) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1229_file).
--   RE7MP_ONLY_1229=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- AS THE FAKE GAME ANSWERS; none of it has been seen in the real game. The owner's 28 Nov files (joiner f0c2e602, host e5da0bca, both build 12.26) and his notes:
--   1. "forces bolt cutters when I come near the cupboard with fuse with no prompting and then the cupboard disappears": the NoOpen message spot was told as a button and cut as a chain
--      (its parent has "chain" in its name), hiding the whole locker. Message-only names are never shared; a chain only hides its own model.
--   2. "the van door and fridge door, as well as the crock pot and the garage fight storage after the fight doesn't move": the button sync's name lists skipped them. A box lets them through (off).
--   3. "red boxes as default hidden permanently": the boxes are drawn only when ticked (remembered).
--   4. "jack freezes" / "the enemy banks are not all found": Jack's grab (field 15 of the snapshot, replayed through the copy's MotionManager), the other mod's known banks (no asking), bank 0 not
--      asked for (except Mia's), and a clip changed under the copy is played again (at most 3 times in a row for one clip).
local H = ...
local check, Obj, make_td, make_go, vec, messages_of_kind = H.check, H.Obj, H.make_td, H.make_go, H.vec, H.messages_of_kind
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, bump_remote, push_msgs, texts_have = H.run_frames, H.run_ui, H.bump_remote, H.push_msgs, H.texts_have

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
local function label_of(env, prefix) -- the exact text of a box the panel drew, found by its start
    for l in pairs(env.seen_checks or {}) do if l:sub(1, #prefix) == prefix then return l end end
    return nil
end
local function has_text(list, needle)
    for _, t in ipairs(list or {}) do if tostring(t):find(needle, 1, true) then return true end end
    return false
end

-- =============================================================================================
-- 1 and 2. the button sync's names
-- =============================================================================================
local BTN = "sm1874_ShipElevatorControlPanel01A_Push"
local function button_setup(specs, settings)
    return function(env)
        env.buttons, env.btn_list = {}, {}
        if settings then env.files["re7mp/settings.json"] = settings end
        for i, sp in ipairs(specs) do
            local b = { presses = 0 }
            local comps = {}
            local go = make_go(sp.name, vec(sp.x, 0.4, sp.z), comps)
            if sp.parent then -- the parent's name is part of what the sync looks at (the garage shutter's parent has "tape" in it)
                local pgo = Obj.new("via.GameObject", { get_Name = function() return sp.parent end })
                local ptr = Obj.new("via.Transform", { get_GameObject = function() return pgo end, get_Parent = function() return nil end })
                go:call("get_Transform").m.get_Parent = function() return ptr end
            end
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
local function world(role, setup)
    local env = new_environment()
    build_world(env)
    if setup then setup(env) end
    load_script(env)
    host_role_files(env, role, "tcp")
    live(env, 1.5)
    return env
end

local SPECS = {
    { name = "sm0250_ChainLocker01A_NoOpen", x = 2, z = 1 },
    { name = "sm0097_Refrigerator01A_HorrorEvent", x = 3, z = 1 },
    { name = "sm9060_TVcar_OpenDoor", x = 4, z = 1 },
    { name = "sm0256_DirtyPot01A", x = 5, z = 1 },
    { name = "sm9013_ShutterSwitch01A_Push", parent = "sm9013_TapeEvent01A", x = 6, z = 1 },
    { name = "sm0003_Totan01A_Open", x = 7, z = 1 },
    { name = BTN, x = 8, z = 1 },
}
local function known_has(d, needle)
    return has_text(d.buttons_known, needle)
end
local function skipped_has(d, needle, why)
    for _, t in ipairs(d.skipped_by_name or {}) do
        if tostring(t):find(needle, 1, true) and (why == nil or tostring(t):find(why, 1, true)) then return true end
    end
    return false
end

-- 1. the NoOpen spot (the cupboard with the fuse) is never shared, with the scripted box off or on; a real button still is
do
    -- (12.36) the player anchor (on by default) lets the scripted ones through without walking the player, so the 12.29 default is checked with it off (lua_smoke_1233.lua checks it on)
    local env = world("join", button_setup(SPECS, { player_anchor = false }))
    live(env, 4)
    local d = health(env).button_sync
    check(skipped_has(d, "NoOpen", "skipped: noopen"), "(12.29 cupboard) sm0250_ChainLocker01A_NoOpen is skipped by name, as a message-only spot: " .. table.concat(d.skipped_by_name or {}, " | "))
    check(not known_has(d, "NoOpen"), "(12.29 cupboard) ...and it is not a button the sync tracks (so it can never be told or cut as a chain)")
    check(known_has(d, "ShipElevatorControlPanel"), "(12.29 cupboard) a real push button is still shared as before: " .. table.concat(d.buttons_known or {}, " | "))
    -- 2. the scripted ones: skipped while the box is off, and their reasons are the old keyword lists (the 28 Nov file's own words)
    check(skipped_has(d, "Refrigerator") and skipped_has(d, "TVcar") and skipped_has(d, "DirtyPot") and skipped_has(d, "ShutterSwitch") and skipped_has(d, "Totan"),
        "(12.29 scripted) the fridge, van door, pot, garage shutter and sheet metal are skipped by default: " .. table.concat(d.skipped_by_name or {}, " | "))
    check(not known_has(d, "Refrigerator") and not known_has(d, "TVcar") and not known_has(d, "DirtyPot") and not known_has(d, "ShutterSwitch") and not known_has(d, "Totan"),
        "(12.29 scripted) ...and none of them is tracked: " .. table.concat(d.buttons_known or {}, " | "))
    -- the box, ticked while the game runs: the names skipped before are looked at again
    local box = label_of(env, "Scripted one-offs")
    check(box ~= nil, "(12.29 scripted) the panel has the 'Scripted one-offs' box")
    check(env.seen_checks[box] == false, "(12.29 scripted) ...and it shows unticked by default")
    env.check_override[box] = true
    run_ui(env)
    live(env, 6)
    d = health(env).button_sync
    check(known_has(d, "Refrigerator") and known_has(d, "TVcar") and known_has(d, "DirtyPot") and known_has(d, "ShutterSwitch") and known_has(d, "Totan"),
        "(12.29 scripted) ticked: the five are tracked at the next scan, with the names skipped before looked at again: " .. table.concat(d.buttons_known or {}, " | "))
    check(not known_has(d, "NoOpen"), "(12.29 scripted) ...but the NoOpen spot still is not")
    check(env.files["re7mp/settings.json"] and env.files["re7mp/settings.json"].scripted_interactions == true, "(12.29 scripted) the choice is remembered (scripted_interactions)")
end

-- the choice is read at the start: remembered ticked, the five are tracked at once
do
    local env = world("join", button_setup(SPECS, { scripted_interactions = true }))
    live(env, 4)
    local d = health(env).button_sync
    check(known_has(d, "Refrigerator") and known_has(d, "TVcar") and known_has(d, "Totan") and not known_has(d, "NoOpen"),
        "(12.29 scripted) remembered ticked: tracked from the start, NoOpen still not: " .. table.concat(d.buttons_known or {}, " | "))
end

-- =============================================================================================
-- 3. the red boxes
-- =============================================================================================
do
    local env = new_environment()
    build_world(env)
    load_script(env)
    host_role_files(env, "join", "tcp")
    run_ui(env)
    env.combo_override["Enemy sync"] = 2 -- ghosts only: the part of the script that draws the boxes
    run_ui(env)
    env.files["re7mp_state_in.json"] = { seq = 5, n = 1, p = "Em2000,5.00,0.00,6.00,0,0.7071,0,0.7071,500,1,2,3,4.0" }
    live(env, 0.5)
    env.quads, env.lines = 0, 0
    live(env, 1)
    local q_off, l_off = env.quads, env.lines -- (everything the script draws: the other player's body, bars...; the box is the difference)
    check(texts_have(env, "Em2000  HP 500"), "(12.29 boxes) the name tag with the health is still drawn")
    local box = label_of(env, "Draw the host's enemies as red boxes")
    check(box ~= nil and env.seen_checks[box] == false, "(12.29 boxes) the panel has the box, unticked")
    env.check_override[box] = true
    run_ui(env)
    env.quads, env.lines = 0, 0
    live(env, 1)
    check(env.quads > q_off and env.lines > l_off, "(12.29 boxes) ticked: the box is drawn on top of the rest: quads " .. q_off .. " -> " .. env.quads .. ", lines " .. l_off .. " -> " .. env.lines)
    -- and unticked again it goes
    env.check_override[box] = false
    run_ui(env)
    env.quads, env.lines = 0, 0
    live(env, 1)
    check(env.quads == q_off and env.lines == l_off, "(12.29 boxes) unticked again: the same drawing as at the start: quads " .. env.quads .. " (was " .. q_off .. "), lines " .. env.lines .. " (was " .. l_off .. ")")
    env.check_override[box] = true
    run_ui(env)
    live(env, 4)
    check(env.files["re7mp/settings.json"] and env.files["re7mp/settings.json"].enemy_boxes == true, "(12.29 boxes) the choice is remembered (enemy_boxes)")
end

-- =============================================================================================
-- 4. the enemy clips: known banks, bank 0, a clip changed under the copy, Jack's grab
-- =============================================================================================
local PATH31 = "Animation/Enemy/em3000/motlist/Chapter3_1/Attack/em3000Chapter3_1_Attack.motlist"
local SET_STATE = "setCurrentState(System.String, System.UInt32, System.Single, System.Single, via.motion.InterpolationMode, via.motion.InterpolationCurve)"
local ecalls
local function ecount(needle)
    local n = 0
    for _, c in ipairs(ecalls) do if c:find(needle, 1, true) then n = n + 1 end end
    return n
end
local function clip_env(role, opts)
    opts = opts or {}
    local name = opts.name or "Em3000"
    local env = new_environment()
    build_world(env)
    ecalls = {}
    env.jack.m.get_Name = function() return name end
    env.TL = make_td("via.motion.TreeLayer", { overloads = { changeMotion = {
        { params = { "System.UInt32", "System.UInt32", "System.Single" }, call = function() error("fake: the three-parameter overload must not be used") end },
        { params = { "System.UInt32", "System.UInt32", "System.Single", "System.Single", "via.motion.InterpolationMode", "via.motion.InterpolationCurve" },
          call = function(_, layer, bank, mid, frame, blend, mode, curve)
              ecalls[#ecalls + 1] = string.format("changeMotion %d %d %.1f", bank, mid, frame)
              layer.bank, layer.mid, layer.frame = bank, mid, frame
          end } } } })
    make_td("app.EnemySave", { methods = { prepareToSave = { params = {} } } })
    local layer
    layer = Obj.new("via.motion.TreeLayer", {
        get_MotionBankID = function() if env.stuck then return 10 end return layer.bank end,
        get_MotionID = function() if env.stuck then return 1000 end return layer.mid end,
        get_Frame = function() return layer.frame end,
        set_Frame = function(_, f) ecalls[#ecalls + 1] = string.format("set_Frame %.1f", f) layer.frame = f end,
        get_Jacked = function() return env.jacked == true end,
        get_JackFrom = function() return env.jack_from end,
    })
    layer.bank, layer.mid, layer.frame = 7, 123, 12.5
    env.layer = layer
    local mot
    for _, c in ipairs(env.jack:call("get_Components"):get_elements()) do if c._type == "via.motion.Motion" then mot = c end end
    mot.has = { ["7/123"] = true, ["7/200"] = true, ["0/5"] = true }
    mot.dyn, mot.active = {}, {}
    mot.m = {
        getLayerCount = function() return 1 end,
        getLayer = function() return layer end,
        ["getMotionInfo(System.UInt32, System.UInt32, via.motion.MotionInfo)"] = function(_, bank, mid) return mot.has[bank .. "/" .. mid] == true end,
        getDynamicMotionBankCount = function() return #mot.dyn end,
        getDynamicMotionBank = function(_, i) return mot.dyn[i + 1] end,
        setDynamicMotionBankCount = function() end,
        setDynamicMotionBank = function(_, i, db) ecalls[#ecalls + 1] = string.format("setDynamicMotionBank %d bank %s ow %s %s", i, tostring(db.bank), tostring(db.ow), tostring(db.path)) mot.dyn[i + 1] = db end,
        setupMotionBank = function()
            for _, db in ipairs(mot.dyn) do for _, clip in ipairs(env.bank_clips and env.bank_clips[db.path] or {}) do mot.has[db.bank .. "/" .. clip] = true end end
        end,
        getActiveMotionBankCount = function() return #mot.active end,
        getActiveMotionBank = function(_, i) return mot.active[i + 1] end,
    }
    env.bank_clips = { [PATH31] = { 40 } }
    env.mot = mot
    local fsm = Obj.new("via.motion.MotionFsm", {
        get_Enabled = function() return env.fsm_on end,
        set_Enabled = function(_, on) env.fsm_on = on end,
    })
    env.fsm_on = true
    table.insert(env.jack:call("get_Components"):get_elements(), fsm)
    -- Jack's grab half: a child of his body named CommonHeadButt_EM with a MotionJackFsm, and the MotionManager that runs an external task
    local jfsm = Obj.new("via.motion.MotionJackFsm", {
        getCurrentState = function() return env.half_state or "Grab Start" end,
        [SET_STATE] = function(_, state, a, frame, interp, mode, curve) ecalls[#ecalls + 1] = string.format("setCurrentState %s %.1f", state, frame) end,
    })
    local half_go, half_xf
    half_go = Obj.new("via.GameObject", {
        get_Name = function() return "CommonHeadButt_EM" end,
        get_Transform = function() return half_xf end,
        ["getComponent(System.Type)"] = function(_, t) if t == "via.motion.MotionJackFsm" then return jfsm end return nil end,
    })
    half_go.addr = 0x7777
    half_xf = Obj.new("via.Transform", { get_GameObject = function() return half_go end, get_Parent = function() return env.jack.xf end, get_Next = function() return nil end })
    env.jack.xf.m.get_Child = function() return half_xf end
    env.half_go = half_go
    if opts.grab_from_stranger then -- the host's grab object belongs to a scene, not to the body
        local sgo = Obj.new("via.GameObject", { get_Name = function() return "SceneJack" end })
        sgo.addr = 0x8888
        local sxf = Obj.new("via.Transform", { get_GameObject = function() return sgo end, get_Parent = function() return nil end })
        sgo.m.get_Transform = function() return sxf end
        sgo.m["getComponent(System.Type)"] = function(_, t) if t == "via.motion.MotionJackFsm" then return jfsm end end
        env.jack_from = sgo
    else
        env.jack_from = half_go
    end
    local mm = Obj.new("app.MotionManager", {
        setExternalTask = function(_, ts) ecalls[#ecalls + 1] = "setExternalTask owner " .. tostring(ts.f.Owner and ts.f.Owner.addr) end,
        clearExternalTask = function() ecalls[#ecalls + 1] = "clearExternalTask" end,
    })
    table.insert(env.jack:call("get_Components"):get_elements(), mm)
    local gm = Obj.new("app.GameManager", {}, { _CurrentChapter = 0, ["<IsSceneLoading>k__BackingField"] = false, RequestChapterJump = false, RequestPlayerChange = false })
    env.singletons["app.GameManager"] = gm
    env.files["re7mp/settings.json"] = { enemy_mode2 = role == "join" and 3 or 2, enemy_drive_ai = true, enemy_clips2 = true }
    load_script(env)
    host_role_files(env, role, "tcp")
    env.files["re7mp_in.json"].x, env.files["re7mp_in.json"].z = 40, 40
    if role == "join" then env.combo_override["Enemy sync"] = 3 run_ui(env) end
    local real_create = env.G.sdk.create_instance
    env.G.sdk.create_instance = function(tn, simplified)
        if tn == "via.motion.MotionInfo" then local i = Obj.new(tn, { get_MotionName = function() return nil end }) i.add_ref = function(self) return self end return i end
        if tn == "via.motion.DynamicMotionBank" then
            local db
            db = Obj.new(tn, { [".ctor"] = function() end, set_MotionList = function(_, h) db.path = h:call("get_ResourcePath") end,
                set_OverwriteBankID = function(_, v) db.ow = v end, set_BankID = function(_, b) db.bank = b end, get_BankID = function() return db.bank end })
            db.add_ref = function(self) return self end
            return db
        end
        if tn == "app.MotionManager.TaskSetting" then
            local ts = Obj.new(tn, { [".ctor"] = function() end, setJackFsm = function() end, setJackMotionParam = function() end },
                { Owner = false, LayerDelegateMoveFlag = 0, LayerFSMMoveFlag = 0 })
            ts.add_ref = function(self) return self end
            return ts
        end
        if tn == "app.MotionManager.MotionParam" then
            local mp = Obj.new(tn, { [".ctor"] = function() end }, { StartFrame = 0, InterpFrame = 0, InterpMode = 0, InterpCurve = 0 })
            mp.add_ref = function(self) return self end
            return mp
        end
        return real_create(tn, simplified)
    end
    env.seq = 5
    env.cur = nil
    local function write_state()
        env.seq = env.seq + 1
        local c = env.cur
        env.files["re7mp_state_in.json"] = { seq = env.seq, n = 1,
            p = string.format("%s,5.00,0.00,6.00,0,0.7071,0,0.7071,500,1,%d,%d,%.1f%s", name, c.bank, c.mid, c.frame, c.grab and (",0," .. c.grab) or "") }
    end
    env.wait = function(sec)
        for i = 1, math.ceil(sec / 0.1) do
            if env.cur and i % 5 == 1 then write_state() end
            if env.cur then env.cur.frame = env.cur.frame + 3 end
            if role == "join" and env.fsm_on == false then layer.frame = layer.frame + 3 end
            run_frames(env, 0.1)
            bump_remote(env)
        end
    end
    env.host_says = function(bank, mid, frame, sec, grab)
        env.cur = { bank = bank, mid = mid, frame = frame, grab = grab }
        env.wait(sec or 0.4)
    end
    env.sent14 = function() return messages_of_kind(env, 14) end
    env.say14 = function(msg) bump_remote(env) push_msgs(env, { { 14, msg } }) run_frames(env, 0.3) bump_remote(env) end
    run_frames(env, 1.0)
    bump_remote(env)
    env.report = function() env.wait(0.3) env.ui_press["Save the debug file now"] = true run_ui(env) return env.files["re7mp/debug.json"].health.enemy_clips end
    return env
end

-- 4a. a bank of Jack's that the copy lacks is added from the known list at once: the host is not asked
do
    local env = clip_env("join")
    env.host_says(31, 40, 12.5, 1.5)
    local asked = 0
    for _, m in ipairs(env.sent14()) do if tostring(m):find("req|", 1, true) then asked = asked + 1 end end
    check(ecount("setDynamicMotionBank 0 bank 31 ow true " .. PATH31) == 1, "(12.29 banks) Jack's bank 31 is added from the known list: " .. table.concat(ecalls, " | "))
    check(asked == 0, "(12.29 banks) ...and the host was not asked for it: " .. asked .. " requests")
    check(ecount("changeMotion 31 40") >= 1, "(12.29 banks) ...and the host's clip then plays on the copy")
    local r = env.report()
    check(r and r.counts and r.counts.added_known == 1, "(12.29 banks) the file counts it (added_known): " .. tostring(r and r.counts and r.counts.added_known))
end

-- 4b. bank 0: not asked for on Jack; asked for on Mia (hers is a real bank)
do
    local env = clip_env("join", { name = "Em3000" })
    env.host_says(0, 0, 5.0, 3.0)
    local asked = 0
    for _, m in ipairs(env.sent14()) do if tostring(m):find("req|Em3000|0|", 1, true) then asked = asked + 1 end end
    local r = env.report()
    check(asked == 0 and r.counts.bank0_skipped >= 1 and ecount("changeMotion") == 0, "(12.29 bank 0) Jack's bank 0 is not asked for (and nothing is played): asked " .. asked .. ", skipped " .. tostring(r.counts.bank0_skipped))
    local envm = clip_env("join", { name = "Em2000" })
    envm.host_says(0, 0, 5.0, 3.0)
    local askedm = 0
    for _, m in ipairs(envm.sent14()) do if tostring(m):find("req|Em2000|0|", 1, true) then askedm = askedm + 1 end end
    check(askedm >= 1, "(12.29 bank 0) Mia's bank 0 is still asked for: " .. askedm .. " requests")
end

-- 4c. the host answers a request for a bank its body does not hold from the known list (a body that is asleep has no banks to read)
do
    local env = clip_env("host", { name = "Em3000" })
    env.layer.bank, env.layer.mid, env.layer.frame = 10, 1000, 3.0
    env.wait(1.5)
    env.say14("req|Em3000|31|0")
    local got
    for _, m in ipairs(env.sent14()) do if tostring(m):find("bank|Em3000|31|1|" .. PATH31, 1, true) then got = m end end
    check(got ~= nil, "(12.29 banks) the host answers a request for bank 31 with the known path: " .. table.concat(env.sent14(), " | "))
end

-- 4d. a clip the game changed under the copy is played again; a layer that will not stay is left alone after 3 tries
do
    local env = clip_env("join")
    env.host_says(7, 123, 12.5, 1.5)
    check(ecount("changeMotion 7 123") == 1, "(12.29 replay) the host's clip is played once to start with: " .. ecount("changeMotion 7 123"))
    env.layer.bank, env.layer.mid = 10, 1000 -- the game's own handling puts the idle back
    env.wait(1.5)
    check(ecount("changeMotion 7 123") == 2 and env.layer.bank == 7, "(12.29 replay) the copy's clip was changed under it: the host's clip is played again: " .. ecount("changeMotion 7 123"))
    local r = env.report()
    check(r.counts.replayed == 1, "(12.29 replay) the file counts it: " .. tostring(r.counts.replayed))
    env.wait(3.0)
    check(ecount("changeMotion 7 123") == 2, "(12.29 replay) and it is not played again while the layer stays on the host's clip: " .. ecount("changeMotion 7 123"))
end
do
    local env = clip_env("join")
    env.host_says(7, 123, 12.5, 1.5)
    env.stuck = true -- a layer that says 10/1000 whatever is played
    env.wait(5.0)
    local n = ecount("changeMotion 7 123")
    local r = env.report()
    check(n == 4 and r.counts.replayed == 3 and r.counts.replay_capped >= 1, "(12.29 replay) a layer that will not stay: played again 3 times, then left alone (" .. n .. " plays, replayed " .. tostring(r.counts.replayed) .. ", capped " .. tostring(r.counts.replay_capped) .. ")")
    env.wait(3.0)
    check(ecount("changeMotion 7 123") == n, "(12.29 replay) ...and no more after that: " .. ecount("changeMotion 7 123"))
end

-- 4e. JACK'S GRAB, the joiner's side: the host's snapshot carries "<half>:<state>"; the copy runs the same half and nothing else touches its layer
do
    local env = clip_env("join")
    env.host_says(7, 123, 12.5, 1.0)
    local plays0 = ecount("changeMotion")
    env.host_says(0, 0, 4.0, 1.5, "CommonHeadButt_EM:Grab~Start")
    check(ecount("setCurrentState Grab Start") >= 1 and ecount("setExternalTask owner 30583") == 1, "(12.29 grab) the copy puts the half in the host's state and plays it through its MotionManager: " .. table.concat(ecalls, " | "))
    check(ecount("changeMotion") == plays0, "(12.29 grab) ...and no clip is played over it (bank 0 clip 0 is not a clip): " .. ecount("changeMotion") .. " plays")
    local asked = 0
    for _, m in ipairs(env.sent14()) do if tostring(m):find("req|", 1, true) then asked = asked + 1 end end
    check(asked == 0, "(12.29 grab) ...and the host is not asked for a bank: " .. asked)
    env.host_says(0, 0, 9.0, 1.5, "CommonHeadButt_EM:Grab~Hit")
    check(ecount("setCurrentState Grab Hit") >= 1 and ecount("setExternalTask") == 1, "(12.29 grab) a new state of the host's grab is set on the same half, not a second task: " .. table.concat(ecalls, " | "))
    env.host_says(7, 123, 3.0, 1.5) -- the grab is over: the clip is played again
    check(ecount("clearExternalTask") == 1 and ecount("changeMotion 7 123") >= 2, "(12.29 grab) when the host's grab ends the task is cleared and the host's clip plays again: " .. table.concat(ecalls, " | "))
    local r = env.report()
    check(r.counts.grabs_played == 1 and r.counts.grab_state_changes == 1 and r.counts.grabs_stopped == 1 and r.counts.grab_failed == 0,
        "(12.29 grab) the file counts it: played " .. tostring(r.counts.grabs_played) .. ", state changes " .. tostring(r.counts.grab_state_changes) .. ", stopped " .. tostring(r.counts.grabs_stopped) .. ", failed " .. tostring(r.counts.grab_failed))
end

-- a grab whose half is not on this body is noted and counted, and the copy goes on (its clips are not blocked)
do
    local env = clip_env("join")
    env.host_says(7, 123, 12.5, 1.0)
    env.host_says(0, 0, 4.0, 1.5, "CommonKnee_EM:Grab~Start")
    local r = env.report()
    check(ecount("setExternalTask") == 0 and r.counts.grab_missing >= 1, "(12.29 grab) a half this body does not have: nothing is played, counted as missing: " .. tostring(r.counts.grab_missing))
    env.host_says(7, 123, 3.0, 1.0)
    check(ecount("changeMotion 7 123") >= 1, "(12.29 grab) ...and the copy's clips go on")
end

-- 4f. JACK'S GRAB, the host's side: field 15 of the snapshot, only while the layer is jacked from one of the body's own halves
do
    local env = clip_env("host")
    env.layer.bank, env.layer.mid, env.layer.frame = 0, 0, 5.0
    env.jacked = true
    env.wait(1.5)
    local d = env.files["re7mp_state_out.json"]
    check(d and type(d.p) == "string" and d.p:find("Em3000,", 1, true) and d.p:find(",0,CommonHeadButt_EM:Grab~Start", 1, true), "(12.29 grab) the host's snapshot carries the grab as field 15 (field 14 is 0, no maximum): " .. tostring(d and d.p))
    env.half_state = "Hit Loop" -- a state with a space is written with ~
    env.wait(1.0)
    check(env.files["re7mp_state_out.json"].p:find("CommonHeadButt_EM:Hit~Loop", 1, true), "(12.29 grab) a space in a state's name is written as ~: " .. tostring(env.files["re7mp_state_out.json"].p))
    env.jacked = false
    env.wait(1.0)
    check(not env.files["re7mp_state_out.json"].p:find("CommonHeadButt", 1, true), "(12.29 grab) not jacked: no grab in the snapshot")
    local envs = clip_env("host", { grab_from_stranger = true })
    envs.layer.bank, envs.layer.mid, envs.layer.frame = 0, 0, 5.0
    envs.jacked = true
    envs.wait(1.5)
    check(not envs.files["re7mp_state_out.json"].p:find("Grab", 1, true), "(12.29 grab) jacked from a scene's object, not the body's own half: nothing is sent (both games play the scene)")
    local envc = clip_env("host")
    envc.layer.bank, envc.layer.mid, envc.layer.frame = 10, 1000, 5.0
    envc.jacked = true
    envc.wait(1.5)
    check(not envc.files["re7mp_state_out.json"].p:find("Grab", 1, true), "(12.29 grab) the layer is only asked while its bank is 0: a clip from a real bank sends no grab")
end

-- =============================================================================================
-- 5. THE CUTSCENE TIMERS ARE GONE (the owner, 28 Nov 05:00: "the police one is because of the cutscene cooldown which should be removed since the new update should fix sequencing")
-- =============================================================================================
-- (the fixture of the 12.28 sequence tests: a game whose event manager is reachable, FORCE ticked, the other player's cutscenes heard as kind 12)
local STORY_BOX = "Story sync: tell the other player when I start a cutscene, and show theirs (hooks app.GameManager.requestEvent). Not remembered"
local FORCE_BOX = "FORCE (BROKEN so far: all 3 calls in the 9.38 log made the game throw an ArgumentNullException inside requestEvent and leave the scene half started, Mia standing frozen; it switches itself off at the first 'no'): PLAY the cutscene the other player starts in my game. Not remembered"
local EM_SIG = "requestEvent(System.String, via.Transform, System.Boolean)"

-- a world whose game event manager is reachable. em = { settings = { names of the loaded scenes } | nil (the list cannot be read), same = { [name] = true } (isSameEventRequested), calls = {} }
local function fworld(em)
    local env = new_environment()
    build_world(env)
    em.calls, em.asked = {}, {}
    local fields = { RunningEventControllers = Obj.new("System.Collections.Generic.List`1<app.GameEventController>", { get_Count = function() return 0 end }) }
    if em.settings then
        local list = {}
        for i, n in ipairs(em.settings) do list[i] = Obj.new("app.GameEventSetting", { get_eventName = function() return n end }) end
        fields.EventSettings = Obj.new("System.Collections.Generic.List`1<app.GameEventSetting>", { get_Count = function() return #list end, get_Item = function(_, i) return list[i + 1] end })
    end
    local function text_of(v)
        local t = v
        pcall(function() t = v:call("ToString()") end)
        return type(t) == "string" and t or tostring(t)
    end
    -- the other mod calls it as em:call("isSameEventRequested(System.String)", managed string): the method is on the object itself
    local mgr = Obj.new("app.GameEventManager", { ["isSameEventRequested(System.String)"] = function(_, name)
        local t = text_of(name)
        em.asked[#em.asked + 1] = t
        return em.same ~= nil and em.same[t] == true
    end }, fields)
    em.mgr = mgr
    env.singletons["app.GameManager"] = Obj.new("app.GameManager", {}, { _CurrentChapter = 4, ["<IsSceneLoading>k__BackingField"] = false, RequestChapterJump = false,
        RequestPlayerChange = false, _GameEventMan = mgr })
    env.singletons["app.MenuManager"] = Obj.new("app.MenuManager", { isPlayingEvent = function() return false end })
    make_td("app.GameEventManager", { methods = {
        [EM_SIG] = { params = { "System.String", "via.Transform", "System.Boolean" }, call = function(self, obj, id, xf, flag)
            em.calls[#em.calls + 1] = { id = text_of(id), xf = xf, flag = flag }
            return Obj.new("app.GameEventManager.Handle", {})
        end },
    } })
    env.G.sdk.create_managed_string = function(t) return Obj.new("System.String", { ["ToString()"] = function() return t end }) end
    load_script(env)
    host_role_files(env, "join", "tcp")
    live(env, 1.5)
    return env
end
local function tick(env)
    env.check_override[STORY_BOX] = true
    env.check_override[FORCE_BOX] = true
    run_ui(env)
end
local function pay(id) return id .. "|5.00|0.00|5.00|6.00|1.00|4.00" end
local function hear(env, id, secs)
    push_msgs(env, { { 12, pay(id) } })
    live(env, secs or 0.5)
end
local function waited(env, secs) live(env, secs, 0.25) end -- the quiet times between two cutscenes (25 s one at a time, 20 s cooldown)
local function fdbg(env)
    env.ui_press["Hide them for 60 s"] = true
    run_ui(env)
    live(env, 2.3)
    env.ui_press["Show them now"] = true
    run_ui(env)
    return env.files["re7mp/debug.json"].health.story.force
end
local function own_start(env, id) -- my own game starts the scene (the hook on the game's requestEvent)
    local idobj = Obj.new("System.String", { ["ToString()"] = function() return id end })
    local xf = Obj.new("via.Transform", { get_Position = function() return vec(5, 0, 5) end })
    env.hooks["app.GameManager.requestEvent"]({ 0, Obj.new("app.GameManager", {}), idobj, xf })
    live(env, 0.5)
end
local function ids(em) local t = {} for _, c in ipairs(em.calls) do t[#t + 1] = c.id end return table.concat(t, ",") end


local function not_played(env)
    return fdbg(env).not_played_because or {}
end
local function why_has(env, needle)
    for k, v in pairs(not_played(env)) do if k:find(needle, 1, true) then return v end end
    return 0
end

-- (a) the cop at the window comes a few seconds after another scene played here for the other player: played (it used to wait 20 s between two forced scenes)
do
    local em = { settings = { "c01e05_00", "c01e06_00" } }
    local en = fworld(em)
    tick(en)
    hear(en, "c01e05_00")
    check(#em.calls == 1 and em.calls[1].id == "c01e05_00", "(12.29 timers) the first scene is played: " .. ids(em))
    waited(en, 8)
    hear(en, "c01e06_00")
    check(#em.calls == 2 and em.calls[2].id == "c01e06_00", "(12.29 timers) 8 s after the first the next one is played too (no 20 s between two): " .. ids(em))
    local fn = fdbg(en)
    check(fn.limits.between_two_s == 0 and fn.limits.quiet_after_any_event_s == 0, "(12.29 timers) the file lists both timers as 0: " .. tostring(fn.limits.between_two_s) .. " / " .. tostring(fn.limits.quiet_after_any_event_s))
    check(why_has(en, "s between two") == 0 and why_has(en, "one at a time") == 0, "(12.29 timers) ...and nothing was held back by either")
end

-- (b) my own game started an event 8 s ago: the other player's scene is played (it used to wait 25 s after ANY event here)
do
    local em = { settings = { "c01e04_00", "c01e06_00" } }
    local en = fworld(em)
    tick(en)
    own_start(en, "c01e04_00")
    waited(en, 8)
    hear(en, "c01e06_00")
    check(#em.calls == 1 and em.calls[1].id == "c01e06_00", "(12.29 timers) 8 s after an event of my own game's the other player's scene is played (no 25 s quiet): " .. ids(em))
end

-- (c) what still holds a scene back is the quiet check: right after my own event (a few seconds), and the sequence rules; the scene is not lost for good
do
    local em = { settings = { "c01e04_00", "c01e06_00" } }
    local en = fworld(em)
    tick(en)
    own_start(en, "c01e04_00")
    hear(en, "c01e06_00", 0.3)
    local held = #em.calls == 0
    check(held, "(12.29 timers) a scene heard 1 s after an event of my own game's is still held back by the quiet check: " .. ids(em))
    check(why_has(en, "not a quiet moment") >= 1 and why_has(en, "one at a time") == 0, "(12.29 timers) ...and the reason is the quiet check, not a timer")
    waited(en, 6)
    hear(en, "c01e06_00")
    check(#em.calls == 1, "(12.29 timers) ...and heard again 6 s later it is played: " .. ids(em))
end

-- 12.45: Mia's scene banks 1, 3 and 16 (not in any of her motbank files, loaded by the grapple prefabs) are picked by the clip number from the pak-data table, and swapped as the grapple changes
do
    local D = "Animation/Enemy/em2000/motlist/"
    local STAIRS, MOUNT, FINISH = D .. "Battle1/em2000Chapter1Battle1_ThrowStairs_EM.motlist", D .. "Battle1/em2000Chapter1Battle1_Mount_EM.motlist", D .. "Battle1/em2000Chapter1Battle1_Finish_EM.motlist"
    local env = clip_env("join", { name = "Em2000" })
    env.bank_clips = { [STAIRS] = { 0, 1, 2 }, [MOUNT] = { 1, 31, 41 }, [FINISH] = { 3, 10, 20 } }
    local function asked_for(bank)
        local n = 0
        for _, m in ipairs(env.sent14()) do if tostring(m):find("req|Em2000|" .. bank .. "|", 1, true) then n = n + 1 end end
        return n
    end
    env.host_says(1, 31, 12.5, 1.5) -- clip 31 is only in the Mount list
    check(ecount("setDynamicMotionBank 0 bank 1 ow true " .. MOUNT) == 1, "(12.45 scene) bank 1 clip 31 is added from the Mount list at once: " .. table.concat(ecalls, " | "))
    check(ecount("changeMotion 1 31") >= 1 and asked_for(1) == 0, "(12.45 scene) ...the host's clip plays on the copy and the host was not asked: asked " .. asked_for(1))
    env.host_says(1, 2, 12.5, 1.5) -- clip 2 is not in Mount: the grapple changed, so the list is swapped (ThrowStairs and KnifeRush both have it; the order breaks the tie)
    check(ecount("setDynamicMotionBank 1 bank 1 ow true " .. STAIRS) == 1, "(12.45 scene) bank 1 clip 2 swaps in the ThrowStairs list (a second bank object, not once per bank): " .. table.concat(ecalls, " | "))
    check(ecount("changeMotion 1 2") >= 1, "(12.45 scene) ...and clip 2 plays")
    env.host_says(3, 20, 12.5, 1.5)
    check(ecount("bank 3 ow true " .. FINISH) == 1, "(12.45 scene) bank 3 is the Finish list (the only one): " .. table.concat(ecalls, " | "))
    check(ecount("Gimmick") == 0, "(12.45 scene) the 12.44 guess (the other Mia body's Gimmick list) is never added")
    local r = env.report()
    check(r and r.counts and r.counts.scene_swaps == 3, "(12.45 scene) the file counts the three picks: " .. tostring(r and r.counts and r.counts.scene_swaps))
end

-- the label
do
    local fh = io.open("lua/re7mp.lua", "rb")
    local head = fh and fh:read(16384) or ""
    if fh then fh:close() end
    check(head:find('BUILD = "12.67"', 1, true) and head:find('ALPHA = "118"', 1, true) and head:find('RELEASE = "0.13"', 1, true), "(12.31) release 0.12, alpha 6, build 12.31")
end
