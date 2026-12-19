-- Checks of build 12.21 (release 0.12, alpha 4) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1221_file).
--   RE7MP_ONLY_1221=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- What the build changed (as the fake game answers; not seen in the real game). From the owner's 27 Nov files (12.20, host the other tester / joiner kingkiller1195):
--   1. BOSS END: a boss's health is not written any more once the host's number is at its last point (Jack 0, Mia 1); mine is left to my game; followed again if the host's rises.
--   2. BOSS EVENT: while MY game plays an event or a cutscene, my copy of a boss is not put on the host's boss and has its AI back (the guest-house Mia).
--   3. EVEN SPLIT: with two or more enemies the two players hold their numbers within one of each other, the nearer player gets each, the biggest gain first; faster margins.
--   4. KILLS of a handed-over enemy go both ways: the joiner's death finishes the host's body; the host's body dying first tells the joiner (kind 20, "x|name").
--   5. THE MESSAGE BACKLOG: what a game hears after a freeze is handled over the next frames (budget per frame), in order, none dropped.
--   6. THE POSE READ GAP: a machine where a read costs much reads the pose file less often.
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
            if rec.stale then -- (12.49) the game's own event left an entry in the think's ThinkOffOwners; only the Order's requestThinkOn(<that very object>) empties it
                local items = {}
                for i = 1, rec.stale do items[i] = Obj.new("app.GameEventActionController", {}, {}) end
                rec.stale_items = items
                think.f.ThinkOffOwners = { get_elements = function() return items end }
            end
            local save = Obj.new("app.EnemySave", {}, { _Alive = true })
            local layer = Obj.new("via.motion.TreeLayer", { get_MotionBankID = function() return 7 end, get_MotionID = function() return 123 end,
                get_Frame = function() if rec.frozen then return 12.5 end return (env.clock * 30) % 300 end }) -- (12.49) a living body's animation moves; rec.frozen = a body whose layer stands still
            local mot = Obj.new("via.motion.Motion", { getLayer = function() return layer end })
            local comps = { st, dc, think, save, mot }
            rec.order_calls = {}
            if rec.stale then comps[#comps + 1] = Obj.new("app." .. rec.name .. "Order", { requestThinkOn = function(_, arg) rec.order_calls[#rec.order_calls + 1] = arg end }, {}) end
            if rec.weapons then -- (12.48) the body's weapon manager: ManagedWeapons lists game objects that can be drawn (shown) and attached (have a parent)
                rec.wgo = {}
                local list = {}
                for _, w in ipairs(rec.weapons) do
                    local wg = make_go(w.name, vec(rec.x, 0, rec.z), {})
                    wg.draw = w.drawn == true
                    wg.m.get_DrawSelf = function() return wg.draw end
                    wg.m.set_DrawSelf = function(_, v) wg.draw = v end
                    local parent = w.attached and make_go("hand", vec(rec.x, 0, rec.z), {}) or nil
                    wg.xf.m.get_Parent = function() return parent and parent.xf or nil end
                    rec.wgo[w.name] = wg
                    list[#list + 1] = wg
                end
                comps[#comps + 1] = Obj.new("app.EquipManager", {}, { ManagedWeapons = { get_elements = function() return list end } })
            end
            local go = make_go(rec.name, vec(rec.x, 0, rec.z), comps)
            rec.go, rec.hi, rec.dc = go, hi, dc
            go.m.get_UpdateSelf = function() return not rec.asleep end -- (12.50) rec.asleep = the game put this body to sleep (UpdateSelf off)
            go.m.set_UpdateSelf = function(_, v) rec.update_set = v rec.asleep = not v rec.update_log = rec.update_log or {} rec.update_log[#rec.update_log + 1] = v end -- (12.52: false puts it to sleep again)
            rec.set, rec.hits, rec.dead, rec.think_log = {}, {}, false, {}
            dc.m.get_maxHealth = function() return mx end
            dc.m["setHealth(System.Single, System.Single)"] = function(_, hp, m2) rec.set[#rec.set + 1] = { hp, m2 } hi.f._CurrentHealth = hp end
            rec.dc_log = {}
            dc.m.set_Enabled = function(_, on) rec.dc_on = on rec.dc_log[#rec.dc_log + 1] = on end -- (12.48)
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

do -- 3a. two enemies, the joiner is clearly nearer to BOTH: one goes to the joiner (the one it gains most on), the other stays with the host
    local hr, jr = two(20, 0, 22, 5), two(20, 0, 22, 5) -- A: host 20 m, joiner 5 m (gain 15); B: host 22.6 m, joiner 5.8 m (gain 16.8)
    local host, join = pair(hr, jr, 0, 0, 25, 0)
    step(host, join, 7)
    local hh = health(host).enemy_handover
    check(hh and hh.counts.offered == 1, "(12.21 split) two enemies both nearer the joiner: only ONE is offered (the counts stay within one): " .. tostring(hh and hh.counts.offered))
    check(sent_has(host, "20:o|Em4200|"), "(12.21 split) ...the one the joiner gains most on goes first: " .. table.concat(host.sent_log or {}, " ; "):sub(1, 140))
    check(not sent_has(host, "20:o|Em4100|") and hr[1].think_on == nil, "(12.21 split) ...the other stays with the host, its AI untouched")
    step(host, join, 10)
    check(health(host).enemy_handover.counts.offered == 1 and health(host).enemy_handover.counts.accepted == 1, "(12.21 split) ...and it stays 1 and 1 (no second offer after 10 more seconds): " .. tostring(health(host).enemy_handover.counts.offered))
    check(not log_has(host, "script error") and not log_has(join, "script error"), "(12.21 split) no script error")
end

do -- 3b. two enemies near the host, the joiner not clearly nearer to either: the even split offers the one nearest the joiner
    local hr, jr = two(3, 0, -5, 2), two(3, 0, -5, 2) -- the joiner at 10: A host 3 m, joiner 7 m; B host 5.4 m, joiner 15 m
    local host, join = pair(hr, jr, 0, 0, 10, 0)
    step(host, join, 7)
    local hh = health(host).enemy_handover
    check(sent_has(host, "20:o|Em4100|"), "(12.21 split) two enemies near the host, none clearly nearer the joiner: the one nearest to the joiner is offered for an even split: " .. table.concat(host.sent_log or {}, " ; "):sub(1, 140))
    check(not sent_has(host, "20:o|Em4200|") and hh.counts.shared_out == 1, "(12.21 split) ...only that one, counted as an even split: " .. tostring(hh.counts.shared_out))
    check(hh.counts.accepted == 1 and hh.run_by_the_joiner.Em4100 ~= nil, "(12.21 split) ...the joiner takes it: " .. tostring(hh.counts.accepted))
    check(hr[1].think_on == false and jr[1].think_log[#jr[1].think_log] ~= false, "(12.21 split) ...the host's body is a puppet (AI off), the joiner's copy runs (AI not off)")
end

do -- 3c. a joiner so far away that neither enemy is within its reach: nothing is given
    local hr, jr = two(3, 0, -5, 2), two(3, 0, -5, 2)
    local host, join = pair(hr, jr, 0, 0, 60, 0)
    step(host, join, 7)
    check(health(host).enemy_handover.counts.offered == 0, "(12.21 split) a joiner 60 m away is given nothing, however uneven the split: " .. tostring(health(host).enemy_handover.counts.offered))
end

do -- 4a. the host's body of a handed-over enemy dies first: the joiner is told and finishes its own
    local hr, jr = { { name = "Em4100", x = 20, z = 0, real_damage = true, dies_on = 1 } }, { { name = "Em4100", x = 20, z = 0, real_damage = true, dies_on = 1 } }
    local host, join = pair(hr, jr, 0, 0, 25, 0)
    step(host, join, 6)
    check(hr[1].think_on == false and health(host).enemy_handover.counts.accepted == 1, "(12.21 kill) set-up: the joiner runs the enemy, the host's body is a puppet")
    hr[1].dead = true -- the host's body died by a path that shows no health drop (the other mod, a script): only the death flag says so
    step(host, join, 3)
    check(sent_has(host, "20:x|Em4100"), "(12.21 kill) the host's body died first: the joiner is told (x|Em4100): " .. table.concat(host.sent_log or {}, " ; "):sub(-100))
    check(jr[1].dead == true and #jr[1].hits >= 1, "(12.21 kill) ...and the joiner finishes its own with the game's damage call: " .. #jr[1].hits)
    check(next(health(join).enemy_handover.run_by_me_for_the_host) == nil and next(health(host).enemy_handover.run_by_the_joiner) == nil, "(12.21 kill) ...and neither side lists it any more")
    check(not log_has(host, "script error") and not log_has(join, "script error"), "(12.21 kill) no script error")
end

do -- 4b. the joiner's enemy dies on the joiner's side: the host's body is finished within a few seconds (it was 7 s of waiting before)
    local hr, jr = { { name = "Em4100", x = 20, z = 0, real_damage = true, dies_on = 1 } }, { { name = "Em4100", x = 20, z = 0, real_damage = true } }
    local host, join = pair(hr, jr, 0, 0, 25, 0)
    step(host, join, 6)
    jr[1].dead = true -- the joiner killed it
    jr[1].hi.f._CurrentHealth = 0
    step(host, join, 3.5)
    check(hr[1].dead == true and #hr[1].hits >= 1, "(12.21 kill) the joiner's enemy died: the host's body is finished within 3.5 s: " .. #hr[1].hits)
    check(next(health(host).enemy_handover.run_by_the_joiner) == nil, "(12.21 kill) ...and no longer listed")
end

-- =============================================================================================
-- 5. the message backlog: ten offers arrive at once on a joiner whose box is off: each is answered, but not all in the same frame (the budget is 0 here: one message a frame)
-- =============================================================================================
do
    local env = new_environment()
    env.G.RE7MP_TEST_BUDGET = 0
    build_world(env)
    load_script(env)
    host_role_files(env, "join", "tcp")
    live(env, 1.5)
    for i = 1, 10 do deliver(env, 20, string.format("o|Em4%03d|1.0|2.0", i)) end
    local before = #messages_of_kind(env, 20)
    run_frames(env, 0.05)
    bump_remote(env)
    local after_one = #messages_of_kind(env, 20) - before
    check(after_one >= 1 and after_one < 10, "(12.21 backlog) ten messages at once: the first frame handles only some of them, not all: " .. after_one .. " answers")
    live(env, 2)
    local done = #messages_of_kind(env, 20) - before
    check(done == 10, "(12.21 backlog) ...and a few frames later all ten are answered, none dropped: " .. done)
    local poll = health(env).bridge_reads and health(env).bridge_reads.message_inbox_poll
    check(poll and poll.longest_queue >= 9 and poll.frames_with_messages_left_for_the_next >= 5 and poll.waiting_now == 0, "(12.21 backlog) ...the file says how long the queue got and that nothing waits now: " .. tostring(poll and poll.longest_queue) .. " / " .. tostring(poll and poll.frames_with_messages_left_for_the_next))
end

-- =============================================================================================
-- 6. the pose read gap: free reads keep 0.03 s; reads that cost 4 ms each (the file loader advances the clock) slow the reads to one per 0.05 s
-- =============================================================================================
do
    local env = world("join", {})
    local g0 = health(env).bridge_reads.pose_file_read
    check(g0 and g0.read_gap_s == nil, "(12.21 gap) reads that cost nothing: the normal gap (read_gap_s is empty): " .. tostring(g0 and g0.read_gap_s))
    local real_load = env.G.json.load_file
    env.G.json.load_file = function(name)
        local r = real_load(name)
        env.clock = env.clock + 0.004 -- (every file read costs 4 ms here)
        return r
    end
    live(env, 6)
    local g1 = health(env).bridge_reads.pose_file_read
    check(g1 and g1.read_gap_s == 0.05, "(12.21 gap) reads that cost 4 ms: the pose file is read every 0.05 s: " .. tostring(g1 and g1.read_gap_s) .. " (average " .. tostring(g1 and g1.average_read_ms) .. " ms)")
end

-- (12.48, 4 Dec 01:22, "my mia damage controller must be off so it doesnt change the health pool") my copy of a Mia the HOST runs has her damage controller switched off while it follows;
-- the host's body of a Mia the JOINER runs keeps its controller (its health drop is how the host's own hits are passed on). Only Mia's family (Em2000, Em2100).
do
    local hr, jr = { { name = "Em2000", x = 3, z = 0, real_damage = true }, { name = "Em4100", x = 4, z = 1, real_damage = true } }, { { name = "Em2000", x = 3, z = 0, real_damage = true }, { name = "Em4100", x = 4, z = 1, real_damage = true } }
    local host, join = pair(hr, jr, 0, 0, 60, 0) -- (the joiner far away: the host keeps Mia, nothing is handed over)
    local ai = find_label(join, "Also switch off their AI")
    check(ai ~= nil, "(12.48 mia dc) set-up: the AI box is in the panel")
    if ai then tick(join, ai, true) end
    step(host, join, 6)
    check(jr[1].dc_on == false, "(12.48 mia dc) my copy of the host's Mia follows with her damage controller off: " .. tostring(jr[1].dc_on))
    check(jr[2].dc_on == nil, "(12.48 mia dc) ...an ordinary enemy's controller is not touched: " .. tostring(jr[2].dc_on))
    check(hr[1].dc_on == nil, "(12.48 mia dc) ...and the host's own Mia keeps hers: " .. tostring(hr[1].dc_on))
    local rep = health(join).enemy_copy_dc
    check(rep and rep.switched_off >= 1 and rep.errors == 0, "(12.48 mia dc) the debug file counts it: " .. tostring(rep and rep.switched_off) .. " off, " .. tostring(rep and rep.errors) .. " errors")
    check(not log_has(host, "script error") and not log_has(join, "script error"), "(12.48 mia dc) no script error")
end

do -- the Mia handed to the joiner: the joiner runs her (nothing off there), the host's body is a puppet and keeps its controller
    local hr, jr = { { name = "Em2000", x = 20, z = 0, real_damage = true } }, { { name = "Em2000", x = 20, z = 0, real_damage = true } }
    local host, join = pair(hr, jr, 0, 0, 25, 0)
    step(host, join, 7)
    check(health(host).enemy_handover.counts.accepted == 1, "(12.48 mia dc) set-up: the joiner took Mia over")
    check(hr[1].dc_on ~= false and jr[1].dc_on ~= false, "(12.48 mia dc) ...the host's puppet body and the joiner's running copy both keep their controllers: " .. tostring(hr[1].dc_on) .. " / " .. tostring(jr[1].dc_on))
end

-- (12.48, 4 Dec 01:22, "mia doesnt have her weapon when she gets handed over") the game that runs Mia tells which of her managed weapons is drawn and attached; the other game shows that one and hides the rest
do
    local hw = { { name = "wp_axe", drawn = true, attached = true }, { name = "wp_gun", drawn = true, attached = true } } -- the host's puppet body: both on show
    local jw = { { name = "wp_axe", drawn = true, attached = true }, { name = "wp_gun", drawn = false, attached = false } } -- the joiner runs her with the axe in hand
    local hr, jr = { { name = "Em2000", x = 20, z = 0, real_damage = true, weapons = hw } }, { { name = "Em2000", x = 20, z = 0, real_damage = true, weapons = jw } }
    local host, join = pair(hr, jr, 0, 0, 25, 0)
    step(host, join, 9)
    check(health(host).enemy_handover.counts.accepted == 1, "(12.48 mia weapon) set-up: the joiner took Mia over")
    check(sent_has(join, "20:w|Em2000|wp_axe"), "(12.48 mia weapon) the game that runs her tells the weapon drawn and attached: " .. table.concat(join.sent_log or {}, " ; "):sub(-160))
    local hrep = health(host).ewpn
    check(hrep and hrep.counts.heard >= 1 and hrep.counts.shown + hrep.counts.hidden >= 1, "(12.48 mia weapon) the other game heard it and acted: " .. tostring(hrep and hrep.counts.heard) .. " heard, " .. tostring(hrep and hrep.counts.shown) .. " shown, " .. tostring(hrep and hrep.counts.hidden) .. " hidden")
    check(hr[1].wgo.wp_gun.draw == false and hr[1].wgo.wp_axe.draw == true, "(12.48 mia weapon) ...the host's body of her shows the axe and the gun is put away: axe " .. tostring(hr[1].wgo.wp_axe.draw) .. ", gun " .. tostring(hr[1].wgo.wp_gun.draw))
    check(jr[1].wgo.wp_axe.draw == true, "(12.48 mia weapon) ...and the one who runs her still has her axe in hand")
    check(not log_has(host, "script error") and not log_has(join, "script error"), "(12.48 mia weapon) no script error")
end

-- (12.57, 4 Dec 16:45, "sometimes in the garage fight jack wont grab the shovel in his hands") the host runs Jack with the shovel in hand; my copy of him has it listed but NOT in his hand
-- (his AI is off, so he never takes it): the host tells "Shovel", my copy gets equipWeapon(Shovel, Right) once (numbers read from the game's enums) and the fire axe stays put away
do
    local equip_calls = {}
    local hw = { { name = "Shovel", drawn = true, attached = true }, { name = "FireAxe", drawn = false, attached = false } }
    local jw = { { name = "Shovel", drawn = false, attached = false }, { name = "FireAxe", drawn = false, attached = false } }
    local hr, jr = { { name = "Em3000", x = 3, z = 0, real_damage = true, weapons = hw } }, { { name = "Em3000", x = 3, z = 0, real_damage = true, weapons = jw } }
    local host, join = pair(hr, jr, 0, 0, 60, 0) -- (the joiner far away: the host keeps Jack, the joiner's Jack is a copy)
    -- (the types after pair(): building a game clears the fake's type table)
    H.make_td("app.WeaponID", { fields = { { "Shovel", "System.Int32", static = true, value = 34 }, { "FireAxe", "System.Int32", static = true, value = 41 }, { "Roller", "System.Int32", static = true, value = 40 } } })
    H.make_td("app.EquipHand", { fields = { { "Left", "System.Int32", static = true, value = 0 }, { "Right", "System.Int32", static = true, value = 1 } } })
    H.make_td("app.EquipManager", { methods = { equipWeapon = { params = { "app.WeaponID", "app.EquipHand" }, call = function(_, mgr, id, hand)
        equip_calls[#equip_calls + 1] = { id = id, hand = hand }
        for _, wg in ipairs(mgr.f.ManagedWeapons:get_elements()) do -- the real game: "attaches and shows one" (Molded Together, 2 Nov)
            if (id == 34 and wg:call("get_Name") == "Shovel") or (id == 41 and wg:call("get_Name") == "FireAxe") then
                wg.draw = true
                local hand_xf = wg.xf
                wg.xf.m.get_Parent = function() return hand_xf end
            end
        end
    end } } })
    local ai = find_label(join, "Also switch off their AI")
    if ai then tick(join, ai, true) end
    step(host, join, 14)
    check(sent_has(host, "20:w|Em3000|Shovel"), "(12.57 jack weapon) the host, who runs Jack, tells the shovel: " .. table.concat(host.sent_log or {}, " ; "):sub(-160))
    local rep = health(join).ewpn
    check(#equip_calls >= 1 and equip_calls[1].id == 34 and equip_calls[1].hand == 1, "(12.57 jack weapon) my copy of Jack is given the shovel with equipWeapon(34, Right = 1): " .. tostring(#equip_calls) .. " call(s)")
    check(#equip_calls <= 1, "(12.57 jack weapon) ...once: in his hand now, it is not equipped again: " .. tostring(#equip_calls))
    check(jr[1].wgo.Shovel.draw == true and jr[1].wgo.FireAxe.draw == false, "(12.57 jack weapon) ...he shows the shovel and not the axe: shovel " .. tostring(jr[1].wgo.Shovel.draw) .. ", axe " .. tostring(jr[1].wgo.FireAxe.draw))
    check(rep and rep.counts.equipped >= 1 and rep.counts.errors == 0 and type(rep.equip) == "table" and rep.equip.id_type == "app.WeaponID", "(12.57 jack weapon) the debug file says what was equipped and with which method: " .. tostring(rep and rep.counts.equipped) .. " / " .. tostring(rep and rep.last))
    check(hr[1].wgo.Shovel.draw == true, "(12.57 jack weapon) ...and the host's own Jack keeps his shovel")
    check(not log_has(host, "script error") and not log_has(join, "script error"), "(12.57 jack weapon) no script error")
end

-- (12.49, 4 Dec 01:42, "jack freezes when he gets handed off") a body that stands frozen after the hand-over: 3 s still = the think-off entries are handed back to requestThinkOn as the very objects and the
-- controller is kicked; 3 s later, still frozen = the joiner gives it back to the host, which does not offer it again.
do
    local hr = { { name = "Em4100", x = 20, z = 0, real_damage = true } }
    local jr = { { name = "Em4100", x = 20, z = 0, real_damage = true, frozen = true, stale = 2 } }
    local host, join = pair(hr, jr, 0, 0, 25, 0)
    step(host, join, 7)
    check(health(host).enemy_handover.counts.accepted == 1, "(12.49 frozen) set-up: the joiner took the enemy over")
    step(host, join, 16)
    local jh, hh = health(join).enemy_handover, health(host).enemy_handover
    check(jh.counts.still_seen == 1 and log_has(join, "stood still on frame 12.5"), "(12.49 frozen) the freeze check fires once, with the frame: still_seen " .. tostring(jh.counts.still_seen))
    local got = 0
    for _, it in ipairs(jr[1].stale_items) do for _, a in ipairs(jr[1].order_calls) do if a == it then got = got + 1 break end end end
    check(got == 2 and jh.counts.cleared == 2, "(12.49 frozen) both think-off entries went back to requestThinkOn as the very objects: " .. got .. " found, counted " .. tostring(jh.counts.cleared))
    local pr = jh.still_probe and jh.still_probe.Em4100
    check(pr and pr.think_off_entries == 2 and pr.layer0 and pr.layer0.frame == 12.5, "(12.49 frozen) the debug file keeps the picture of the frozen body: " .. tostring(pr and pr.think_off_entries) .. " entries, frame " .. tostring(pr and pr.layer0 and pr.layer0.frame))
    check(jh.counts.gave_back_frozen == 1 and next(jh.run_by_me_for_the_host) == nil, "(12.49 frozen) still frozen after the kick: the joiner gives it back: " .. tostring(jh.counts.gave_back_frozen))
    check(hh.counts.frozen_taken_back == 1 and next(hh.run_by_the_joiner) == nil and hr[1].think_on == true, "(12.49 frozen) the host runs it again, its AI on: " .. tostring(hh.counts.frozen_taken_back) .. " / think_on " .. tostring(hr[1].think_on))
    step(host, join, 20)
    check(health(host).enemy_handover.counts.offered == 1, "(12.49 frozen) ...and it is not offered again 20 s later (the long ban): offered " .. tostring(health(host).enemy_handover.counts.offered))
    check(not log_has(host, "script error") and not log_has(join, "script error"), "(12.49 frozen) no script error")
end

do -- a body that moves is not touched: no kick, no entries handed back, no give-back
    local hr, jr = { { name = "Em4100", x = 20, z = 0, real_damage = true } }, { { name = "Em4100", x = 20, z = 0, real_damage = true, stale = 1 } }
    local host, join = pair(hr, jr, 0, 0, 25, 0)
    step(host, join, 22)
    local jh = health(join).enemy_handover
    check(jh.counts.still_seen == 0 and jh.counts.cleared == 0 and jh.counts.gave_back_frozen == 0 and next(jh.run_by_me_for_the_host) ~= nil, "(12.49 frozen) an animation that moves is left alone: still " .. tostring(jh.counts.still_seen) .. ", cleared " .. tostring(jh.counts.cleared) .. ", given back " .. tostring(jh.counts.gave_back_frozen))
end

-- =============================================================================================
-- 12.50 (4 Dec 02:38, "some enemies freeze for the host but get dragged as frozen"): the 12.49 file shows Jack accepted while the joiner's body of him was ASLEEP (UpdateSelf off) in 8 of 11 freezes, and
-- offered again every 22 s by a host that has no long ban (it was on 12.45). The joiner says no to both.
-- =============================================================================================
do -- (12.52, replaces the 12.50 refusal) my copy is ASLEEP: woken while it is driven, then the hand-over is taken; no refusal for being asleep
    local hr = { { name = "Em4100", x = 20, z = 0, real_damage = true } }
    local jr = { { name = "Em4100", x = 20, z = 0, real_damage = true, asleep = true } }
    local host, join = pair(hr, jr, 0, 0, 25, 0)
    step(host, join, 7)
    local jh = health(join)
    local w = jh.enemy_wake
    check(w and (w.counts.copies_woken + w.counts.woken_on_accept) >= 1 and jr[1].asleep == false, "(12.52 wake) my asleep body is switched on: copies " .. tostring(w and w.counts.copies_woken) .. ", on accept " .. tostring(w and w.counts.woken_on_accept) .. ", asleep " .. tostring(jr[1].asleep))
    check(jh.enemy_handover.counts.accepted == 1 and (jh.enemy_handover.counts.asleep_refused or 0) == 0 and not log_has(join, "mine is asleep"), "(12.52 wake) ...and the hand-over is taken, not refused: accepted " .. tostring(jh.enemy_handover.counts.accepted))
    check(log_has(join, "the game had my body of it asleep"), "(12.52 wake) ...the journal says it was asleep and switched on")
    step(host, join, 5)
    check(jr[1].asleep == false and (health(join).enemy_wake.counts.put_back_to_sleep or 0) == 0, "(12.52 wake) ...mine to run now: it is not put back to sleep")
    check(not log_has(host, "script error") and not log_has(join, "script error"), "(12.52 wake) no script error")
end

do -- (12.52) the game puts my copy back to sleep between two checks and the offer comes in that second: woken when it is taken
    local hr = { { name = "Em4100", x = 5, z = 0, real_damage = true } }
    local jr = { { name = "Em4100", x = 5, z = 0, real_damage = true } }
    local host, join = pair(hr, jr, 0, 0, 60, 0) -- the host is nearer: no offer of its own
    step(host, join, 4)
    jr[1].asleep = true -- the game switches it off
    deliver(join, 20, "o|Em4100|5.00|0.00")
    run_frames(join, 0.05)
    run_frames(join, 0.05)
    local jh = health(join)
    check(jh.enemy_handover.counts.accepted == 1 and jr[1].asleep == false and jh.enemy_wake.counts.woken_on_accept == 1, "(12.52 accept) an asleep body handed to me is switched on and taken: accepted " .. tostring(jh.enemy_handover.counts.accepted) .. ", asleep " .. tostring(jr[1].asleep) .. ", on accept " .. tostring(jh.enemy_wake.counts.woken_on_accept))
    check(not log_has(join, "script error"), "(12.52 accept) no script error")
end

do -- (12.52) HOST: my body of an enemy the joiner runs is asleep (Molded Together v0.60: the host's Jack can be the asleep one): woken, so it shows the joiner's clips
    local hr = { { name = "Em4100", x = 20, z = 0, real_damage = true, asleep = true } }
    local jr = { { name = "Em4100", x = 20, z = 0, real_damage = true } }
    local host, join = pair(hr, jr, 0, 0, 25, 0)
    step(host, join, 9)
    local hh = health(host)
    check(hh.enemy_handover.counts.accepted == 1 and hr[1].asleep == false and hh.enemy_wake.counts.host_bodies_woken == 1, "(12.52 host) my asleep body of the joiner's enemy is switched on: accepted " .. tostring(hh.enemy_handover.counts.accepted) .. ", asleep " .. tostring(hr[1].asleep) .. ", woken " .. tostring(hh.enemy_wake.counts.host_bodies_woken))
    check(not log_has(host, "script error") and not log_has(join, "script error"), "(12.52 host) no script error")
end

do -- (12.53, 4 Dec: "dead while spectating should force pass the enemy to the other player, including bosses") the HOST dies (mode 3): every enemy goes to the joiner, a boss too
    local function settings3(e) e.files["re7mp/settings.json"] = { death_mode_choice = 3, own_bosses = false } end -- the boss box OFF: a boss still goes when the host is dead
    local hr = { { name = "Em4100", x = 2, z = 0, real_damage = true }, { name = "Em3000", x = 3, z = 1, real_damage = true, max = 4500, hp = 4500 } }
    local jr = { { name = "Em4100", x = 2, z = 0, real_damage = true }, { name = "Em3000", x = 3, z = 1, real_damage = true, max = 4500, hp = 4500 } }
    local host = world("host", { enemies_setup(hr), settings3 })
    local join = world("join", { enemies_setup(jr) })
    stand(host, join, 0, 0, 30, 0) -- the host stands right next to both; the joiner is 30 m away
    host.combo_override["Enemy sync"] = 3
    join.combo_override["Enemy sync"] = 3
    run_ui(host) run_ui(join)
    local label = find_label(host, "EXPERIMENTAL, BOTH players tick it")
    if label then tick(host, label, true) tick(join, label, true) end
    step(host, join, 6)
    check(health(host).enemy_handover.counts.offered == 0, "(12.53 dead) set-up: alive and next to both, the host keeps them: offered " .. tostring(health(host).enemy_handover.counts.offered))
    local hi = host.player_hi
    host.hooks["app.HealthInfo.set_health"]({ 0, hi })
    hi.f._CurrentHealth = 0
    host.posthooks["app.HealthInfo.set_health"](nil)
    step(host, join, 8)
    local hh = health(host)
    check(hh.dead_wait and hh.dead_wait.i_am_dead == true, "(12.53 dead) set-up: the host is dead and spectating")
    check(hi.f._CurrentHealth == 1000, "(12.53 dead) ...held at full health: " .. tostring(hi.f._CurrentHealth))
    check(sent_has(host, "20:o|Em4100|") and sent_has(host, "20:o|Em3000|"), "(12.53 dead) both are offered to the joiner, the boss (Jack) too, though the boss box is off: " .. table.concat(host.sent_log or {}, " ; "):sub(1, 160))
    check(hh.enemy_handover.counts.accepted == 2 and hh.enemy_handover.counts.dead_given == 2, "(12.53 dead) ...and the joiner takes both: accepted " .. tostring(hh.enemy_handover.counts.accepted) .. ", dead_given " .. tostring(hh.enemy_handover.counts.dead_given))
    step(host, join, 10)
    check(health(host).enemy_handover.counts.taken_back == 0, "(12.53 dead) ...and nothing is taken back while the host is dead (its body is right next to them): taken back " .. tostring(health(host).enemy_handover.counts.taken_back))
    check(not log_has(host, "script error") and not log_has(join, "script error"), "(12.53 dead) no script error")
end

do -- (12.52) a copy I woke goes back to sleep when it stops being a copy without becoming mine (my enemy sync switched off); the host keeps it (I am far)
    local hr = { { name = "Em4100", x = 5, z = 0, real_damage = true } }
    local jr = { { name = "Em4100", x = 5, z = 0, real_damage = true, asleep = true } }
    local host, join = pair(hr, jr, 0, 0, 60, 0)
    step(host, join, 4)
    local w = health(join).enemy_wake
    check(w and w.counts.copies_woken == 1 and jr[1].asleep == false and health(join).enemy_handover.counts.accepted == 0, "(12.52 sleep) set-up: my copy was asleep, woken while it follows the host's (not handed over): woken " .. tostring(w and w.counts.copies_woken) .. ", asleep " .. tostring(jr[1].asleep))
    join.combo_override["Enemy sync"] = 0
    run_ui(join)
    step(host, join, 1)
    check(jr[1].asleep == true and health(join).enemy_wake.counts.put_back_to_sleep == 1, "(12.52 sleep) ...let go: back to sleep, as the game had it: asleep " .. tostring(jr[1].asleep) .. ", put back " .. tostring(health(join).enemy_wake.counts.put_back_to_sleep))
    check(not log_has(host, "script error") and not log_has(join, "script error"), "(12.52 sleep) no script error")
end

do -- (12.52) an awake copy is never touched (no wake, no sleep on let-go)
    local hr = { { name = "Em4100", x = 5, z = 0, real_damage = true } }
    local jr = { { name = "Em4100", x = 5, z = 0, real_damage = true } }
    local host, join = pair(hr, jr, 0, 0, 60, 0)
    step(host, join, 4)
    join.combo_override["Enemy sync"] = 0
    run_ui(join)
    step(host, join, 1)
    check(jr[1].update_log == nil, "(12.52 awake) an awake copy's updating is never set: " .. tostring(jr[1].update_log and #jr[1].update_log))
end

do -- a body that froze here is not taken again for 300 s, whatever the host's build does (an older host offers it again 12 s after the give-back; here the offer is delivered by hand)
    local hr = { { name = "Em4100", x = 20, z = 0, real_damage = true } }
    local jr = { { name = "Em4100", x = 20, z = 0, real_damage = true, frozen = true } }
    local host, join = pair(hr, jr, 0, 0, 25, 0)
    step(host, join, 7)
    step(host, join, 16)
    check(health(join).enemy_handover.counts.gave_back_frozen == 1, "(12.50 ban) set-up: it froze and went back to the host")
    deliver(join, 20, "o|Em4100|20.00|0.00")
    step(host, join, 1)
    local jh = health(join).enemy_handover
    check((jh.counts.frozen_refused or 0) >= 1 and jh.counts.accepted == 1 and next(jh.run_by_me_for_the_host) == nil, "(12.50 ban) the joiner says no to the second offer: refused " .. tostring(jh.counts.frozen_refused) .. ", accepted " .. tostring(jh.counts.accepted))
    check(log_has(join, "it froze here"), "(12.50 ban) ...and the journal says why")
    check(not log_has(host, "script error") and not log_has(join, "script error"), "(12.50 ban) no script error")
end
