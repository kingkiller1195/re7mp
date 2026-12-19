-- Checks of build 12.24 (release 0.12, alpha 6) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1224_file).
--   RE7MP_ONLY_1224=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- This file covers THE STORY CHECK AFTER A SAVE IS LOADED (CFG.loadcheck), as the fake game answers; NOT seen in the real game. The owner (27 Nov 16:28): "when a save is loaded, we should do a
-- story check for chapters and story points for both players and catch up if we can". The check waits for the load to end and settle (14 s) and for the other player and both chapters, then:
--   * same chapter       -> the story parts where the other player is ahead are caught up (one pass of the existing "catch up once"), or "the story points agree"
--   * I am behind        -> the game is asked to load their chapter (the existing chapter jump, with all of its gates); the check runs again after that load
--   * I am ahead         -> nothing is done here (their game does it on its own check)
--   * outside the order  -> left alone
-- Switches (remembered): load_check, load_check_jump. The block / guarded-hit legs checks are in the 10.14 and 10.10 sections of lua_smoke.lua; the enemy and player bank tables in the
-- 9.41 and 10.1 sections.
local H = ...
local check, Obj, make_td, make_go, vec = H.check, H.Obj, H.make_td, H.make_go, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, log_has, bump_remote, push_msgs = H.run_frames, H.run_ui, H.log_has, H.bump_remote, H.push_msgs

local BOX_FADE = "Black-screen watchdog: a screen that stays black for 25 s with nothing loading or playing is faded back in with the game's own fade control (at most once a minute; remembered)##fadewatch"

-- secs of game time in steps; the other player's side is bumped each frame unless away is true (then they have gone quiet)
local function live(env, secs, step, away)
    step = step or 0.05
    for _ = 1, math.floor(secs / step + 0.5) do
        run_frames(env, step)
        if not away then bump_remote(env) end
    end
end
local function health(env, away)
    live(env, 1.2, 0.05, away)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    live(env, 0.6, 0.05, away)
    return env.files["re7mp/debug.json"].health
end
-- the other player's story number for part 0x9fb77189 and the chapter it is in (message kind 18), believed for 60 s
local function hear(env, chapter, num)
    push_msgs(env, { { 18, string.format("s|%d|9fb77189:%d", chapter, num) } })
    live(env, 0.3)
end
-- game time that goes on for secs while the other player keeps telling their numbers every 10 s (they are believed for 60 s only)
local function keep(env, secs, chapter, num)
    local left = secs
    while left > 0 do
        hear(env, chapter, num)
        local t = math.min(left, 9.7)
        live(env, t)
        left = left - 10
    end
end
-- a game with a manager of its own: st (chapter, running cutscenes, the jumps asked for) and, when flow is given, one story part (key 0x9fb77189) at flow.num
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
-- role (join / host), the game (st, flow), remembered settings, and whether the other player is here from the start (away = false) or has not turned up yet.
-- A save is loaded right after the start: the game's loading flag is on for 1.5 s (the fake game's player object never changes its address, which is what the real one does at a load).
local function world(role, st, flow, settings, away)
    local env = new_environment()
    build_world(env)
    game_setup(st, flow)(env)
    if settings then env.files["re7mp/settings.json"] = settings end
    load_script(env)
    host_role_files(env, role, "tcp")
    live(env, 1.0, 0.05, away)
    st.gm.f["<IsSceneLoading>k__BackingField"] = true
    live(env, 1.5, 0.05, away)
    st.gm.f["<IsSceneLoading>k__BackingField"] = false
    live(env, 1.5, 0.05, away)
    return env
end

-- =============================================================================================
-- 1. BEHIND: I am in Chapter 4 and the other player is in Chapter 13 (later): the game is asked for their chapter, once, 14 s after the load and not before
-- =============================================================================================
do
    local st = { chapter = 4 }
    local env = world("join", st)
    keep(env, 8, 13, 500)
    local h = health(env)
    check(#st.jumps == 0 and h.load_check.running and h.load_check.running.started_by == "my game loaded", "(12.24 behind) a check started with the load and nothing is asked before the load has settled: " .. tostring(h.load_check.running and h.load_check.running.waiting))
    check(h.load_check.running and tostring(h.load_check.running.waiting):find("settling after the load", 1, true) ~= nil, "(12.24 behind) ...it says it is settling: " .. tostring(h.load_check.running and h.load_check.running.waiting))
    keep(env, 24, 13, 500)
    check(#st.jumps == 1 and st.keys[1] == 13 and st.jumps[1].key == "Chapter13_Start", "(12.24 behind) then the game is asked to load their chapter's start (once): " .. #st.jumps .. " jumps")
    check(log_has(env, "a save was loaded and the other player is in a later chapter"), "(12.24 behind) ...and the journal says why")
    h = health(env)
    local lc = h.load_check
    check(lc.counts.checks == 1 and lc.counts.behind == 1 and lc.counts.jumps_asked == 1 and lc.running == nil and lc.history[1] and lc.history[1].jump and lc.history[1].jump.to == 13,
        "(12.24 behind) the file counts it and keeps the result: checks " .. tostring(lc.counts.checks) .. ", behind " .. tostring(lc.counts.behind) .. ", jumps " .. tostring(lc.counts.jumps_asked))
    keep(env, 40, 13, 500)
    check(#st.jumps == 1, "(12.24 behind) no second jump from the same check: " .. #st.jumps)
end

-- the host does the same (both players run it: the one that is behind is the one that moves)
do
    local st = { chapter = 4 }
    local env = world("host", st)
    keep(env, 34, 13, 500)
    check(#st.jumps == 1 and st.keys[1] == 13, "(12.24 behind) the host that is behind jumps too: " .. #st.jumps)
end

-- =============================================================================================
-- 2. AHEAD / OUTSIDE THE ORDER / SWITCHED OFF
-- =============================================================================================
do
    local st = { chapter = 13 }
    local env = world("join", st)
    keep(env, 34, 4, 500)
    local h = health(env)
    check(#st.jumps == 0 and h.load_check.counts.ahead == 1 and tostring(h.load_check.last):find("earlier", 1, true) ~= nil, "(12.24 ahead) I am ahead of the other player: nothing is done here: " .. tostring(h.load_check.last))
end
do
    local st = { chapter = 3 } -- (chapter 3 is not one of the chapters of the main order)
    local env = world("join", st)
    keep(env, 34, 4, 500)
    local h = health(env)
    check(#st.jumps == 0 and h.load_check.counts.not_in_order == 1 and tostring(h.load_check.last):find("not both in the main order", 1, true) ~= nil, "(12.24 order) a chapter outside the main order is left alone: " .. tostring(h.load_check.last))
end
do
    local st = { chapter = 4 }
    local env = world("join", st, nil, { load_check_jump = false })
    keep(env, 34, 13, 500)
    local h = health(env)
    check(#st.jumps == 0 and h.load_check.chapter_jump == false and tostring(h.load_check.last):find("switched off", 1, true) ~= nil, "(12.24 switch) with the chapter jump switched off nothing is asked for: " .. tostring(h.load_check.last))
    -- remembered: the next settings rewrite (a remembered box changes) still carries the key
    env.check_override[BOX_FADE] = false
    run_ui(env)
    run_ui(env)
    live(env, 1)
    local sf = env.files["re7mp/settings.json"] or {}
    check(sf.load_check_jump == false and sf.load_check == true, "(12.24 switch) both switches are in the settings file: chapters " .. tostring(sf.load_check_jump) .. ", check " .. tostring(sf.load_check))
end
do
    local st = { chapter = 4 }
    local env = world("join", st, nil, { load_check = false })
    keep(env, 34, 13, 500)
    local h = health(env)
    check(#st.jumps == 0 and h.load_check.on == false and h.load_check.counts.checks == 0, "(12.24 switch) with the whole check switched off nothing is compared or asked for: checks " .. tostring(h.load_check.counts.checks))
end

-- =============================================================================================
-- 3. THE CHAPTER JUMP HAS ITS OWN GATES: not in a cutscene; it waits and goes ahead when the game is quiet
-- =============================================================================================
do
    local st = { chapter = 4, n = 1 } -- a cutscene is running
    local env = world("join", st)
    keep(env, 30, 13, 500)
    local h = health(env)
    check(#st.jumps == 0 and h.load_check.counts.jump_refused >= 1 and h.load_check.running and tostring(h.load_check.running.waiting):find("not possible now", 1, true) ~= nil,
        "(12.24 gates) in a cutscene the jump is refused and the check keeps waiting: refused " .. tostring(h.load_check.counts.jump_refused) .. " / " .. tostring(h.load_check.running and h.load_check.running.waiting))
    st.n = 0
    keep(env, 40, 13, 500)
    check(#st.jumps == 1 and st.keys[1] == 13, "(12.24 gates) ...and once the cutscene is over it is asked: " .. #st.jumps)
end

-- =============================================================================================
-- 4. THE STORY POINTS: the same chapter, a part where the other player is ahead is caught up; when all agree nothing is sent
-- =============================================================================================
do
    local st, flow = { chapter = 3 }, { num = 100 }
    local env = world("join", st, flow)
    keep(env, 8, 3, 300)
    check(#flow.sends == 0, "(12.24 story) nothing is sent before the load has settled: " .. #flow.sends)
    keep(env, 40, 3, 300)
    local h = health(env)
    check(flow.num == 300 and #flow.sends >= 1, "(12.24 story) the same chapter, the other player is ahead: my story number is brought up to theirs: " .. tostring(flow.num))
    check(h.load_check.counts.same_chapter == 1 and h.load_check.counts.story_passes == 1 and tostring(h.load_check.last):find("story part(s) were behind", 1, true) ~= nil,
        "(12.24 story) ...one pass, and the file says what was behind: " .. tostring(h.load_check.last))
    check(h.load_check.history[1] and h.load_check.history[1].parts and h.load_check.history[1].parts.behind == 1, "(12.24 story) ...the parts that were behind are listed")
end
do
    local st, flow = { chapter = 3 }, { num = 300 }
    local env = world("join", st, flow)
    keep(env, 34, 3, 300)
    local h = health(env)
    check(#flow.sends == 0 and tostring(h.load_check.last):find("the story points agree", 1, true) ~= nil, "(12.24 story) the same numbers: nothing is sent, and it says they agree: " .. tostring(h.load_check.last))
end
do
    local st, flow = { chapter = 3 }, { num = 500 } -- I am ahead in the story: never taken back
    local env = world("join", st, flow)
    keep(env, 34, 3, 300)
    check(#flow.sends == 0 and flow.num == 500, "(12.24 story) when I am ahead of the other player my number is not changed: " .. tostring(flow.num))
end

-- =============================================================================================
-- 5. THE OTHER PLAYER IS NOT HERE: the check waits (at most 150 s); a player that arrives later starts a new check
-- =============================================================================================
do
    local st = { chapter = 4 }
    local env = world("join", st, nil, nil, true)
    live(env, 24, 0.25, true)
    local h = health(env, true)
    check(#st.jumps == 0 and h.load_check.running and tostring(h.load_check.running.waiting):find("other player is not here", 1, true) ~= nil, "(12.24 away) with nobody here the check waits: " .. tostring(h.load_check.running and h.load_check.running.waiting))
    -- they arrive in the 150 s
    keep(env, 44, 13, 500)
    check(#st.jumps == 1 and st.keys[1] == 13, "(12.24 away) ...and when they turn up the same check goes on: " .. #st.jumps)
end
do
    local st = { chapter = 4 }
    local env = world("join", st, nil, nil, true)
    live(env, 165, 0.5, true)
    local h = health(env, true)
    check(h.load_check.counts.gave_up == 1 and tostring(h.load_check.last):find("gave up after 150 s", 1, true) ~= nil and #st.jumps == 0, "(12.24 away) after 150 s with nobody it gives up: " .. tostring(h.load_check.last))
    -- a player who arrives after that starts a new check ("the other player arrived")
    keep(env, 44, 13, 500)
    h = health(env)
    check(h.load_check.counts.started_by_peer == 1 and #st.jumps == 1, "(12.24 away) ...and one that arrives later starts a new check: by arrival " .. tostring(h.load_check.counts.started_by_peer) .. ", jumps " .. #st.jumps)
end
