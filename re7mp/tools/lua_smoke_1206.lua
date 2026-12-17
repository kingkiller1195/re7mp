-- Checks of build 12.6 (release 0.12, alpha 2) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1206_file) with that file's helpers in one table.
--   RE7MP_ONLY_1206=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds, not minutes)
-- What the build changed in the SCRIPT (all of it AS THE FAKE GAME ANSWERS; nothing here has been seen in the real game). The other developer's story-cutscene and black-screen fixes:
--   1. THE STORY MOVE (the joiner is taken to the host's place for a cutscene) waits: not while the game loads, not for 12 s after a load, not in the middle of my own cutscene or just
--      after one, not when the two players are in different chapters, not further than 200 m; and after a long warp (over 30 m) the player is HELD at the place for 6 s (the floor
--      there may not be loaded: a fall of more than 1 m is put right, at most 60 times; if the floor never comes the player is put back where they were).
--   2. FORCE (playing the other player's cutscene here) has the same gates, and a load that starts drops what was waiting for the other player's cutscene.
--   3. STORY STEPS (matching the story numbers): 12 s after a load (was 8) and 8 s after my own cutscene.
--   4. AUTOMATIC STORY FLOW UPDATES: a check every 10 s that takes a part of mine that is behind the other player's forward (a box, remembered, off until ticked).
--   5. THE BLACK-SCREEN WATCHDOG: 25 s of black with nothing playing or loading is faded in with the game's own fade control, at most once a minute.
--   6. GO TO MY FRIEND'S CHAPTER: a button (press twice) and, when ticked, the joiner follows the host to a later chapter after 12 s.
--   V. the version label: release 0.12, build 12.6, alpha 2 (checked in the older files, next to the older label checks)
local H = ...
local check, Obj, make_go, vec = H.check, H.Obj, H.make_go, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, log_has, bump_remote, push_msgs, messages_of_kind = H.run_frames, H.run_ui, H.log_has, H.bump_remote, H.push_msgs, H.messages_of_kind
local calls_have, reset_calls, ui_has = H.calls_have, H.reset_calls, H.ui_has
local BTN_ONCE = "Catch up once (one pass now, then it stops)##matchonce"

local STORY_BOX = "Story sync: tell the other player when I start a cutscene, and show theirs (hooks app.GameManager.requestEvent). Not remembered"
local TELE_BOX = "JOINER: move me to the host's place when the host starts a cutscene (may drop you into rooms that are not loaded; you are put back if you fall). Not remembered"
local BOX_AUTO = "Story points: update them AUTOMATICALLY: every 5 s a check runs by itself and takes a part of mine that is BEHIND the other player's forward (never back), only in a quiet moment and only in the same chapter. Remembered##matchauto"
local BOX_FADE = "Black-screen watchdog: a screen that stays black for 25 s with nothing loading or playing is faded back in with the game's own fade control (at most once a minute; remembered)##fadewatch"
local BTN_CHAP = "Go to my friend's chapter##chapgo"
local BTN_CHAP2 = "PRESS AGAIN to load their chapter's start##chapgo"
local BOX_CHAP_AUTO = "JOINER: follow the host to a LATER chapter by itself, 12 s after the host gets there (one jump at a time; the game loads that chapter's start). On whenever Story sync is on##chapauto"

-- the FORCE box's text is read from the script itself (it is long and was changed more than once)
local FORCE_BOX
do
    local f = io.open(arg and arg[1] or "lua/re7mp.lua", "rb")
    local text = f and f:read("*a") or ""
    if f then f:close() end
    FORCE_BOX = text:match('imgui%.checkbox%("(FORCE %(BROKEN[^"]-)", S%.force%)')
end

local function live(env, secs)
    for _ = 1, math.floor(secs / 0.05 + 0.5) do
        run_frames(env, 0.05)
        bump_remote(env)
    end
end
local function health(env)
    live(env, 1.2)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    live(env, 0.6)
    return env.files["re7mp/debug.json"].health
end
-- a world with a game manager of its own (st: chapter, running cutscenes, loading, the jumps asked for) and, when flow is given, one story part (key 0x9fb77189) at flow.num
local function game_setup(st, flow)
    return function(env)
        st.n, st.playing, st.chapter, st.keys, st.jumps = st.n or 0, true, st.chapter or 3, {}, {}
        local gm = Obj.new("app.GameManager", {
            getChapterJumpDataKey = function(_, n) st.keys[#st.keys + 1] = n return "Chapter" .. tostring(n) .. "_Start" end,
            chapterJumpRequest = function(_, key, a, b) st.jumps[#st.jumps + 1] = { key = key, a = a, b = b } end,
        }, { _CurrentChapter = st.chapter, ["<IsSceneLoading>k__BackingField"] = false, RequestChapterJump = false, RequestPlayerChange = false,
            _GameEventMan = Obj.new("app.GameEventManager", {}, { RunningEventControllers = Obj.new("System.Collections.Generic.List`1<app.GameEventController>", { get_Count = function() return st.n end }) }) })
        st.gm = gm
        env.singletons["app.GameManager"] = gm
        env.singletons["app.MenuManager"] = Obj.new("app.MenuManager", { isPlayingEvent = function() return st.playing end })
        if flow then
            flow.sends = {}
            local flow_go = make_go("c03_1_MainFlow", vec(0, 0, 0), {})
            local ctrl = Obj.new("app.GameFlowActiveControl", { get_GameObject = function() return flow_go end, hasState = function(_, n) return n % 100 == 0 and n <= 1200 end,
                ["sendNo(System.Int32)"] = function(_, n) flow.sends[#flow.sends + 1] = n if not flow.ignore then flow.num = n end end }, { FlowEndNo = 1200 })
            local entry = Obj.new("Entry", {}, { key = 0x9fb77189, value = ctrl })
            local dict = Obj.new("System.Collections.Generic.Dictionary", {}, { _entries = { get_elements = function() return { entry } end }, _count = 1 })
            env.singletons["app.GameFlowFsmManager"] = Obj.new("app.GameFlowFsmManager", {
                ["getProgressiveNo(System.UInt32)"] = function() local n = flow.num return Obj.new("via.userdata.Variable", { get_CastS32 = function() return n end, get_S32 = function() return n end }) end,
                ["setProgressiveNo(System.UInt32, System.Int32)"] = function() end }, { Flows = dict })
        end
    end
end
local function world(role, setup, settings)
    local env = new_environment()
    build_world(env)
    if setup then setup(env) end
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
local function press(env, label)
    env.ui_press[label] = true
    run_ui(env)
end
local function pos(env) -- where my player is: x, y, z
    local p = env.player:call("get_Transform"):call("get_Position")
    return p.x, p.y, p.z
end
local function put(env, x, y, z) env.player:call("get_Transform"):call("set_Position", vec(x, y, z)) end
local function story_args(id, x, y, z)
    return { 0, Obj.new("app.GameManager", {}), Obj.new("System.String", { ["ToString()"] = function() return id end }), Obj.new("via.Transform", { get_Position = function() return vec(x, y, z) end }) }
end
local function say12(env, id, x, y, z, secs) -- the host starts a cutscene id, standing where the cutscene is
    push_msgs(env, { { 12, string.format("%s|%.2f|%.2f|%.2f|%.2f|%.2f|%.2f", id, x, y, z, x, y, z) } })
    live(env, secs or 0.5)
end
local function say18(env, chapter, num) -- the host's story number (part 0x9fb77189) and its chapter
    push_msgs(env, { { 18, string.format("s|%d|9fb77189:%d", chapter, num) } })
    live(env, 0.3)
end
-- a joiner with both story boxes ticked, in chapter 3 with a quiet game
local function joiner(st, flow, settings)
    local env = world("join", game_setup(st, flow), settings)
    live(env, 1.5)
    tick(env, STORY_BOX, true)
    tick(env, BOX_CHAP_AUTO, false) -- (12.14: ticking Story sync also ticks the automatic chapter follow; these checks are about the button and the move, so it is unticked again)
    tick(env, TELE_BOX, true)
    live(env, 0.5)
    return env
end

-- =============================================================================================
-- 1. THE STORY MOVE: the quiet case still moves; loading, 12 s after a load, my own cutscene, another chapter and a place too far away do not
-- =============================================================================================
do
    local st = { chapter = 3 }
    local env = joiner(st)
    reset_calls()
    say12(env, "c03e01_00", 20, 0, 30)
    check(calls_have("Pl0000.set_Position 20.00 0.05 30.00"), "(12.6 move) in a quiet moment, in the same game, the joiner is still moved to the host's place")
    live(env, 16) -- (the 15 s between two moves)

    -- loading
    st.gm.f["<IsSceneLoading>k__BackingField"] = true
    live(env, 1.5)
    reset_calls()
    say12(env, "c03e02_00", 50, 0, 30)
    check(not calls_have("Pl0000.set_Position") and log_has(env, "not moving to Bob's place: the game is loading here"), "(12.6 move) not while the game is loading")
    st.gm.f["<IsSceneLoading>k__BackingField"] = false
    live(env, 2.5) -- (the gate stays shut a second after the flag clears)
    say12(env, "c03e03_00", 50, 0, 30)
    check(not calls_have("Pl0000.set_Position") and log_has(env, "a load ended"), "(12.6 move) ...nor in the 12 s after it")
    live(env, 12)
    say12(env, "c03e04_00", 50, 0, 30)
    check(calls_have("Pl0000.set_Position 50.00 0.05 30.00"), "(12.6 move) ...but after them it is moved again")
    live(env, 16)

    -- my own cutscene
    st.n = 1
    live(env, 1)
    reset_calls()
    say12(env, "c03e05_00", 90, 0, 30)
    check(not calls_have("Pl0000.set_Position") and log_has(env, "not a quiet moment here (a cutscene is playing)"), "(12.6 move) not while my own cutscene is playing")
    st.n = 0
    live(env, 1)
    say12(env, "c03e06_00", 90, 0, 30)
    check(not calls_have("Pl0000.set_Position") and log_has(env, "not a quiet moment here (a cutscene just ended)"), "(12.6 move) ...nor just after it ended")
    live(env, 5)
    say12(env, "c03e07_00", 90, 0, 30)
    check(calls_have("Pl0000.set_Position 90.00 0.05 30.00"), "(12.6 move) ...but once it is over it moves")
    live(env, 16)

    -- another chapter
    st.gm.f._CurrentChapter = 5
    say18(env, 4, 100)
    reset_calls()
    say12(env, "c03e08_00", 100, 0, 30)
    check(not calls_have("Pl0000.set_Position") and log_has(env, "you are in chapter 5 and Bob is in chapter 4"), "(12.6 move) not when the host is in another chapter (their coordinates are another place)")
    say18(env, 5, 100)
    say12(env, "c03e09_00", 100, 0, 30)
    check(calls_have("Pl0000.set_Position 100.00 0.05 30.00"), "(12.6 move) ...and in the same chapter it moves")
    live(env, 16)

    -- too far
    reset_calls()
    say12(env, "c03e10_00", 400, 0, 30)
    check(not calls_have("Pl0000.set_Position") and log_has(env, "is too far to be a real place (the limit is 200 m)"), "(12.6 move) a place over 200 m away is not believed")
    local h = health(env)
    local g = h.story.move_guards
    check(g and g.loading == 1 and g.after_a_load >= 1 and g.not_quiet >= 2 and g.other_chapter == 1 and g.max_m == 200 and g.settle_s == 12, "(12.6 move) the file counts what held the move back: " .. tostring(g and (g.loading .. "/" .. g.after_a_load .. "/" .. g.not_quiet .. "/" .. g.other_chapter)))
end

-- =============================================================================================
-- 2. THE WARP HOLD: after a long warp a fall is put right for 6 s; with no floor in the end the player goes back
-- =============================================================================================
do
    local st = { chapter = 3 }
    local env = joiner(st)
    local ox, oy, oz = pos(env)
    reset_calls()
    say12(env, "c03e01_00", 60, 0, 60) -- 85 m away
    check(calls_have("Pl0000.set_Position 60.00 0.05 60.00"), "(12.6 hold) a long warp lands")
    put(env, 60, -3, 60) -- the floor is not loaded yet
    reset_calls()
    live(env, 0.3)
    check(calls_have("Pl0000.set_Position 60.00 0.05 60.00"), "(12.6 hold) a fall of more than 1 m within 6 s of a long warp is put right at the place")
    local x, y = pos(env)
    check(x == 60 and y > 0, "(12.6 hold) ...the player is back at the place")
    live(env, 7)
    local h = health(env)
    local g = h.story.move_guards
    check(g.holds_started == 1 and g.hold_fixes >= 1 and g.last_hold and g.last_hold.ended == "time", "(12.6 hold) the hold ends with the time and the file counts it: " .. tostring(g.last_hold and g.last_hold.ended))
    check(h.story.put_back == 0, "(12.6 hold) ...with nothing put back (the floor came)")
    -- a fall after the hold is over is nobody's business
    put(env, 60, -3, 60)
    reset_calls()
    live(env, 1)
    check(not calls_have("Pl0000.set_Position"), "(12.6 hold) after the hold nothing is corrected any more")

    -- the floor never comes
    live(env, 16)
    reset_calls()
    local sx, sy, sz = pos(env)
    say12(env, "c03e02_00", -60, 0, 60)
    for _ = 1, 70 do
        put(env, -60, -3, 60)
        live(env, 0.1)
    end
    check(calls_have(string.format("Pl0000.set_Position %.2f %.2f %.2f", sx, sy, sz)), "(12.6 hold) if the floor never comes the player is put back where they were")
    h = health(env)
    check(h.story.put_back == 1 and h.story.move_guards.last_hold.ended:find("put back", 1, true) ~= nil and log_has(env, "the floor did not load at the cutscene's place"), "(12.6 hold) ...and it is said and counted")

    -- my own cutscene takes over: the hold ends
    live(env, 16)
    local st2 = { chapter = 3 }
    local env2 = joiner(st2)
    say12(env2, "c03e01_00", 60, 0, 60)
    env2.hooks["app.GameManager.requestEvent"](story_args("c03e01_00", 60, 0, 60))
    live(env2, 0.3)
    put(env2, 60, -3, 60)
    reset_calls()
    live(env2, 0.5)
    check(not calls_have("Pl0000.set_Position"), "(12.6 hold) once the cutscene has started here the player is not held")
    check(health(env2).story.move_guards.last_hold.ended == "event or load", "(12.6 hold) ...and the hold says why it ended")

    -- a load drops it
    local st3 = { chapter = 3 }
    local env3 = joiner(st3)
    say12(env3, "c03e01_00", 60, 0, 60)
    st3.gm.f["<IsSceneLoading>k__BackingField"] = true
    live(env3, 1)
    local h3 = health(env3)
    check(h3.story.force_guard.dropped_on_load >= 1 and log_has(env3, "a load started: what was waiting for the other player's cutscene"), "(12.6 hold) a load that starts drops what was waiting for the other player's cutscene")
end


-- =============================================================================================
-- 3. FORCE (playing the other player's cutscene here): the same gates, with the reasons written down
-- =============================================================================================
do
    check(FORCE_BOX ~= nil, "(12.6 force) the FORCE box's text was found in the script")
    local st = { chapter = 3 }
    local env = world("join", game_setup(st))
    live(env, 1.5)
    tick(env, STORY_BOX, true)
    tick(env, FORCE_BOX or "?", true)
    live(env, 0.5)
    st.gm.f["<IsSceneLoading>k__BackingField"] = true
    live(env, 1.5)
    say12(env, "c03e02_00", 50, 0, 30)
    check(log_has(env, "the game is loading here"), "(12.6 force) not while the game is loading")
    st.gm.f["<IsSceneLoading>k__BackingField"] = false
    live(env, 2.5)
    say12(env, "c03e03_00", 50, 0, 30)
    check(log_has(env, "nothing of theirs starts for 12 s after a load"), "(12.6 force) ...nor in the 12 s after a load")
    live(env, 12)
    st.gm.f._CurrentChapter = 5
    say18(env, 4, 100)
    say12(env, "c03e04_00", 50, 0, 30)
    check(log_has(env, "you are in chapter 5 and they are in chapter 4"), "(12.6 force) ...nor from another chapter")
    st.gm.f._CurrentChapter = 4
    st.n = 1
    live(env, 1)
    say12(env, "c03e05_00", 50, 0, 30)
    check(log_has(env, "not a quiet moment here (a cutscene is playing)"), "(12.6 force) ...nor in the middle of my own cutscene")
    st.n = 0
    live(env, 6)
    say12(env, "c03e06_00", 50, 0, 30)
    check(not log_has(env, "attempt to") and not log_has(env, "error"), "(12.6 force) in a quiet moment the gates do not raise an error")
    local h = health(env)
    check(h.story.force_guard.holds_back >= 4, "(12.6 force) the file counts what held it back: " .. tostring(h.story.force_guard.holds_back))
end

-- =============================================================================================
-- 4. STORY STEPS: 12 s after a load and 8 s after my own cutscene
-- =============================================================================================
do
    local st, flow = { chapter = 3 }, { num = 100 }
    local env = world("join", game_setup(st, flow))
    live(env, 2.5)
    say18(env, 3, 100)
    st.gm.f["<IsSceneLoading>k__BackingField"] = true
    live(env, 1.5)
    st.gm.f["<IsSceneLoading>k__BackingField"] = false
    live(env, 1.5)
    say18(env, 3, 300) -- the host moved on
    press(env, BTN_ONCE)
    live(env, 3)
    local h = health(env)
    check(#flow.sends == 0 and h.story_match.waiting_because == "a load just ended", "(12.6 steps) a story step waits after a load: " .. tostring(h.story_match.waiting_because))
    live(env, 9)
    check(#flow.sends >= 1, "(12.6 steps) ...and is taken once the 12 s are over")
    live(env, 6)
    h = health(env)
    check(flow.num == 300 and (h.story_match.catch_up_pass_asked == false), "(12.6 steps) ...up to the host's number, and the pass ends: " .. tostring(flow.num))

    -- my own cutscene
    say18(env, 3, 500)
    st.n = 1
    live(env, 1)
    press(env, BTN_ONCE)
    live(env, 3)
    local before = #flow.sends
    check(before >= 1 and flow.num == 300, "(12.6 steps) not during my own cutscene")
    st.n = 0
    live(env, 4.6)
    h = health(env)
    local w = h.story_match.waiting_because
    check(#flow.sends == before and type(w) == "string" and w:find("my own cutscene ended", 1, true) ~= nil, "(12.6 steps) ...nor for 8 s after it: " .. tostring(w))
    live(env, 4)
    check(#flow.sends > before, "(12.6 steps) ...and after them the step is taken")
end

-- =============================================================================================
-- 5. AUTOMATIC STORY FLOW UPDATES: a check every 10 s (remembered box, off until ticked)
-- =============================================================================================
do
    local st, flow = { chapter = 3 }, { num = 100 }
    local env = world("join", game_setup(st, flow), { story_auto = true })
    live(env, 2.5)
    say18(env, 3, 100)
    local h = health(env)
    check(h.story_match.automatic.on == true and h.story_match.automatic.check_every_s == 5, "(12.6 auto) the box is remembered (12.20: a check every 5 s, it was 10): it is on at the start")
    say18(env, 3, 300)
    check(#flow.sends == 0, "(12.6 auto) the first check is 10 s in, not at once")
    live(env, 12)
    check(#flow.sends >= 1, "(12.6 auto) a check ran by itself and took a step with nobody pressing anything: " .. #flow.sends)
    live(env, 6)
    h = health(env)
    local a = h.story_match.automatic
    check(flow.num == 300 and a.checks >= 1 and a.steps_taken >= 1, "(12.6 auto) ...up to the host's number; the file counts the checks and the steps: " .. tostring(a.checks) .. "/" .. tostring(a.steps_taken))
    -- a check in a moment that is not quiet ends, and the next one is 10 s later
    st.n = 1
    say18(env, 3, 700)
    live(env, 11)
    local sends = #flow.sends
    h = health(env)
    check(h.story_match.automatic.ended_not_quiet >= 1 and #flow.sends == sends and flow.num == 300, "(12.6 auto) a check that finds a cutscene playing takes nothing and ends: " .. tostring(h.story_match.automatic.ended_not_quiet))
    st.n = 0
    live(env, 26)
    check(flow.num > 300, "(12.6 auto) ...and a later check, when it is quiet again, takes the step")
    -- unticking
    tick(env, BOX_AUTO, false)
    live(env, 3) -- (the settings are written a moment after a change)
    check(env.files["re7mp/settings.json"] and env.files["re7mp/settings.json"].story_auto == false, "(12.6 auto) the box is saved as off")
    say18(env, 3, 900)
    local n0 = #flow.sends
    live(env, 25)
    check(#flow.sends == n0, "(12.6 auto) ...and then nothing is taken by itself")

    -- off at the first start
    local st2, flow2 = { chapter = 3 }, { num = 100 }
    local env2 = world("join", game_setup(st2, flow2))
    live(env2, 2.5)
    say18(env2, 3, 300)
    live(env2, 25)
    check(#flow2.sends == 0, "(12.6 auto) without the box ticked nothing is taken by itself")
    tick(env2, BOX_AUTO, true)
    live(env2, 12)
    check(#flow2.sends >= 1, "(12.6 auto) ticking the box starts it")
    check(env2.files["re7mp/settings.json"] and env2.files["re7mp/settings.json"].story_auto == true, "(12.6 auto) ...and it is remembered")
end

-- (12.20) A PART THAT FELL IS PULLED FORWARD AGAIN: the 27 Nov files had both numbers fall within a second of a scene load (the friend 300 -> 50, the owner 300 -> 200); the fall was read as a
-- checkpoint ("left alone until the other player's number moves"), the other number never moved again, and the friend stayed at 50 against 200 for good. Now a fallen part is left alone for
-- 30 s (the load settles), then pulled forward again if it is still behind in the same chapter, at most 3 times; the other player's number moving starts the count again.
do
    local st, flow = { chapter = 3 }, { num = 100 }
    local env = world("join", game_setup(st, flow), { story_auto = true })
    live(env, 2.5)
    say18(env, 3, 300)
    live(env, 22)
    check(flow.num == 300, "(12.20 fall) the part is taken up to the other player's 300 first: " .. tostring(flow.num))
    local sends0 = #flow.sends
    flow.num = 100 -- a load rewinds it
    live(env, 22)
    check(#flow.sends == sends0 and flow.num == 100, "(12.20 fall) 22 s after the fall nothing is sent yet (the load settles for 30 s): " .. sends0 .. " -> " .. #flow.sends)
    live(env, 22)
    local h = health(env)
    check(flow.num == 300 and #flow.sends > sends0, "(12.20 fall) after 30 s the part is still behind the other player's 300 and is pulled forward again: now " .. tostring(flow.num))
    check(h.story_match.counts.pulled_again == 1, "(12.20 fall) ...and the file counts it: pulled_again " .. tostring(h.story_match.counts.pulled_again))
    -- the game keeps rewinding it: after the third time the part is left alone (no endless pulling)
    for _ = 1, 2 do
        flow.num = 100
        live(env, 55)
    end
    h = health(env)
    check(h.story_match.counts.pulled_again == 3 and flow.num == 300, "(12.20 fall) pulled again 3 times in all: " .. tostring(h.story_match.counts.pulled_again) .. ", number " .. tostring(flow.num))
    local n1 = #flow.sends
    flow.num = 100
    live(env, 80)
    check(#flow.sends == n1 and flow.num == 100, "(12.20 fall) a part rewound a fourth time is left alone: sends " .. n1 .. " -> " .. #flow.sends .. ", number " .. tostring(flow.num))
    -- the other player's number moving starts it again
    push_msgs(env, { { 18, "n|3|9fb77189|400|300" } }) -- (a change message: the number moved from 300 to 400)
    live(env, 15)
    check(flow.num == 400, "(12.20 fall) ...until the other player's number moves: then the part is taken forward again: " .. tostring(flow.num))
    check(not log_has(env, "script error"), "(12.20 fall) no script error")
end
do -- a part that is NOT behind after the fall is not touched
    local st, flow = { chapter = 3 }, { num = 300 }
    local env = world("join", game_setup(st, flow), { story_auto = true })
    live(env, 2.5)
    say18(env, 3, 200)
    flow.num = 250
    live(env, 2)
    flow.num = 220 -- a fall, but still ahead of the other player's 200
    live(env, 70)
    check(#flow.sends == 0 and flow.num == 220, "(12.20 fall) a fallen part that is still ahead of the other player is never moved: sends " .. #flow.sends .. ", number " .. tostring(flow.num))
end

-- =============================================================================================
-- 6. THE BLACK-SCREEN WATCHDOG
-- =============================================================================================
local function fade_setup(f)
    return function(env)
        f.asked, f.v, f.v2, f.asked2 = 0, f.v or 0, 2, 0
        local comps = {}
        local go = make_go("Fade_In_Out_Black", vec(0, 0, 0), comps)
        local go2 = make_go("Fade_White_Other", vec(0, 0, 0), {})
        local fc = Obj.new("app.FadeControl", { get_GameObject = function() return go end, get_FadeState = function() return f.v end,
            requestFadeIn = function() f.asked = f.asked + 1 if not f.stuck then f.v = 0 end end })
        local fc2 = Obj.new("app.FadeControl", { get_GameObject = function() return go2 end, get_FadeState = function() return f.v2 end, requestFadeIn = function() f.asked2 = f.asked2 + 1 end })
        comps[1] = fc
        local orig = env.scene.m["findComponents(System.Type)"]
        env.scene.m["findComponents(System.Type)"] = function(self, t)
            if t == "app.FadeControl" then return { get_elements = function() return { fc2, fc } end } end
            return orig(self, t)
        end
    end
end
local function both(a, b) return function(env) a(env) b(env) end end
do
    local st, f = { chapter = 3 }, { v = 0 }
    local env = world("join", both(game_setup(st), fade_setup(f)))
    live(env, 3)
    f.v = 2
    live(env, 20)
    check(f.asked == 0, "(12.6 fade) a screen that has been black for 20 s is left alone")
    live(env, 8)
    check(f.asked == 1 and f.asked2 == 0, "(12.6 fade) after 25 s black, with nothing playing, the game's own fade control is asked to fade in (the other fade is not touched)")
    check(log_has(env, "fade: the screen stayed black for 25 s with nothing playing: faded back in"), "(12.6 fade) ...and the journal says so")
    local h = health(env)
    local w = h.fade_watchdog
    check(w.found == true and w.object == "Fade_In_Out_Black" and w.fired == 1 and w.state_now == 0, "(12.6 fade) the file says what it found and that it fired: " .. tostring(w.object) .. " " .. tostring(w.fired))
    -- stuck: it asks again only after a minute
    f.stuck, f.v = true, 2
    live(env, 40)
    check(f.asked == 1, "(12.6 fade) a second time not within a minute (the black stays but it is not asked again): " .. f.asked)
    live(env, 40)
    check(f.asked == 2, "(12.6 fade) ...but after the minute it asks again: " .. f.asked)
    -- the box off
    tick(env, BOX_FADE, false)
    f.stuck, f.v = false, 2
    live(env, 100)
    check(f.asked == 2, "(12.6 fade) with the box unticked it never fires: " .. f.asked)
    check(env.files["re7mp/settings.json"] and env.files["re7mp/settings.json"].fade_watchdog == false, "(12.6 fade) ...and the box is remembered as off")
end
do
    -- a black screen that belongs to a load, a cutscene or a missing friend is not stuck
    local st, f = { chapter = 3 }, { v = 0 }
    local env = world("join", both(game_setup(st), fade_setup(f)))
    live(env, 3)
    f.v = 2
    st.gm.f["<IsSceneLoading>k__BackingField"] = true
    live(env, 40)
    check(f.asked == 0, "(12.6 fade) black during a load: left alone")
    st.gm.f["<IsSceneLoading>k__BackingField"] = false
    live(env, 20)
    check(f.asked == 0, "(12.6 fade) ...and the 25 s start again after the load")
    live(env, 12)
    check(f.asked == 1, "(12.6 fade) ...then it fires")
    local st2, f2 = { chapter = 3 }, { v = 0 }
    local env2 = world("join", both(game_setup(st2), fade_setup(f2)))
    f2.v, st2.n = 2, 1
    live(env2, 40)
    check(f2.asked == 0, "(12.6 fade) black during my own cutscene: left alone")
    local st3, f3 = { chapter = 3 }, { v = 0 }
    local env3 = world("join", both(game_setup(st3), fade_setup(f3)))
    f3.v = 2
    for _ = 1, 800 do run_frames(env3, 0.05) end -- (nobody bumps the other player: they are gone)
    check(f3.asked == 0, "(12.6 fade) black with the other player gone: left alone")
    -- FORCE does not start a scene on a black screen
    local st4, f4 = { chapter = 3 }, { v = 0 }
    local env4 = world("join", both(game_setup(st4), fade_setup(f4)))
    live(env4, 2)
    tick(env4, STORY_BOX, true)
    tick(env4, FORCE_BOX or "?", true)
    f4.v = 2
    live(env4, 4)
    say12(env4, "c03e02_00", 50, 0, 30)
    check(log_has(env4, "the screen is faded out here"), "(12.6 fade) FORCE does not start the other player's cutscene while the screen is faded out")
end
do
    -- the last session ended inside the fade call: the watchdog is off this time
    local st, f = { chapter = 3 }, { v = 0 }
    local env = new_environment()
    build_world(env)
    both(game_setup(st), fade_setup(f))(env)
    env.files["re7mp/lastcall.json"] = { session = "an older session", stage = "fade", call = "requestFadeIn on Fade_In_Out_Black", time = os.time() }
    load_script(env)
    host_role_files(env, "join", "tcp")
    live(env, 3)
    f.v = 2
    live(env, 40)
    local h = health(env)
    check(f.asked == 0 and h.fade_watchdog.disabled == true and h.fade_watchdog.previous_session_ended_inside_it == true, "(12.6 fade) after a session that ended inside the fade call the watchdog stays off")
end

-- =============================================================================================
-- 7. GO TO MY FRIEND'S CHAPTER
-- =============================================================================================
do
    local st = { chapter = 4 }
    local env = joiner(st)
    press(env, BTN_CHAP)
    check(#st.jumps == 0 and log_has(env, "I do not know which chapter the other player is in"), "(12.6 chapter) without knowing their chapter the button does nothing")
    say18(env, 13, 500)
    press(env, BTN_CHAP)
    check(#st.jumps == 0 and log_has(env, "press the button again within 5 s to load Chapter123 (13)"), "(12.6 chapter) the first press only says what it would do")
    press(env, BTN_CHAP2)
    check(#st.jumps == 1 and st.keys[1] == 13 and st.jumps[1].key == "Chapter13_Start" and st.jumps[1].a == false and st.jumps[1].b == "", "(12.6 chapter) the second press asks the game for their chapter's start (key, false, \"\")")
    check(log_has(env, "asked the game to load Chapter123 (13): the button") and env.files["re7mp/lastcall.json"].stage == "clean", "(12.6 chapter) ...says so, and the breadcrumb is clean afterwards")
    live(env, 1)
    press(env, BTN_CHAP)
    press(env, BTN_CHAP2)
    check(#st.jumps == 1 and log_has(env, "a jump was asked for"), "(12.6 chapter) one jump at a time: not again within 10 s")
    live(env, 11)
    press(env, BTN_CHAP)
    live(env, 6) -- (more than 5 s: the first press has lapsed)
    press(env, BTN_CHAP)
    check(#st.jumps == 1, "(12.6 chapter) a press after the 5 s are over only arms it again")
    press(env, BTN_CHAP2)
    check(#st.jumps == 2, "(12.6 chapter) ...and the next one jumps")
    -- a load
    live(env, 11)
    st.gm.f["<IsSceneLoading>k__BackingField"] = true
    live(env, 3)
    press(env, BTN_CHAP)
    press(env, BTN_CHAP2)
    check(#st.jumps == 2 and log_has(env, "not asked for Chapter123 (the button): the game is loading"), "(12.6 chapter) not while the game is loading")
    live(env, 125) -- a load that never ends: the button may be used
    say18(env, 13, 500) -- (the host tells its numbers again every 10 s; a chapter heard more than a minute ago is not believed)
    press(env, BTN_CHAP)
    press(env, BTN_CHAP2)
    check(#st.jumps == 3, "(12.6 chapter) ...but a load that has lasted two minutes does not lock the button")
    local h = health(env)
    check(h.chapter_follow.jumps_asked_for == 3 and h.chapter_follow.their_chapter == 13 and h.chapter_follow.last_jump.chapter == 13, "(12.6 chapter) the file counts the jumps and says where the other player is")
    check(h.chapter_follow.auto_follow == false, "(12.6 chapter) the automatic follow is off at the start")
end
do
    -- the joiner follows the host to a later chapter by itself, when ticked, 12 s after, never back
    local st = { chapter = 4 }
    local env = joiner(st)
    tick(env, BOX_CHAP_AUTO, true)
    say18(env, 13, 500)
    live(env, 8)
    check(#st.jumps == 0, "(12.6 chapter) the automatic follow waits for 12 s")
    live(env, 6)
    check(#st.jumps == 1 and st.keys[1] == 13, "(12.6 chapter) ...then asks for the host's chapter")
    local sf = env.files["re7mp/settings.json"] or {}
    local bad = {}
    for k in pairs(sf) do if tostring(k):lower():find("chap", 1, true) then bad[#bad + 1] = k end end
    check(#bad == 0, "(12.6 chapter) the follow box is not remembered (" .. table.concat(bad, ",") .. ")")
    local st2 = { chapter = 13 }
    local env2 = joiner(st2)
    tick(env2, BOX_CHAP_AUTO, true)
    say18(env2, 4, 500)
    live(env2, 30)
    check(#st2.jumps == 0, "(12.6 chapter) never back to an earlier chapter")
    local st3 = { chapter = 4 }
    local env3 = joiner(st3)
    say18(env3, 13, 500)
    live(env3, 30)
    check(#st3.jumps == 0, "(12.6 chapter) with the box unticked nothing is asked for")
    local st4 = { chapter = 4 }
    local env4 = world("host", game_setup(st4))
    live(env4, 2)
    tick(env4, BOX_CHAP_AUTO, true)
    say18(env4, 13, 500)
    live(env4, 30)
    check(#st4.jumps == 0, "(12.6 chapter) the host never follows the joiner")
    -- the last session ended inside a jump
    local st5 = { chapter = 4 }
    local env5 = new_environment()
    build_world(env5)
    game_setup(st5)(env5)
    env5.files["re7mp/lastcall.json"] = { session = "an older session", stage = "jump", call = "chapterJumpRequest Chapter13_Start (the button)", time = os.time() }
    load_script(env5)
    host_role_files(env5, "join", "tcp")
    live(env5, 2)
    say18(env5, 13, 500)
    press(env5, BTN_CHAP)
    press(env5, BTN_CHAP2)
    check(#st5.jumps == 0 and log_has(env5, "the last session ended inside a chapter jump"), "(12.6 chapter) after a session that ended inside a jump, jumps stay off")
end

-- =============================================================================================
-- V. the labels
-- =============================================================================================
do
    local env = world("host", nil)
    live(env, 1)
    health(env)
    local dbg = env.files["re7mp/debug.json"]
    check(dbg.release == "0.12" and dbg.build == "12.67", "(12.6, moved on) release 0.12, build 12.9: " .. tostring(dbg.release) .. " / " .. tostring(dbg.build))
    local fh = io.open("lua/re7mp.lua", "rb")
    local head = fh and fh:read(16384) or ""
    if fh then fh:close() end
    check(head:find('BUILD = "12.67"', 1, true) and head:find('ALPHA = "103"', 1, true) and head:find('RELEASE = "0.12"', 1, true), "(12.6) the labels re7mp.exe reads are in the first 16 KB: RELEASE 0.12, BUILD 12.6, ALPHA 2")
end
