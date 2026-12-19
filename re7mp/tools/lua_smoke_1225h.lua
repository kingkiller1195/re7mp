-- Checks of build 12.25 (release 0.12, alpha 6), the hand-over part, for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1225h_file).
--   RE7MP_ONLY_1225H=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file
-- THE CROWD COIN (4 m, 3 s, 7 s) AND BOSSES in the enemy hand-over (CFG.own), as the fake games answer; NOT seen in the real game. The owner (28 Nov): "if 2 people are near an enemy for 3 seconds it will
-- randomly go for either player (handoff), bosses should have the handoff rule now since we know it works partially and we should risk to test"; then (00:12) "near an enemy was within
-- 4 metres and we should cut the handoff time to 7 seconds".
--   * both players within 4 m of an enemy for 3 s -> a coin flip picks which game runs it; the pick stands for 7 s, then it is flipped again while they are both still near
--   * while an enemy is crowded the proximity rule leaves it alone (it would undo the coin)
--   * bosses follow the proximity rule and the coin (12 s between changes), never in their last point, and never by the even split; the box own_bosses puts the old rule back
--   * a forwarded hit on a boss the joiner runs waits while the game loads or a cutscene plays
-- Switches (remembered): own_coin, own_bosses. The two-game scaffolding is copied from lua_smoke_1221.lua.
local H = ...
local check, Obj, make_go, make_scene, vec = H.check, H.Obj, H.make_go, H.make_scene, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, bump_remote, log_has, messages_of_kind = H.run_frames, H.run_ui, H.bump_remote, H.log_has, H.messages_of_kind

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

local function game_setup(st)
    return function(env)
        st.n, st.playing = 0, true
        env.singletons["app.GameManager"] = Obj.new("app.GameManager", {}, { _CurrentChapter = 3, ["<IsSceneLoading>k__BackingField"] = false, RequestChapterJump = false, RequestPlayerChange = false,
            _GameEventMan = Obj.new("app.GameEventManager", {}, { RunningEventControllers = Obj.new("System.Collections.Generic.List`1<app.GameEventController>", { get_Count = function() return st.n end }) }) })
        env.singletons["app.MenuManager"] = Obj.new("app.MenuManager", { isPlayingEvent = function() return st.playing end })
    end
end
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

-- the same set-up as the 12.21 split tests, with settings for both games and extra set-ups for the joiner
local function pair(hrecs, jrecs, hx, hz, jx, jz, opts)
    opts = opts or {}
    local hs, js = { enemies_setup(hrecs) }, { enemies_setup(jrecs) }
    for _, f in ipairs(opts.join_setups or {}) do js[#js + 1] = f end
    local host = world("host", hs, opts.settings)
    local join = world("join", js, opts.settings)
    stand(host, join, hx, hz, jx, jz)
    host.combo_override["Enemy sync"] = 3
    join.combo_override["Enemy sync"] = 3
    run_ui(host)
    run_ui(join)
    local label = find_label(host, "EXPERIMENTAL, BOTH players tick it")
    check(label ~= nil, "(12.25 set-up) the hand-over box is in the panel")
    if label then tick(host, label, true) tick(join, label, true) end
    return host, join
end
local function one(name, x, z, extra)
    local r = { name = name, x = x, z = z, real_damage = true }
    for k, v in pairs(extra or {}) do r[k] = v end
    return { r }
end
local function counts(env) return health(env).enemy_handover.counts end
-- (the coin lines in the journal are counted: health() would move the host's clock on by 1.8 s each time, and with the pick standing 7 s a second flip can land inside that)
local function flips(env)
    local n = 0
    for _, l in ipairs(env.log) do if l:find("a coin flip, both players are near it", 1, true) then n = n + 1 end end
    return n
end

-- =============================================================================================
-- 1. THE COIN: both players within 4 m of an enemy. Nothing before 3 s; then ONE flip; over several games both outcomes happen
-- =============================================================================================
local gave, kept, kept_seed = 0, 0, nil
for seed = 1, 8 do
    math.randomseed(seed)
    local hr, jr = one("Em4100", 3, 0), one("Em4100", 3, 0) -- the host at 0, the joiner at 6: the enemy is 3 m from each
    local host, join = pair(hr, jr, 0, 0, 6, 0)
    step(host, join, 1.6)
    if seed == 1 then check(not log_has(host, "a coin flip") and not sent_has(host, "20:o|Em4100|"), "(12.25 coin) before the 3 s nothing is decided") end
    step(host, join, 5.4) -- 7 s: after the first flip (about 3.5 s) and before the second (about 10.5 s)
    local n_flips = flips(host)
    local to_joiner = log_has(host, "the other player runs it")
    local offered, puppet = sent_has(host, "20:o|Em4100|"), hr[1].think_on
    check(n_flips == 1, "(12.25 coin) seed " .. seed .. ": exactly one flip: " .. n_flips)
    if to_joiner then
        gave = gave + 1
        check(offered and puppet == false, "(12.25 coin) seed " .. seed .. ": the coin says the other player: it is offered and the host's body becomes a puppet")
    else
        kept = kept + 1
        kept_seed = kept_seed or seed
        check(not offered and puppet == nil and log_has(host, "it stays where it is"), "(12.25 coin) seed " .. seed .. ": the coin says the host: it stays, untouched")
    end
    check(not log_has(host, "script error") and not log_has(join, "script error"), "(12.25 coin) seed " .. seed .. ": no script error")
end
check(gave >= 1 and kept >= 1, "(12.25 coin) over 8 games both players get it sometimes: to the joiner " .. gave .. ", to the host " .. kept)

-- =============================================================================================
-- 2. THE PICK STANDS FOR 7 s, THEN IT IS FLIPPED AGAIN (while both are still near)
-- =============================================================================================
do
    math.randomseed(2)
    local hr, jr = one("Em4100", 3, 0), one("Em4100", 3, 0)
    local host, join = pair(hr, jr, 0, 0, 6, 0)
    local t, at = 0, {}
    while t < 22 do -- the time of each flip, found by looking every 0.25 s
        step(host, join, 0.25)
        t = t + 0.25
        if flips(host) > #at then at[#at + 1] = t end
    end
    check(#at == 3, "(12.25 hold) in 22 s there are three flips (the first about 3 s after both are near, then one every 7 s): " .. table.concat(at, ", "))
    if #at >= 3 then
        check(at[1] >= 2.5 and at[1] <= 6, "(12.25 hold) the first flip comes after about 3 s of both being near: " .. at[1] .. " s")
        check(at[2] - at[1] >= 6.9 and at[2] - at[1] <= 8, "(12.25 hold) the pick stands for 7 s, then it is flipped again: " .. (at[2] - at[1]) .. " s")
        check(at[3] - at[2] >= 6.9 and at[3] - at[2] <= 8, "(12.25 hold) ...and again 7 s later: " .. (at[3] - at[2]) .. " s")
    end
end

-- =============================================================================================
-- 3. WHILE CROWDED THE PROXIMITY RULE LEAVES IT ALONE; WITHOUT THE COIN IT GIVES IT AT ONCE (the host at 0, the joiner at 2.5, the enemy at 3.9: 3.9 m and 1.4 m, both within 4 m)
-- =============================================================================================
do
    math.randomseed(kept_seed or 1)
    local hr, jr = one("Em4100", 3.9, 0), one("Em4100", 3.9, 0)
    local host, join = pair(hr, jr, 0, 0, 2.5, 0)
    step(host, join, 8)
    if kept_seed then
        check(not sent_has(host, "20:o|Em4100|") and flips(host) == 1 and log_has(host, "it stays where it is"), "(12.25 crowd) the joiner is clearly nearer but both are near: the coin (host) decides and nothing is offered")
    end
end
do
    local hr, jr = one("Em4100", 3.9, 0), one("Em4100", 3.9, 0)
    local host, join = pair(hr, jr, 0, 0, 2.5, 0, { settings = { own_coin = false } })
    step(host, join, 7)
    local c = counts(host)
    check(sent_has(host, "20:o|Em4100|") and c.coin_rolls == 0 and c.accepted == 1, "(12.25 switch) with the coin box off the old rule gives it to the nearer joiner and no coin is thrown: offered " .. tostring(c.offered))
end
do -- 5 m from the host and 1 m from the joiner: not within 4 m of BOTH, so no coin: the nearer-player rule gives it
    local hr, jr = one("Em4100", 5, 0), one("Em4100", 5, 0)
    local host, join = pair(hr, jr, 0, 0, 4, 0)
    step(host, join, 8)
    local c = counts(host)
    check(c.coin_rolls == 0 and sent_has(host, "20:o|Em4100|"), "(12.25 coin) an enemy 5 m from the host is not crowded (the limit is 4 m): no coin, the old rule gives it: rolls " .. tostring(c.coin_rolls))
end
do -- not crowded (the host 2 m, the joiner 40 m away): no coin
    local hr, jr = one("Em4100", 2, 0), one("Em4100", 2, 0)
    local host, join = pair(hr, jr, 0, 0, 42, 0)
    step(host, join, 8)
    check(counts(host).coin_rolls == 0, "(12.25 coin) an enemy near only one player is never flipped for")
end

-- =============================================================================================
-- 4. BOSSES: handed over by the proximity rule; the box puts the old rule back; never in the last point
-- =============================================================================================
do
    local hr, jr = one("Em3100", 20, 0, { max = 3000 }), one("Em3100", 20, 0, { max = 3000 })
    local host, join = pair(hr, jr, 0, 0, 25, 0) -- 20 m from the host, 5 m from the joiner
    step(host, join, 8)
    local c = counts(host)
    check(sent_has(host, "20:o|Em3100|") and c.bosses_offered == 1, "(12.25 boss) a boss that the joiner is clearly nearer to is offered to it: " .. tostring(c.bosses_offered))
    check(c.accepted == 1 and hr[1].think_on == false, "(12.25 boss) ...the joiner takes it and the host's body is a puppet: accepted " .. tostring(c.accepted))
    check(not log_has(host, "script error") and not log_has(join, "script error"), "(12.25 boss) no script error")
end
do
    local hr, jr = one("Em3100", 20, 0, { max = 3000 }), one("Em3100", 20, 0, { max = 3000 })
    local host, join = pair(hr, jr, 0, 0, 25, 0, { settings = { own_bosses = false } })
    step(host, join, 8)
    local c = counts(host)
    check(not sent_has(host, "20:o|Em3100|") and c.skipped_boss >= 1, "(12.25 boss) with the boss box off a boss stays with the host as before: skipped " .. tostring(c.skipped_boss))
end
do
    local hr, jr = one("Em3100", 20, 0, { max = 3000 }), one("Em3100", 20, 0, { max = 3000 })
    local host, join = pair(hr, jr, 0, 0, 25, 0)
    hr[1].hi.f._CurrentHealth = 1 -- Mia's last point
    step(host, join, 8)
    check(not sent_has(host, "20:o|Em3100|"), "(12.25 boss) a boss in its last point is not handed over, however near the joiner is")
end
do -- the coin for a boss
    math.randomseed(4)
    local hr, jr = one("Em3100", 3, 0, { max = 3000 }), one("Em3100", 3, 0, { max = 3000 })
    local host, join = pair(hr, jr, 0, 0, 6, 0)
    step(host, join, 7)
    check(flips(host) == 1, "(12.25 boss) a boss both players are near is flipped for too: " .. flips(host))
end

-- =============================================================================================
-- 5. A FORWARDED HIT ON A BOSS THE JOINER RUNS WAITS WHILE A CUTSCENE PLAYS
-- =============================================================================================
do
    local st = {}
    local hr, jr = one("Em3100", 20, 0, { max = 3000 }), one("Em3100", 20, 0, { max = 3000 })
    local host, join = pair(hr, jr, 0, 0, 25, 0, { join_setups = { game_setup(st) } })
    step(host, join, 8)
    check(counts(host).accepted == 1, "(12.25 boss hit) set-up: the joiner runs the boss")
    deliver(join, 20, "h|Em3100|40") -- a quiet moment: the host's hit is applied
    step(host, join, 0.5)
    check(#jr[1].hits == 1 and counts(join).hits_applied == 1, "(12.25 boss hit) in a quiet moment the host's hit on the boss is applied: hits " .. #jr[1].hits)
    st.n = 1 -- a cutscene starts on the joiner's game
    step(host, join, 1)
    deliver(join, 20, "h|Em3100|40")
    step(host, join, 0.5)
    check(#jr[1].hits == 1 and counts(join).boss_hits_held == 1, "(12.25 boss hit) during a cutscene the next hit is held, no damage call: hits " .. #jr[1].hits .. ", held " .. tostring(counts(join).boss_hits_held))
    -- (what the game does after that, not tested here: with no host data for 3 s the joiner lets go of the boss ("no enemy data from the host") and the host runs it again)
end

-- =============================================================================================
-- 6. THE TWO SWITCHES ARE REMEMBERED
-- =============================================================================================
do
    local host = world("host", {}, { own_coin = false, own_bosses = false })
    host.check_override["Black-screen watchdog: a screen that stays black for 25 s with nothing loading or playing is faded back in with the game's own fade control (at most once a minute; remembered)##fadewatch"] = false
    run_ui(host)
    run_ui(host)
    run_frames(host, 1)
    local sf = host.files["re7mp/settings.json"] or {}
    check(sf.own_coin == false and sf.own_bosses == false, "(12.25 switch) both switches are in the settings file: coin " .. tostring(sf.own_coin) .. ", bosses " .. tostring(sf.own_bosses))
end
