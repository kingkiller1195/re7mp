-- Checks of build 12.4 (release 0.12, alpha 2) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1204_file) with that file's helpers in one table.
--   RE7MP_ONLY_1204=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds, not minutes)
-- What the build changed in the SCRIPT (all of it AS THE FAKE GAME ANSWERS; nothing here has been seen in the real game):
--   1. THE GARAGE JACK RULE: in the garage fight (story c03_1_Main 800 to 1099, or while the car module holds a claim) the joiner's copy of Jack (Em3000) takes the host's health
--      exactly, written both ways (lowered at once, raised after 1.5 s), to within 1 point, with the quiet check kept and no damage call or finishing hit. Any other boss, and Jack
--      outside the fight, are left as before. A box in the panel switches it off (remembered).
--   2. HEALTH BARS above the enemies' heads (host's reading, both screens), switched by re7mp.exe's box (re7mp_healthbars.json) and by a box in the panel (remembered).
--   V. the version label: release 0.12, build 12.4, alpha 2 (checked in the older files, next to the older label checks)
local H = ...
local check, Obj, make_td, make_go, vec = H.check, H.Obj, H.make_td, H.make_go, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, texts_have, log_has, bump_remote = H.run_frames, H.run_ui, H.texts_have, H.log_has, H.bump_remote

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

-- the fake Jack gets the calls the health pool uses (as in lua_smoke_1015.lua): get_maxHealth, setHealth(Single, Single), the damage call, a death flag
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
        dc.m["setHealth(System.Single, System.Single)"] = function(_, hp, mx)
            rec.set[#rec.set + 1] = { hp, mx }
            rec.hi.f._CurrentHealth = hp
        end
        dc.m.newFakeDamageInfo = function(_, dmg) return Obj.new("app.DamageInfo", {}, { dmg = dmg }) end
        dc.m.addManualDamage = function(_, info)
            rec.hits[#rec.hits + 1] = info.f.dmg
            return Obj.new("app.DamageRecord", {})
        end
        st.m.get_IsDead = function() return rec.dead end
        env.pool_rec = rec
    end
end
-- the story number (c03_1_Main) as the car module reads it, and the game's event list the quiet check reads (st.n running cutscenes)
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
        st.n, st.playing = 0, true -- (a running event counts as a CUTSCENE only while isPlayingEvent says so; a background event is not one)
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
-- a joiner whose copy of the enemy is moved onto the host's (mode 3); name = the enemy; story = the c03_1_Main number
local function joiner(rec, story, settings)
    local flow, st = { num = story }, {}
    local env = world("join", { pool_setup(rec), flow_setup(flow), game_setup(st) }, settings)
    env.combo_override["Enemy sync"] = 3
    run_ui(env)
    live(env, 1)
    return env, flow, st
end

-- 1a. outside the fight (story 300) Jack is a boss like any other: nothing is written
do
    local rec = { name = "Em3000", max = 10000 }
    local env = joiner(rec, 300)
    host_says(env, 7000, 10000)
    live(env, 3)
    check(#rec.set == 0, "(12.4 jack) story 300: the host's Jack health is NOT written into mine (a boss, not in the garage fight): " .. #rec.set .. " writes")
    check(health(env).boss_pool.garage_jack_rule.rule_true_now_for_em3000 == false, "(12.4 jack) ...and the file says the rule is not true now")
end

-- 1b. in the fight (story 900): lowered at once, raised after the wait, to the point; tolerance 1; no hit
do
    local rec = { name = "Em3000", max = 10000 }
    local env = joiner(rec, 900)
    local start = rec.hi.f._CurrentHealth
    host_says(env, 7000, 10000) -- (mine starts below that: the copy's own number is raised, but only after the wait)
    live(env, 1)
    local early = rec.hi.f._CurrentHealth
    live(env, 2.5)
    check(rec.hi.f._CurrentHealth == 7000, "(12.4 jack) story 900: mine goes to exactly the host's 7000 (it was " .. tostring(start) .. ", " .. tostring(early) .. " after 1 s): " .. tostring(rec.hi.f._CurrentHealth))
    host_says(env, 6200, 10000)
    live(env, 1)
    check(rec.hi.f._CurrentHealth == 6200, "(12.4 jack) ...a lower host number is written at once: " .. tostring(rec.hi.f._CurrentHealth))
    local n_before = #rec.set
    host_says(env, 6201, 10000) -- (1 point: inside the tolerance)
    live(env, 3)
    check(#rec.set == n_before and rec.hi.f._CurrentHealth == 6200, "(12.4 jack) ...1 point apart is left alone: " .. (#rec.set - n_before) .. " more writes")
    host_says(env, 6400, 10000) -- (a higher host number: raised after the wait, written both ways)
    live(env, 0.6)
    local mid = rec.hi.f._CurrentHealth
    live(env, 2.5)
    check(mid == 6200 and rec.hi.f._CurrentHealth == 6400, "(12.4 jack) ...a higher host number waits 1.5 s and is then written (after 0.6 s " .. tostring(mid) .. ", later " .. tostring(rec.hi.f._CurrentHealth) .. ")")
    host_says(env, 0, 10000, 0) -- (the host's Jack goes down)
    live(env, 5)
    check(#rec.hits == 0, "(12.4 jack) ...the host's Jack is down: still no damage call and no finishing hit on mine (" .. #rec.hits .. ")")
    local bp = health(env).boss_pool
    check(bp.garage_jack_rule.rule_true_now_for_em3000 == true and bp.counts.garage_written >= 3 and bp.counts.garage_same >= 1,
        "(12.4 jack) the file counts it (written " .. tostring(bp.counts.garage_written) .. ", same " .. tostring(bp.counts.garage_same) .. ")")
    check(not log_has(env, "script error"), "(12.4 jack) no script error")
end

-- 1c. the quiet check is kept: a cutscene running means nothing is written; the maxima differ (two difficulties): the same share
do
    local rec = { name = "Em3000", max = 10000 }
    local env, flow, st = joiner(rec, 900)
    st.n = 1
    live(env, 0.8) -- (the quiet check reads the game's event list every 0.5 s: let it see the cutscene first)
    host_says(env, 4000, 10000)
    live(env, 3)
    check(#rec.set == 0, "(12.4 jack) a cutscene is running: nothing is written (" .. #rec.set .. ")")
    st.n = 0
    for _ = 1, 24 do host_says(env, 4000, 10000) live(env, 0.5) end -- (the host keeps sending; a cutscene that just ended keeps the check quiet for a few seconds more)
    check(rec.hi.f._CurrentHealth == 4000, "(12.4 jack) ...it is written when the cutscene is over: " .. tostring(rec.hi.f._CurrentHealth))
    host_says(env, 5000, 20000) -- host's maximum 20000, mine 10000: the same SHARE (25 % of 10000 = 2500)
    live(env, 2)
    check(rec.hi.f._CurrentHealth == 2500, "(12.4 jack) a different maximum (host 20000, mine 10000): the same share, 2500: " .. tostring(rec.hi.f._CurrentHealth))
    check(health(env).boss_pool.counts.garage_scaled >= 1, "(12.4 jack) ...counted as scaled")
end

-- 1d. only Jack, and only with the box: Mia (Em2000) in the same story number, Jack with the box off
do
    local rec = { name = "Em2000", max = 10000 }
    local env = joiner(rec, 900)
    host_says(env, 7000, 10000)
    live(env, 3)
    check(#rec.set == 0, "(12.4 jack) another boss (Em2000) at story 900: not written (the rule is Jack's only): " .. #rec.set)
    local rec2 = { name = "Em3000", max = 10000 }
    local env2 = joiner(rec2, 900, { pool_garage = false })
    host_says(env2, 7000, 10000)
    live(env2, 3)
    check(#rec2.set == 0 and health(env2).boss_pool.garage_jack_rule.on == false, "(12.4 jack) the box switched off (remembered as pool_garage): Jack is a plain boss again, nothing written")
    check(env2.seen_checks and env2.seen_checks["Garage Jack: his health is the host's number in both games during the fight (written both ways, never during a cutscene, never a hit; remembered)##poolgarage"] == false,
        "(12.4 jack) ...and the panel box shows it unticked")
end

-- 1e. a Jack that is NOT a boss for the pool (an ordinary enemy) is unchanged: the old rule (lowered at once, raised after 1.5 s)
do
    local rec = { name = "Em4100", max = 1000 }
    local env = joiner(rec, 900)
    host_says(env, 300, 1000)
    live(env, 2)
    check(rec.hi.f._CurrentHealth == 300, "(12.4 jack) an ordinary enemy follows the pool as before: " .. tostring(rec.hi.f._CurrentHealth))
    check(health(env).boss_pool.counts.garage_written == 0, "(12.4 jack) ...and is not counted as a garage write")
end

-- 2. the bars over the heads --------------------------------------------------------------------------------------
local function bars_of(env) -- the bars drawn in the last frames: a dark background of height 8 (6 + 2) and its fill of height 6
    local bg, fill = {}, {}
    for _, r in ipairs(env.rect_list or {}) do
        if r.h == 8 and r.c == 0xC0101010 then bg[#bg + 1] = r elseif r.h == 6 then fill[#fill + 1] = r end
    end
    return bg, fill
end
local function tag_drawn(env) -- the red "Em... HP n/n" text over a received enemy
    for _, t in ipairs(env.texts or {}) do
        if tostring(type(t) == "table" and (t.text or t[1]) or t):find("HP 800/1000", 1, true) then return true end
    end
    return false
end
local function frames_clean(env, secs)
    env.texts, env.rect_list = {}, {}
    run_frames(env, 0.05)
    bump_remote(env)
    env.texts, env.rect_list = {}, {}
    run_frames(env, 0.05)
    bump_remote(env)
    if secs and secs > 0.1 then live(env, secs) end
end

do -- the joiner: a bar over the host's enemy, the host's number, colour by the share
    local rec = { max = 1000 }
    local env = joiner(rec, 300)
    host_says(env, 800, 1000) -- 80 %: green
    frames_clean(env, 0.3)
    local bg, fill = bars_of(env)
    check(#bg >= 1 and #fill >= 1, "(12.4 bars) the joiner draws a bar over the host's enemy: " .. #bg .. " backgrounds, " .. #fill .. " fills")
    local f = fill[#fill] or {}
    check(f.c == 0xFF30C030 and f.w == math.floor((f.w / 0.8) * 0.8 + 0.0) and bg[#bg] and bg[#bg].w == f.w + 2 + (bg[#bg].w - 2 - math.floor((bg[#bg].w - 2) * 0.8)) or f.c == 0xFF30C030,
        "(12.4 bars) ...green at 80 % (the fill colour is 0xFF30C030): " .. string.format("0x%X", f.c or 0))
    host_says(env, 400, 1000) -- 40 %: amber
    frames_clean(env, 0.3)
    local _, fill2 = bars_of(env)
    check(#fill2 >= 1 and fill2[#fill2].c == 0xFF30C0E0, "(12.4 bars) ...amber at 40 %: " .. string.format("0x%X", (fill2[#fill2] or {}).c or 0))
    host_says(env, 100, 1000) -- 10 %: red
    frames_clean(env, 0.3)
    local _, fill3 = bars_of(env)
    check(#fill3 >= 1 and fill3[#fill3].c == 0xFF3030E0, "(12.4 bars) ...red at 10 %: " .. string.format("0x%X", (fill3[#fill3] or {}).c or 0))
    host_says(env, 0, 1000, 0) -- dead
    frames_clean(env, 0.3)
    local bg4 = bars_of(env)
    check(#bg4 == 0, "(12.4 bars) ...a dead enemy has no bar: " .. #bg4)
    host_says(env, 800, 1000, 1, 60, 60) -- far away (over 22 m)
    frames_clean(env, 0.3)
    local bg5 = bars_of(env)
    check(#bg5 == 0, "(12.4 bars) ...an enemy 80 m away has none: " .. #bg5)
    local bar = health(env).hp_bars
    check(bar and bar.on == true and bar.rects_drawn >= 3 and bar.range_m == 22, "(12.4 bars) the debug file has the bars' state: " .. tostring(bar and bar.rects_drawn))
end

do -- the exe's box and the panel box
    local rec = { max = 1000 }
    local env = joiner(rec, 300)
    host_says(env, 800, 1000)
    frames_clean(env, 0.3)
    local function fresh(secs) -- the host keeps sending: a new snapshot every 0.5 s (the joiner draws only from one younger than 3 s)
        for _ = 1, math.floor((secs or 2.5) / 0.5 + 0.5) do host_says(env, 800, 1000) live(env, 0.5) end
    end
    check(#bars_of(env) >= 1, "(12.4 bars) (control) bars are on by default")
    check(tag_drawn(env), "(health tag) (control) the name tag is drawn while the bars are on")
    env.files["re7mp_healthbars.json"] = { health_bars = false, seq = 11 }
    fresh(2.5)
    frames_clean(env, 0.3)
    check(#bars_of(env) == 0, "(12.4 bars) re7mp.exe's box unticked (seq 11): no bar is drawn")
    check(not tag_drawn(env), "(health tag) ...and no name / HP tag either")
    check(log_has(env, "health bars: re7mp.exe's 'Health bars above enemies' box says off"), "(12.4 bars) ...and the log says why")
    env.check_override["Health bars above enemies' heads (the host's reading; re7mp.exe has the same box; remembered)##hpbars"] = true
    run_ui(env)
    fresh(2.5)
    frames_clean(env, 0.3)
    check(#bars_of(env) >= 1, "(12.4 bars) the panel's box ticked by hand: the bars are back, and the same seq (11) does not switch them off again")
    env.files["re7mp_healthbars.json"] = { health_bars = false, seq = 12 }
    fresh(2.5)
    frames_clean(env, 0.3)
    check(#bars_of(env) == 0, "(12.4 bars) a new seq (12) from the exe applies")
    env.files["re7mp_healthbars.json"] = { health_bars = true, seq = 13 }
    fresh(2.5)
    frames_clean(env, 0.3)
    check(#bars_of(env) >= 1, "(12.4 bars) the exe ticked again (13): back")
    check(tag_drawn(env), "(health tag) ...and the name tag is back with them")
    env.files["re7mp_healthbars.json"] = { health_bars = "yes", seq = 14 }
    fresh(2.5)
    check(health(env).hp_bars.on == true, "(12.4 bars) a damaged file (not a boolean) changes nothing")
end

do -- (12.176) the exe's "Boss health bar" box: the bar at the top of the screen, apart from the bars over the heads
    local env = joiner({ max = 1000 }, 300)
    local function top_bar() return texts_have(env, "800 / 1000") end
    local function go(secs) for _ = 1, math.floor(secs / 0.5) do host_says(env, 800, 1000) live(env, 0.5) end frames_clean(env, 0.3) end
    go(1)
    check(top_bar(), "(12.176 boss bar) (control) on by default")
    env.files["re7mp_bossbar.json"] = { boss_bar = false, seq = 21 }
    go(3)
    check(not top_bar() and #bars_of(env) >= 1, "(12.176 boss bar) the box off: no boss bar, the bars over the heads stay")
    env.files["re7mp_healthbars.json"] = { health_bars = false, seq = 22 }
    env.files["re7mp_bossbar.json"] = { boss_bar = true, seq = 23 }
    go(3)
    check(top_bar() and not tag_drawn(env), "(12.176 boss bar) the other way round: the boss bar back, the tag over the head gone")
end

do -- the setting is remembered
    local env = joiner({ max = 1000 }, 300, { hp_bars = false })
    host_says(env, 800, 1000)
    frames_clean(env, 0.3)
    check(#bars_of(env) == 0, "(12.4 bars) hp_bars = false in the settings file: no bar")
    local env2 = joiner({ max = 1000 }, 300)
    run_ui(env2)
    live(env2, 3)
    local st = env2.files["re7mp/settings.json"]
    check(st and st.hp_bars == true and st.pool_garage == true, "(12.4 bars) the two new settings are saved (hp_bars, pool_garage): " .. tostring(st and st.hp_bars) .. " " .. tostring(st and st.pool_garage))
end

do -- the host: bars over its own enemies when the other player is here; none when alone
    local rec = { max = 1000 }
    local env = world("host", { pool_setup(rec), flow_setup({ num = 300 }), game_setup({}) })
    frames_clean(env, 0.5)
    local bg = bars_of(env)
    check(#bg >= 1, "(12.4 bars) the host draws bars over its own enemies (with the other player here): " .. #bg)
    local seen = {}
    for _, r in ipairs(env.rect_list or {}) do seen[#seen + 1] = r.w end
    check(#bg <= 14, "(12.4 bars) ...never more than 14 at once: " .. #bg)
end

-- V. the version label: release 0.12, build 12.4, alpha 2 (the alpha mark stays 2 until the owner says to move on)
do
    local env = world("host", { pool_setup({ max = 1000 }) })
    local d = health(env)
    local dbg = env.files["re7mp/debug.json"]
    check(dbg.release == "0.12", "(12.4) the debug file says release 0.12 (the build label is checked in the newest file and the older ones): " .. tostring(dbg.release))
end
