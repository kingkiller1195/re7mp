-- Checks of build 12.32 (release 0.12, alpha 9) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1232_file).
--   RE7MP_ONLY_1232=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- What the build changed in the hand-over (as the fake game answers; NOT seen in the real game). From the owner's 2 Dec notes and files:
--   1. "Sometimes when enemies get handed over they infinitely walk off and go back to normal when you go near them": an enemy the joiner runs that is further than RANGE + 4 m from the
--      JOINER is taken back by the host wherever the host is (the old rule needed the host to be nearer than the joiner, and a wanderer is nearer neither).
--   2. "Marguerite when on mias tape should be ran by the host": Em3100 is never offered while this game's player is not Ethan (CFG.who.in_other_scene); in Ethan's story the rules are as before.
-- (The helper block below is copied from lua_smoke_1221.lua: the same two stand-in games.)
local H = ...
local check, Obj, make_go, make_scene, vec = H.check, H.Obj, H.make_go, H.make_scene, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, bump_remote, log_has, messages_of_kind = H.run_frames, H.run_ui, H.bump_remote, H.log_has, H.messages_of_kind

local function comp_of(go, typename)
    for _, c in ipairs(go.m.get_Components().get_elements()) do
        if c._type == typename then return c end
    end
    return nil
end
local function live(env, secs)
    for _ = 1, math.floor(secs / 0.05 + 0.5) do
        run_frames(env, 0.05)
        bump_remote(env)
    end
end
local function health(env)
    run_frames(env, 1.2)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    run_frames(env, 0.6)
    return env.files["re7mp/debug.json"].health
end
local function world(role, setups, settings)
    local env = new_environment()
    build_world(env)
    for _, f in ipairs(setups or {}) do f(env) end
    if settings then env.files["re7mp/settings.json"] = settings end
    load_script(env)
    host_role_files(env, role, "tcp")
    for _ = 1, 30 do
        run_frames(env, 0.05)
        bump_remote(env)
    end
    return env
end
local function tick(env, label, on)
    env.check_override[label] = on
    run_ui(env)
    run_ui(env)
end

-- =============================================================================================
-- 1 + 2. a boss copy on the joiner (the world's Jack renamed Em3000, the pool's calls, a story number and the game's event list as in lua_smoke_1204.lua)
-- =============================================================================================
local function pool_setup(rec)
    return function(env)
        local dc = comp_of(env.jack, "app.Em2000.Em2000DamageController")
        local st = comp_of(env.jack, "app.Em2000Status")
        env.pool_name = rec.name or "Em2000"
        if rec.name then env.jack.m.get_Name = function() return rec.name end end
        rec.dc, rec.st, rec.hi = dc, st, dc.f.HealthInfo
        rec.set, rec.hits, rec.dead = {}, {}, false
        rec.max = rec.max or 1000
        dc.m.get_maxHealth = function() return rec.max end
        dc.m["setHealth(System.Single, System.Single)"] = function(_, hp, mx) rec.set[#rec.set + 1] = { hp, mx } rec.hi.f._CurrentHealth = hp end
        dc.m.newFakeDamageInfo = function(_, dmg) return Obj.new("app.DamageInfo", {}, { dmg = dmg }) end
        dc.m.addManualDamage = function(_, info) rec.hits[#rec.hits + 1] = info.f.dmg return Obj.new("app.DamageRecord", {}) end
        st.m.get_IsDead = function() return rec.dead end
    end
end
local function flow_setup(flow)
    return function(env)
        local flow_go = make_go("c03_1_MainFlow", vec(0, 0, 0), {})
        local ctrl = Obj.new("app.GameFlowActiveControl", { get_GameObject = function() return flow_go end, hasState = function(_, n) return n % 100 == 0 and n <= 1200 end,
            ["sendNo(System.Int32)"] = function() end }, { FlowEndNo = 1200 })
        local entry = Obj.new("Entry", {}, { key = 0x9fb77189, value = ctrl })
        local dict = Obj.new("System.Collections.Generic.Dictionary", {}, { _entries = { get_elements = function() return { entry } end }, _count = 1 })
        env.singletons["app.GameFlowFsmManager"] = Obj.new("app.GameFlowFsmManager", {
            ["getProgressiveNo(System.UInt32)"] = function() local n = flow.num return Obj.new("via.userdata.Variable", { get_CastS32 = function() return n end, get_S32 = function() return n end }) end,
            ["setProgressiveNo(System.UInt32, System.Int32)"] = function() end }, { Flows = dict })
    end
end
local function game_setup(st)
    return function(env)
        st.n, st.playing = 0, true
        env.singletons["app.GameManager"] = Obj.new("app.GameManager", {}, { _CurrentChapter = 3, ["<IsSceneLoading>k__BackingField"] = false, RequestChapterJump = false, RequestPlayerChange = false,
            _GameEventMan = Obj.new("app.GameEventManager", {}, { RunningEventControllers = Obj.new("System.Collections.Generic.List`1<app.GameEventController>", { get_Count = function() return st.n end }) }) })
        env.singletons["app.MenuManager"] = Obj.new("app.MenuManager", { isPlayingEvent = function() return st.playing end })
    end
end
local function host_says(env, hp, max, flags, x, z)
    env.snap_n = (env.snap_n or 500) + 1
    env.files["re7mp_state_in.json"] = { seq = env.snap_n, n = env.snap_n,
        p = string.format("%s,%.2f,0.00,%.2f,0,0.7071,0,0.7071,%d,%d,2,3,4.0%s", env.pool_name or "Em2000", x or 5, z or 6, hp, flags or 1, max and (",%d"):format(max) or "") }
end
local function joiner(rec, story)
    local flow, st = { num = story }, {}
    local env = world("join", { pool_setup(rec), flow_setup(flow), game_setup(st) })
    env.combo_override["Enemy sync"] = 3
    run_ui(env)
    live(env, 1)
    return env, flow, st
end

do -- 1. the end of a boss's health (Jack in the garage fight, story 900: his health is written both ways)
    local rec = { name = "Em3000", max = 10000 }
    local env = joiner(rec, 900)
    host_says(env, 7000, 10000)
    live(env, 4)
    check(rec.hi.f._CurrentHealth == 7000, "(12.21 end) set-up: in the garage fight mine follows the host's 7000: " .. tostring(rec.hi.f._CurrentHealth))
    host_says(env, 0, 10000)
    live(env, 4)
    local n_set = #rec.set
    check(rec.hi.f._CurrentHealth == 7000 and rec.hi.f._CurrentHealth > 1, "(12.21 end) the host's Jack at 0: mine is NOT written down to 1 or 0, it keeps its own number: " .. tostring(rec.hi.f._CurrentHealth))
    live(env, 4)
    check(#rec.set == n_set and #rec.hits == 0, "(12.21 end) ...and nothing is written or hit while the host stays at 0: " .. (#rec.set - n_set) .. " more writes, " .. #rec.hits .. " hits")
    check(health(env).boss_pool.counts.boss_released == 1, "(12.21 end) ...counted once as released: " .. tostring(health(env).boss_pool.counts.boss_released))
    host_says(env, 4000, 10000) -- (the host's number is above its end again: followed again)
    live(env, 3)
    check(rec.hi.f._CurrentHealth == 4000, "(12.21 end) the host's number back above its end (a second phase): followed again: " .. tostring(rec.hi.f._CurrentHealth))
    -- Mia: her end is 1
    local mrec = { name = "Em2000", max = 1000 }
    local menv = joiner(mrec, 300)
    host_says(menv, 1, 1000)
    live(menv, 4)
    check(#mrec.set == 0 and health(menv).boss_pool.counts.boss_released == 1, "(12.21 end) a boss at the host's 1 (Mia's end) is released too, nothing written: " .. #mrec.set)
end

do -- 2. my game plays an event: my copy of a boss is not put on the host's
    local rec = { name = "Em3000", max = 10000 }
    local env, _, st = joiner(rec, 300)
    host_says(env, 7000, 10000, 1, 5, 6)
    live(env, 1.5)
    local p = env.jack.xf:call("get_Position")
    check(math.abs(p.x - 5) < 0.5 and math.abs(p.z - 6) < 0.5, "(12.21 event) set-up: with no event my copy of the boss is put on the host's: " .. string.format("%.2f, %.2f", p.x, p.z))
    st.n = 1 -- my game starts an event
    live(env, 0.5)
    host_says(env, 7000, 10000, 1, 9, 2)
    live(env, 1.5)
    p = env.jack.xf:call("get_Position")
    check(math.abs(p.x - 9) > 1 and math.abs(p.z - 2) > 1, "(12.21 event) my game plays an event: my copy of the boss is NOT moved onto the host's new place: " .. string.format("%.2f, %.2f", p.x, p.z))
    check(log_has(env, "my game plays an event"), "(12.21 event) ...and the journal says so")
    st.n = 0 -- the event is over; a cutscene-ended pause (4 s) first
    live(env, 6)
    host_says(env, 7000, 10000, 1, 9, 2)
    live(env, 1.5)
    p = env.jack.xf:call("get_Position")
    check(math.abs(p.x - 9) < 0.5 and math.abs(p.z - 2) < 0.5, "(12.21 event) ...after the event (and the pause after it) the copy is driven again: " .. string.format("%.2f, %.2f", p.x, p.z))
end

-- =============================================================================================
-- 3 + 4. the hand-over with two enemies: a host and a joiner side by side (the messages are carried across by hand, as re7mp.exe does)
-- =============================================================================================
local BOX_OWN = "EXPERIMENTAL, BOTH players tick it (mode 3 on both): the enemy goes to the player who is clearly nearer, and that player's game runs it (its AI targets them for real). Bosses stay "
local function find_label(env, prefix)
    for label in pairs(env.seen_checks or {}) do
        if label:sub(1, #prefix) == prefix then return label end
    end
    return nil
end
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
local function stand(host, join, hx, hz, jx, jz)
    host.camera_pos = vec(hx, 1.6, hz)
    join.camera_pos = vec(jx, 1.6, jz)
    local a, b = host.files["re7mp_in.json"], join.files["re7mp_in.json"]
    a.x, a.y, a.z = jx, 1.6, jz
    b.x, b.y, b.z = hx, 1.6, hz
end
-- recs = { { name, x, z, ... }, ... }: fresh ordinary enemies (the pool's calls, a think component, a death flag) in the world's scene
local function enemies_setup(recs)
    return function(env)
        local objs = { env.player }
        for _, rec in ipairs(recs) do
            local mx = rec.max or 1000
            local hi = Obj.new("app.HealthInfo", {}, { _CurrentHealth = mx, _MaxHealth = mx })
            local dc = Obj.new("app.Em2000.Em2000DamageController", {}, { ["<defaultMaxHealth>k__BackingField"] = mx, HealthInfo = hi })
            local st = Obj.new("app.Em2000Status", {}, { ["<isStarted>k__BackingField"] = true, _AngerRate = 180 })
            local think = Obj.new("app.Em2000Think", {}, { _Mode = 1 })
            local save = Obj.new("app.EnemySave", {}, { _Alive = true })
            local layer = Obj.new("via.motion.TreeLayer", { get_MotionBankID = function() return 7 end, get_MotionID = function() return 123 end, get_Frame = function() return 12.5 end })
            local mot = Obj.new("via.motion.Motion", { getLayer = function() return layer end })
            local go = make_go(rec.name, vec(rec.x, 0, rec.z), { st, dc, think, save, mot })
            rec.go, rec.hi, rec.dc = go, hi, dc
            rec.set, rec.hits, rec.dead, rec.think_log = {}, {}, false, {}
            dc.m.get_maxHealth = function() return mx end
            dc.m["setHealth(System.Single, System.Single)"] = function(_, hp, m2) rec.set[#rec.set + 1] = { hp, m2 } hi.f._CurrentHealth = hp end
            dc.m.newFakeDamageInfo = function(_, dmg) return Obj.new("app.DamageInfo", {}, { dmg = dmg }) end
            dc.m.addManualDamage = function(_, info)
                rec.hits[#rec.hits + 1] = info.f.dmg
                if rec.real_damage then hi.f._CurrentHealth = math.max(1, hi.f._CurrentHealth - info.f.dmg) end
                if rec.dies_on and #rec.hits >= rec.dies_on then rec.dead = true hi.f._CurrentHealth = 0 end
                return Obj.new("app.DamageRecord", {})
            end
            st.m.get_IsDead = function() return rec.dead end
            think.m.set_Enabled = function(_, on) rec.think_on = on rec.think_log[#rec.think_log + 1] = on end
            think.m.get_Target = function() return rec.target end
            objs[#objs + 1] = go
        end
        env.scene = make_scene(objs)
    end
end
local function pair(hrecs, jrecs, hx, hz, jx, jz)
    local host = world("host", { enemies_setup(hrecs) })
    local join = world("join", { enemies_setup(jrecs) })
    stand(host, join, hx, hz, jx, jz)
    host.combo_override["Enemy sync"] = 3
    join.combo_override["Enemy sync"] = 3
    run_ui(host)
    run_ui(join)
    local label = find_label(host, "EXPERIMENTAL, BOTH players tick it")
    check(label ~= nil, "(12.21 split) set-up: the hand-over box is in the panel")
    if label then tick(host, label, true) tick(join, label, true) end
    return host, join
end
local function two(ax, az, bx, bz)
    return { { name = "Em4100", x = ax, z = az, real_damage = true }, { name = "Em4200", x = bx, z = bz, real_damage = true } }
end

local function pair_with(hrecs, jrecs, hx, hz, jx, jz, host_extra)
    local host = world("host", { enemies_setup(hrecs), host_extra })
    local join = world("join", { enemies_setup(jrecs) })
    stand(host, join, hx, hz, jx, jz)
    host.combo_override["Enemy sync"] = 3
    join.combo_override["Enemy sync"] = 3
    run_ui(host)
    run_ui(join)
    local label = find_label(host, "EXPERIMENTAL, BOTH players tick it")
    check(label ~= nil, "(12.32) set-up: the hand-over box is in the panel")
    if label then tick(host, label, true) tick(join, label, true) end
    return host, join
end

do -- 1. an enemy the joiner runs walks 70 m away from the joiner (and 95 m from the host): the host takes it back although it is not nearer
    local hr = { { name = "Em4100", x = 20, z = 0, real_damage = true } }
    local jr = { { name = "Em4100", x = 20, z = 0, real_damage = true } }
    local host, join = pair_with(hr, jr, 0, 0, 25, 0)
    step(host, join, 7)
    local hh = health(host).enemy_handover
    check(hh and hh.counts.accepted == 1, "(12.32 walk-off) set-up: the joiner runs the enemy (accepted " .. tostring(hh and hh.counts.accepted) .. ")")
    local xf = jr[1].go.m.get_Transform()
    xf.m.set_Position(xf, vec(95, 0, 0))
    step(host, join, 9)
    hh = health(host).enemy_handover
    check(hh and hh.counts.walked_off and hh.counts.walked_off >= 1, "(12.32 walk-off) an enemy 70 m from the joiner is taken back although the host is not nearer: walked_off=" .. tostring(hh and hh.counts.walked_off))
    local why_ok = false
    for k in pairs(hh and hh.why_taken_back or {}) do if k:find("walked away from the joiner", 1, true) then why_ok = true end end
    check(why_ok, "(12.32 walk-off) ...and the reason is written down: " .. tostring(hh and hh.why_taken_back and next(hh.why_taken_back)))
    check(hh and hh.counts.taken_back >= 1, "(12.32 walk-off) ...and counted as taken back")
    check(not log_has(host, "script error") and not log_has(join, "script error"), "(12.32 walk-off) no script error")
end

do -- 2. Marguerite (Em3100) near the joiner: handed over in Ethan's story, kept by the host while the host's player is somebody else (a tape)
    local function run(player_name)
        local hr = { { name = "Em3100", x = 20, z = 0, real_damage = true } }
        local jr = { { name = "Em3100", x = 20, z = 0, real_damage = true } }
        local extra = player_name and function(env) env.player.m.get_Name = function() return player_name end end or nil
        local host, join = pair_with(hr, jr, 0, 0, 25, 0, extra)
        step(host, join, 9)
        return health(host).enemy_handover
    end
    local hh = run(nil)
    check(hh and hh.counts.offered >= 1 and (hh.counts.kept_by_host or 0) == 0, "(12.32 Marguerite) in Ethan's story she is offered like any enemy: offered " .. tostring(hh and hh.counts.offered) .. ", kept " .. tostring(hh and hh.counts.kept_by_host))
    hh = run("Pl2000")
    check(hh and hh.counts.offered == 0, "(12.32 Marguerite) on a tape (the player is not Ethan) she is NOT offered: offered " .. tostring(hh and hh.counts.offered))
    check(hh and (hh.counts.kept_by_host or 0) >= 1, "(12.32 Marguerite) ...and the host's rule says why: kept_by_host=" .. tostring(hh and hh.counts.kept_by_host))
end
