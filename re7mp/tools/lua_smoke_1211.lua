-- Checks of build 12.11 (release 0.12, alpha 3) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1211_file).
--   RE7MP_ONLY_1211=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- What the build added (all of it AS THE FAKE GAME ANSWERS; nothing here has been seen in the real game):
--   1. BUTTON SYNC (kind 26): a press (InteractSuccessCount going up) of a button is told; a press told by the other player is made here (successInteract) when my player is near, once, not told back.
--   2. END-STATE AI OFF: Eveline (Em8900) at 160 of 1000 and the boathouse Jack (Em8100): the copy keeps its AI off when the host parks it (the 12.7 give-back is held).
--   3. THE EYES: nothing from the pool is written into Em8100 / Em8000 (even with the boss box ticked).
--   4. THE HAND-OVER FOR MOLDED: the host offers a Molded body, takes its brain off and warps it onto the joiner's; the joiner accepts, its copy gets its brain back.
--   5. ENEMIES WITH AN ODD DAMAGE CONTROLLER (Em3400 ...): found by the base class app.DamageController.
--   Not run here: the exact Eveline / Jack numbers beyond the ones below, the quiet-moment holds, and anything that needs the real game.
local H = ...
local check, Obj, make_td, make_go, make_scene, vec = H.check, H.Obj, H.make_td, H.make_go, H.make_scene, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, ui_has, texts_have, log_has, calls_have = H.run_frames, H.run_ui, H.ui_has, H.texts_have, H.log_has, H.calls_have
local messages_of_kind, push_msgs, bump_remote = H.messages_of_kind, H.push_msgs, H.bump_remote
local BOX_MOLD = "EXPERIMENTAL: bring out the host's Molded in my game too and move those real bodies onto theirs (not remembered; the game may close: it is switched off after a crash)##moldedcopies"
local BOX_BOSS = "The pool also writes the host's health into my copy of a BOSS (Mia, Jack ...; lowered only, never during a cutscene, never a damage call; on by default with enemy sync; remembered)##poolbosses"
local BOX_OWN = "EXPERIMENTAL, BOTH players tick it (mode 3 on both): the enemy goes to the player who is clearly nearer, and that player's game runs it (its AI targets them for real). Bosses, the Molded and the ordinary enemies can be handed over (two boxes below). Not remembered##handover"
local BOX_AI = "Also switch off their AI (riskier; they stop fighting the host's positions)"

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
local function tick(env, label, on)
    env.check_override[label] = on
    run_ui(env)
    run_ui(env)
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

local function comp_of(go, typename)
    for _, c in ipairs(go.m.get_Components().get_elements()) do
        if c._type == typename then return c end
    end
    return nil
end
local function enemy_setup(rec)
    return function(env)
        local go = env.jack
        env.scene = make_scene({ env.player, go }) -- (only this enemy: the others of the world are not part of these checks)
        local dc = comp_of(go, "app.Em2000.Em2000DamageController")
        local st = comp_of(go, "app.Em2000Status")
        local think = comp_of(go, "app.Em2000Think")
        go.m.get_Name = function() return rec.name or "Em4100" end
        rec.go, rec.dc, rec.st, rec.hi, rec.think = go, dc, st, dc.f.HealthInfo, think
        rec.set, rec.hits, rec.dead, rec.think_log = {}, {}, false, {}
        rec.max = rec.max or 1000
        dc.m.get_maxHealth = function() return rec.max end
        dc.m["setHealth(System.Single, System.Single)"] = function(_, hp, mx) rec.set[#rec.set + 1] = { hp, mx } rec.hi.f._CurrentHealth = hp end
        dc.m.newFakeDamageInfo = function(_, dmg) return Obj.new("app.DamageInfo", {}, { dmg = dmg }) end
        dc.m.addManualDamage = function(_, info)
            rec.hits[#rec.hits + 1] = info.f.dmg
            if rec.real_damage then rec.hi.f._CurrentHealth = math.max(1, rec.hi.f._CurrentHealth - info.f.dmg) end
            if rec.dies_on and #rec.hits >= rec.dies_on then rec.dead = true rec.hi.f._CurrentHealth = 0 end
            return Obj.new("app.DamageRecord", {})
        end
        st.m.get_IsDead = function() return rec.dead end
        think.m.set_Enabled = function(_, on) rec.think_on = on rec.think_log[#rec.think_log + 1] = on end
        think.m.get_Target = function() return rec.target end
        go.xf:call("set_Position", vec(rec.x or 20, 0, rec.z or 0))
    end
end

local function pos_of(rec)
    local p = rec.go.xf:call("get_Position")
    return p.x, p.z
end

-- 3. the hand-over: a host and a joiner, two games side by side. Messages and the state file are carried across by hand, as re7mp.exe does.
local function deliver(to, k, p)
    to.msg_n = (to.msg_n or 0) + 1
    to.inbox = to.inbox or {}
    to.inbox[#to.inbox + 1] = { n = to.msg_n, id = to.msg_n, k = k, p = p }
    to.files["re7mp_msg_in.json"] = { epoch = 1, msgs = to.inbox }
end

local function relay(from, to)
    local out = from.files["re7mp_msg_out.json"]
    for _, m in ipairs(out and out.msgs or {}) do
        if m.id > (from.relayed or 0) then
            from.relayed = m.id
            from.sent_log = from.sent_log or {}
            from.sent_log[#from.sent_log + 1] = tostring(m.k) .. ":" .. tostring(m.p)
            deliver(to, m.k, m.p)
        end
    end
    local s = from.files["re7mp_state_out.json"]
    if s and s.seq ~= from.relayed_state then
        from.relayed_state = s.seq
        to.files["re7mp_state_in.json"] = { seq = s.seq, n = s.seq, p = s.p }
    end
end

local function step(a, b, secs)
    for _ = 1, math.floor(secs / 0.05 + 0.5) do
        run_frames(a, 0.05)
        run_frames(b, 0.05)
        bump_remote(a)
        bump_remote(b)
        relay(a, b)
        relay(b, a)
    end
end

local function sent_has(env, prefix)
    for _, m in ipairs(env.sent_log or {}) do
        if m:find(prefix, 1, true) == 1 then return true end
    end
    return false
end

-- positions: where each player stands (their own camera, and where the other game sees them)
local function stand(host, join, hx, hz, jx, jz)
    host.camera_pos = vec(hx, 1.6, hz)
    join.camera_pos = vec(jx, 1.6, jz)
    local a, b = host.files["re7mp_in.json"], join.files["re7mp_in.json"]
    a.x, a.y, a.z = jx, 1.6, jz
    b.x, b.y, b.z = hx, 1.6, hz
end

local function pair(hrec, jrec, opts)
    opts = opts or {}
    local host = world("host", enemy_setup(hrec))
    local join = world("join", enemy_setup(jrec))
    if opts.far then stand(host, join, 19, 0, -30, 0) else stand(host, join, 0, 0, 18, 0) end
    host.combo_override["Enemy sync"] = 3
    join.combo_override["Enemy sync"] = 3
    run_ui(host)
    run_ui(join)
    join.check_override[BOX_AI] = true
    run_ui(join)
    if not opts.host_off then tick(host, BOX_OWN, true) end
    if not opts.join_off then tick(join, BOX_OWN, true) end
    return host, join
end
local function molded_world(role, specs, opts)
    opts = opts or {}
    local env = new_environment()
    build_world(env)
    local W = { bodies = {}, points = {}, warps = {}, changes = {}, asked = {}, think = {}, fsm = {}, hits = {}, dmgs = {}, draws = {}, specs = specs }
    -- the game's loading flags (the script holds everything still while one is true)
    W.gm = Obj.new("app.GameManager", {}, { _CurrentChapter = 0, ["<IsSceneLoading>k__BackingField"] = false, RequestChapterJump = false, RequestPlayerChange = false })
    env.singletons["app.GameManager"] = W.gm
    make_td("app.Em4000Status", { fields = { { "<isStarted>k__BackingField", "System.Boolean" } } })
    make_td("app.Em4000.Em4000DamageController", { fields = { { "HealthInfo", "app.HealthInfo" } } })
    local layer_def = { overloads = { changeMotion = { { params = { "System.UInt32", "System.UInt32", "System.Single", "System.Single", "via.motion.InterpolationMode", "via.motion.InterpolationCurve" },
        call = function(_, layer, bank, mid, frame, blend, mode, curve)
            if W.change_fails then error("fake: changeMotion refused") end
            W.changes[#W.changes + 1] = string.format("%d/%d@%.1f", bank, mid, frame)
            layer.bank, layer.mid, layer.frame = bank, mid, frame
        end } } } }
    make_td("via.motion.TreeLayer", layer_def)
    make_td("via.motion.MotionInfo")
    W.pool = make_go("MoldedPool", vec(0, 0, 0), {})
    local function new_body(spec, i)
        local hi = Obj.new("app.HealthInfo", {}, { _CurrentHealth = spec.hp or 200, _MaxHealth = spec.max or 200 })
        local B = { spec = spec, hi = hi, pooled = spec.pooled ~= false, update = spec.awake ~= false, update_self = spec.awake ~= false, draw_self = spec.awake ~= false, dead = spec.dead == true,
            hits = 0, fsm_on = true, think_off = false }
        local dc = Obj.new("app.Em4000.Em4000DamageController", {
            get_isDead = function() return B.dead end, get_maxHealth = function() return hi.f._MaxHealth end,
            newFakeDamageInfo = function(_, dmg) W.dmgs[#W.dmgs + 1] = dmg return Obj.new("app.DamageInfo", {}, { dmg = dmg }) end,
            addManualDamage = function(_, info)
                B.hits = B.hits + 1
                W.hits[#W.hits + 1] = i
                if spec.dies_on and B.hits >= spec.dies_on then B.dead = true hi.f._CurrentHealth = 0 end
                return Obj.new("app.DamageRecord", {})
            end }, { HealthInfo = hi })
        local layer = Obj.new("via.motion.TreeLayer", {
            get_MotionBankID = function() return B.layer.bank end, get_MotionID = function() return B.layer.mid end,
            get_Frame = function() W.frame_reads = (W.frame_reads or 0) + 1 return B.layer.frame end,
            set_Frame = function(_, f) B.layer.frame = f end })
        layer.bank, layer.mid, layer.frame = 0, 0, 0
        B.layer = layer
        local motion = Obj.new("via.motion.Motion", { getLayer = function() return layer end,
            ["getMotionInfo(System.UInt32, System.UInt32, via.motion.MotionInfo)"] = function(_, bank, mid) return not (spec.missing_clips and spec.missing_clips[bank .. "/" .. mid]) end })
        local fsm = Obj.new("via.motion.MotionFsm", { set_Enabled = function(_, on) B.fsm_on = on W.fsm[#W.fsm + 1] = i .. ":" .. tostring(on) end })
        local order = Obj.new("app.Em4000Order", {
            requestThinkOff = function(_, who) B.think_off = true W.think[#W.think + 1] = i .. ":off:" .. tostring(who) end,
            requestThinkOn = function(_, who) B.think_off = false W.think[#W.think + 1] = i .. ":on:" .. tostring(who) end })
        local comps = { Obj.new("app.Em4000Status", {}, { ["<isStarted>k__BackingField"] = true }), dc, motion, fsm, order }
        if not spec.no_movement then
            local mc = Obj.new("app.MovementController", { ["warp(via.vec3, via.Quaternion)"] = function(_, p, q)
                if spec.warp_fails then error("fake: warp refused") end
                W.warps[#W.warps + 1] = { i = i, x = p.x, y = p.y, z = p.z, qw = q.w, qy = q.y }
                B.go.xf.m.set_Position(B.go.xf, p)
            end })
            comps[#comps + 1] = mc
        end
        local mesh = Obj.new("via.render.Mesh", { get_Enabled = function() return B.mesh_on ~= false end, set_Enabled = function(_, v) B.mesh_on = v end,
            get_DrawDefault = function() return true end, set_DrawDefault = function() end })
        comps[#comps + 1] = mesh
        local go = make_go("Em4000", spec.pos or vec(10, 0, 10), comps)
        B.go = go
        go.m.get_Update = function() return B.update end
        go.m.get_UpdateSelf = function() return B.update_self end
        go.m.set_UpdateSelf = function(_, v) B.update_self, B.update = v, v W.draws[#W.draws + 1] = i .. ":update:" .. tostring(v) end
        go.m.get_DrawSelf = function() return B.draw_self end
        go.m.set_DrawSelf = function(_, v) B.draw_self = v W.draws[#W.draws + 1] = i .. ":draw:" .. tostring(v) end
        go.xf.m.get_Parent = function() return B.pooled and W.pool.xf or nil end
        go.xf.m.set_Parent = function(_, p) B.pooled = p ~= nil W.draws[#W.draws + 1] = i .. ":parent:" .. (p and "pool" or "none") end
        go.m.set_Update = nil
        W.bodies[i] = B
        return B
    end
    W.new_body = new_body
    for i, spec in ipairs(specs) do
        local guid = Obj.new("System.Guid", {}, { mData1 = spec.guid[1], mData2 = spec.guid[2] })
        local fields = { MyGUID = guid, IsSpawned = spec.spawned == true }
        if not spec.nobody then fields.EnemyInstance = new_body(spec, i).go end
        local sp = Obj.new("app.EnemySpawnInfo", {}, fields)
        W.points[i] = sp
    end
    H.weapons_by_type["app.EnemySpawnInfo"] = W.points -- (a table shared by every world: each block that follows sets its own, or clears it)
    env.singletons["app.EnemyGeneratorManager"] = Obj.new("app.EnemyGeneratorManager", {
        -- the three-argument form raised c0000005 for the other mod: this fake only notes that it was called (the script must never call it)
        ["requestSpawn(app.EnemySpawnInfo, System.Boolean, System.Int32)"] = function() W.three_arg = true end,
        ["requestSpawn(app.EnemySpawnInfo, System.Int32)"] = function(_, s, n)
            local idx
            for i, p in ipairs(W.points) do if p == s then idx = i end end
            W.asked[#W.asked + 1] = { point = idx, arg = n }
            local spec = W.specs[idx]
            if spec and spec.spawn_on_ask and s.f.EnemyInstance == nil then
                s.f.EnemyInstance = new_body({ guid = spec.guid, pos = spec.pos, awake = true, pooled = true, hp = spec.hp, max = spec.max, dies_on = spec.dies_on }, idx).go
                s.f.IsSpawned = true
            end
        end })
    env.scene = make_scene(env.scene_objects)
    if opts.settings then env.files["re7mp/settings.json"] = opts.settings end
    if opts.before_load then opts.before_load(env, W) end
    load_script(env)
    host_role_files(env, role, "tcp")
    -- a MotionInfo the script can hand to getMotionInfo (the fake game makes no such object by itself)
    local real_create = env.G.sdk.create_instance
    env.G.sdk.create_instance = function(name, simplified)
        if name == "via.motion.MotionInfo" then local i = Obj.new(name, {}) i.add_ref = function(self) return self end return i end
        return real_create(name, simplified)
    end
    for _ = 1, 30 do run_frames(env, 0.05) bump_remote(env) end
    if role == "join" then
        env.combo_override["Enemy sync"] = opts.mode or 3
        run_ui(env)
        if opts.on ~= false then
            env.check_override[BOX_MOLD] = true
            run_ui(env)
        end
    end
    return env, W
end

-- what the host says, to a joiner: the entries (a full wire entry each), re-sent four times a second with a new sequence number so the data stays fresh
local function ment(name, x, z, o)
    o = o or {}
    return string.format("%s,%.2f,%.2f,%.2f,0,0.7071,0,0.7071,%d,%d,%d,%d,%.1f,%d", name, x, o.y or 0, z, o.hp or 150, o.flags or 1, o.bank or 7, o.motion or 123, o.frame or 12.5, o.max or 200)
end
local function mfeed(env, list)
    env.mfeed = list
    env.snap_n = (env.snap_n or 500) + 1
    env.files["re7mp_state_in.json"] = { seq = env.snap_n, n = env.snap_n, p = table.concat(list, ";") }
end
local function mlive(env, secs)
    for i = 1, math.floor(secs / 0.05 + 0.5) do
        if env.mfeed and i % 4 == 1 then mfeed(env, env.mfeed) end
        run_frames(env, 0.05)
        bump_remote(env)
    end
end


-- =============================================================================================
-- 1. button sync (kind 26)
-- =============================================================================================
local BTN = "sm1874_ShipElevatorControlPanel01A_Push"
local KEY = BTN .. "<@2.0,0.4,1.0" -- (the key: the object's name, "<", its parent's name (none), "@" and its place)

-- buttons: an app.InteractSendFsm each, with a press count the test sets and a successInteract that raises it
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

do
    local env = world("host", button_setup({
        { name = BTN, x = 2, z = 1 },
        { name = "sm0900_ItemBox_Push_Lock", x = 1, z = 1 }, -- an item box: skipped by name
        { name = "sm0001_Table01A", x = 1, z = 2 },          -- not a button by its name
    }))
    env.camera_pos = vec(0, 1.6, 0)
    live(env, 4)
    local d = health(env).button_sync
    check(d and d.counts.tracked == 1 and d.counts.skipped_name == 2 and #d.skipped_by_name == 2, "(12.11 button) one button is known, the item box and the table are skipped by name: "
        .. tostring(d and d.counts.tracked) .. " / " .. tostring(d and d.counts.skipped_name))
    check(d and d.count_field_that_answered == "InteractSuccessCount", "(12.11 button) the count is read from InteractSuccessCount")
    check(#messages_of_kind(env, 26) == 0, "(12.11 button) nothing is told before a press: " .. #messages_of_kind(env, 26))
    env.buttons[1].c.f.InteractSuccessCount = 1
    live(env, 1.5)
    local m = messages_of_kind(env, 26)
    check(#m == 1 and m[1]:find("p||1|" .. KEY, 1, true) == 1, "(12.11 button) a press is told once, with its count and its key: " .. #m .. " " .. tostring(m[1]))
    live(env, 3)
    check(#messages_of_kind(env, 26) == 1, "(12.11 button) ...and not told again while the count stays: " .. #messages_of_kind(env, 26))
    check(env.buttons[1].presses == 0, "(12.11 button) my own press is not pressed again here")
    check(not log_has(env, "script error"), "(12.11 button) no script error")
end

for _, role in ipairs({ "join", "host" }) do
    local env = world(role, button_setup({ { name = BTN, x = 2, z = 1 } }))
    env.camera_pos = vec(0, 1.6, 0)
    live(env, 3)
    push_msgs(env, { { 26, "p||1|" .. KEY } })
    live(env, 3)
    check(env.buttons[1].presses == 1, "(12.11 button/" .. role .. ") the other player's press is made here once: " .. env.buttons[1].presses)
    live(env, 4)
    check(#messages_of_kind(env, 26) == 0 and env.buttons[1].presses == 1, "(12.11 button/" .. role .. ") ...and it is not told back, nor pressed again: " .. #messages_of_kind(env, 26))
    local d = health(env).button_sync
    check(d and d.counts.heard == 1 and d.counts.applied == 1 and d.counts.told == 0, "(12.11 button/" .. role .. ") the debug file: heard 1, pressed 1, told 0: " .. tostring(d and d.counts.heard) .. " "
        .. tostring(d and d.counts.applied) .. " " .. tostring(d and d.counts.told))
    check(not log_has(env, "script error"), "(12.11 button/" .. role .. ") no script error")
end

do -- far away: the press waits until my player is near the button
    local env = world("join", button_setup({ { name = BTN, x = 2, z = 1 } }))
    env.camera_pos = vec(50, 1.6, 0)
    live(env, 3)
    push_msgs(env, { { 26, "p||1|" .. KEY } })
    live(env, 3)
    local d = health(env).button_sync
    check(env.buttons[1].presses == 0 and d.counts.too_far > 0, "(12.11 button) far from the button nothing is pressed (my player would be walked to it): " .. env.buttons[1].presses)
    env.camera_pos = vec(0, 1.6, 0)
    live(env, 3)
    check(env.buttons[1].presses == 1, "(12.11 button) ...and it is pressed when my player comes near: " .. env.buttons[1].presses)
end

do -- already pressed here: not pressed again
    local env = world("join", button_setup({ { name = BTN, x = 2, z = 1, count = 1 } }))
    env.camera_pos = vec(0, 1.6, 0)
    live(env, 3)
    push_msgs(env, { { 26, "p||1|" .. KEY } })
    live(env, 3)
    local d = health(env).button_sync
    check(env.buttons[1].presses == 0 and d.counts.already == 1, "(12.11 button) a button pressed here already is not pressed again: " .. env.buttons[1].presses)
end

-- =============================================================================================
-- 2. the end of a boss fight: the AI of the copy stays off (Eveline at 160, the boathouse Jack), and the eyes
-- =============================================================================================
local function boss_pair(name, max, host_hp, join_hp)
    local hrec, jrec = { name = name, x = 20, z = 0, max = max, real_damage = true }, { name = name, x = 20, z = 0, max = max, real_damage = true }
    local host, join = pair(hrec, jrec, { host_off = true, join_off = true })
    hrec.hi.f._CurrentHealth, jrec.hi.f._CurrentHealth = host_hp, join_hp
    return host, join, hrec, jrec
end
local function ever_on(rec)
    for _, v in ipairs(rec.think_log) do if v == true then return true end end
    return false
end

do -- Eveline at 160 of 1000: parked by the host (her last cutscene): the copy keeps its AI off
    local host, join, hrec, jrec = boss_pair("Em8900", 1000, 150, 1000)
    step(host, join, 3)
    check(jrec.think_on == false, "(12.11 Eveline) (set-up) the copy's AI is off while it is put onto the host's")
    hrec.st.f["<isStarted>k__BackingField"] = false -- the host's Eveline is parked
    step(host, join, 9)
    check(not ever_on(jrec), "(12.11 Eveline) at 150 of 1000 and parked for 9 s the copy's AI is NOT given back (the 12.7 give-back waits 5 s): " .. tostring(jrec.think_on))
    local d = health(join).ai_off_at_the_end
    check(d and d.counts.ended == 1 and d.counts.give_back_held > 0 and d.bosses.Em8900 and d.bosses.Em8900.ended == true, "(12.11 Eveline) the debug file says the fight is at its end: " .. tostring(d and d.counts.ended)
        .. " / held " .. tostring(d and d.counts.give_back_held))
    check(not log_has(join, "script error"), "(12.11 Eveline) no script error")
end

do -- control: the same at 500 of 1000 is the old give-back (the AI comes back after 5 s)
    local host, join, hrec, jrec = boss_pair("Em8900", 1000, 500, 1000)
    step(host, join, 3)
    hrec.st.f["<isStarted>k__BackingField"] = false
    step(host, join, 9)
    check(jrec.think_on == true, "(12.11 Eveline) above 160 the 12.7 give-back still works (a copy the host stopped listing gets its AI back): " .. tostring(jrec.think_on))
    local d = health(join).ai_off_at_the_end
    check(d and d.counts.ended == 0, "(12.11 Eveline) ...and the fight is not 'ended': " .. tostring(d and d.counts.ended))
end

do -- the boathouse Jack: a quarter of his health (a guess from one fight); the eyes are read, the pool writes nothing
    local host, join, hrec, jrec = boss_pair("Em8100", 30000, 6980, 30000)
    tick(join, BOX_BOSS, true)
    step(host, join, 3)
    hrec.st.f["<isStarted>k__BackingField"] = false
    step(host, join, 9)
    check(not ever_on(jrec), "(12.11 Jack) at 6980 of 30000 and parked the copy's AI is not given back")
    check(#jrec.set == 0, "(12.11 Jack) the pool writes nothing into the eyes' boss, boss box ticked or not: " .. #jrec.set)
    local h = health(join)
    check(h.boss_pool.counts.eyes_skipped > 0, "(12.11 Jack) ...and counts it: " .. tostring(h.boss_pool.counts.eyes_skipped))
    check(h.boss_eyes and h.boss_eyes.counts.passes > 0 and h.boss_eyes.counts.errors == 0, "(12.11 Jack) the eye probe looked at him and had no error: " .. tostring(h.boss_eyes and h.boss_eyes.counts.passes))
    check(not log_has(join, "script error"), "(12.11 Jack) no script error")
end

do -- control: another boss with the boss box ticked IS written (so the check above means something)
    local host, join, hrec, jrec = boss_pair("Em8900", 1000, 800, 1000)
    tick(join, BOX_BOSS, true)
    step(host, join, 4)
    check(#jrec.set >= 1 and jrec.hi.f._CurrentHealth <= 800, "(12.11 Jack) control: a boss that is not judged by eyes gets the host's health with the box ticked: " .. #jrec.set .. " writes, health "
        .. tostring(jrec.hi.f._CurrentHealth))
end

-- =============================================================================================
-- 3. enemies with an odd damage controller (Em3400, Em3500 ...): found by the base class
-- =============================================================================================
do
    local env = world("host", function(e)
        make_td("app.Em3400Status", { fields = { { "<isStarted>k__BackingField", "System.Boolean" } } }) -- (after new_environment: it clears the fake types)
        make_td("app.Em3400.Em3400Damage", { is_a = { ["app.DamageController"] = true } })
        local comps = {}
        local go = make_go("Em3400", vec(20, 0, 0), comps)
        comps[1] = Obj.new("app.Em3400Status", {}, { ["<isStarted>k__BackingField"] = true })
        comps[2] = Obj.new("app.Em3400.Em3400Damage", { get_health = function() return 321 end, get_maxHealth = function() return 500 end, get_isDead = function() return false end }, {})
        e.scene = make_scene({ e.player, go })
    end)
    env.combo_override["Enemy sync"] = 3
    run_ui(env)
    live(env, 3)
    check(log_has(env, "health of Em3400 is read from app.Em3400.Em3400Damage.get_health()"), "(12.11 health) a controller whose class name does not end in DamageController is found by its base class")
    check(not log_has(env, "no health field found for Em3400"), "(12.11 health) ...so Em3400 is no longer 'no health field found'")
    check(not log_has(env, "script error"), "(12.11 health) no script error")
end

-- =============================================================================================
-- 4. the hand-over of a Molded (the joiner's side, then the host's side)
-- =============================================================================================
local MID = "3fa91c2e9b4d"
local MNAME = "Em4000_" .. MID
local function specs1() return { { guid = { 0x3fa91c2e, 0x9b4d }, pos = vec(10, 0, 10), hp = 150, max = 200 } } end
local function mhealth(env)
    mlive(env, 1.2)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    mlive(env, 0.6)
    return env.files["re7mp/debug.json"].health
end
local function sent20(env, text)
    for _, x in ipairs(messages_of_kind(env, 20)) do if x == text or (text:sub(-1) == "|" and x:sub(1, #text) == text) then return true end end
    return false
end

do -- JOINER: the host offers a Molded; its copy here gets its brain back and is no longer put onto the host's
    local env, W = molded_world("join", specs1())
    env.camera_pos = vec(12, 1.6, 10)
    tick(env, BOX_OWN, true)
    env.mfeed = { ment(MNAME, 10, 10, { hp = 150, max = 200 }) }
    mlive(env, 3)
    check(W.bodies[1].think_off == true and W.bodies[1].fsm_on == false, "(12.11 Molded/join) (set-up) my body of the Molded is the host's copy: its brain is off")
    push_msgs(env, { { 20, string.format("o|%s|10.00|10.00", MNAME) } })
    mlive(env, 1.5)
    check(sent20(env, "a|" .. MNAME .. "|ok"), "(12.11 Molded/join) the joiner accepts the offered Molded: " .. table.concat(messages_of_kind(env, 20), " ; "):sub(1, 160))
    check(W.bodies[1].think_off == false and W.bodies[1].fsm_on == true, "(12.11 Molded/join) ...its brain is back on (it runs the Molded for the host now)")
    local warps = #W.warps
    env.mfeed = { ment(MNAME, 30, 30, { hp = 150, max = 200 }) }
    mlive(env, 2)
    check(#W.warps == warps, "(12.11 Molded/join) ...and it is no longer put onto the host's: " .. warps .. " -> " .. #W.warps)
    local d = env.files["re7mp_state_out.json"]
    check(d and tostring(d.p):find(MNAME .. ",10.00", 1, true) ~= nil, "(12.11 Molded/join) ...and its state goes to the host in the host's own text: " .. tostring(d and d.p):sub(1, 80))
    local h = mhealth(env)
    check(h.enemy_handover.counts.accepted == 1 and h.enemy_handover.run_by_me_for_the_host[MNAME] ~= nil, "(12.11 Molded/join) the debug file lists it as run for the host")
    push_msgs(env, { { 20, "r|" .. MNAME } })
    env.mfeed = { ment(MNAME, 31, 31, { hp = 150, max = 200 }) }
    mlive(env, 3)
    check(W.bodies[1].think_off == true and #W.warps > warps, "(12.11 Molded/join) when the host takes it back the body is the host's copy again (brain off, put onto theirs): warps " .. warps .. " -> " .. #W.warps)
    check(not log_has(env, "script error"), "(12.11 Molded/join) no script error")
end

do -- JOINER: no copy of the Molded here yet: refused
    local env, W = molded_world("join", specs1(), { on = false }) -- (the Molded copies box is not ticked: this game has no copy)
    env.camera_pos = vec(12, 1.6, 10)
    tick(env, BOX_OWN, true)
    env.mfeed = { ment(MNAME, 10, 10, { hp = 150, max = 200 }) }
    mlive(env, 2)
    push_msgs(env, { { 20, string.format("o|%s|10.00|10.00", MNAME) } })
    mlive(env, 1.5)
    check(sent20(env, "a|" .. MNAME .. "|no|my body of it is not a copy of theirs yet"), "(12.11 Molded/join) with no copy here the offer is refused and says why: " .. table.concat(messages_of_kind(env, 20), " ; "):sub(1, 200))
end

do -- HOST: offers a Molded the joiner is clearly nearer to; takes its brain off when the joiner accepts; the body follows the joiner's; takes it back
    local env, W = molded_world("host", specs1())
    env.combo_override["Enemy sync"] = 3
    run_ui(env)
    env.camera_pos = vec(0, 1.6, 0)
    local rf = env.files["re7mp_in.json"]
    rf.x, rf.y, rf.z = 12, 1.6, 10
    tick(env, BOX_OWN, true)
    live(env, 4)
    check(sent20(env, "o|" .. MNAME .. "|"), "(12.11 Molded/host) the host offers the Molded the joiner is clearly nearer to: " .. table.concat(messages_of_kind(env, 20), " ; "):sub(1, 160))
    check(W.bodies[1].think_off == false and W.bodies[1].fsm_on == true, "(12.11 Molded/host) ...and touches nothing until the joiner answers")
    local sf = env.files["re7mp_state_in.json"]
    local seq0 = sf and sf.seq or 500
    push_msgs(env, { { 20, "a|" .. MNAME .. "|ok" } })
    live(env, 1)
    check(W.bodies[1].think_off == true and W.bodies[1].fsm_on == false and W.bodies[1].pooled == false, "(12.11 Molded/host) the joiner took it: its brain is off here and the body is out of its pool")
    env.files["re7mp_state_in.json"] = { seq = seq0 + 10, n = seq0 + 10, p = "T1.0;" .. ment(MNAME, 14, 12, { hp = 150, max = 200 }) }
    live(env, 1.5)
    local sent_p = tostring((env.files["re7mp_state_out.json"] or {}).p or "") -- (read now: the joiner's state is fed once here, and after 3 s without one the host takes the Molded back, as it should)
    local w = W.warps[#W.warps]
    check(w and math.abs(w.x - 14) < 0.6 and math.abs(w.z - 12) < 0.6, "(12.11 Molded/host) the body is moved (warp) to where the joiner's is: " .. (w and string.format("%.2f, %.2f", w.x, w.z) or "never"))
    local h = health(env)
    check(h.enemy_handover.counts.accepted == 1 and h.enemy_handover.counts.moved > 0 and h.enemy_handover.run_by_the_joiner[MNAME] ~= nil, "(12.11 Molded/host) the debug file lists it as run by the joiner: moved "
        .. tostring(h.enemy_handover.counts.moved))
    check(sent_p:find("Em3300", 1, true) ~= nil and not sent_p:find(MNAME, 1, true), "(12.11 Molded/host) the host no longer sends that Molded's snapshot (the other enemies still go): " .. sent_p:sub(1, 90))
    push_msgs(env, { { 20, "d|" .. MNAME .. "|lost it" } })
    live(env, 1)
    check(W.bodies[1].think_off == false and W.bodies[1].fsm_on == true, "(12.11 Molded/host) when the joiner lets it go the host's brain is back on")
    check(not log_has(env, "script error"), "(12.11 Molded/host) no script error")
end
