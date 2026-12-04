-- Checks of build 12.3 (release 0.12, alpha 2) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1203_file) with that file's helpers in one table.
--   RE7MP_ONLY_1203=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds, not minutes)
-- What the build changed in the SCRIPT (all of it AS THE FAKE GAME ANSWERS; nothing here has been seen in the real game):
--   1. FORCE (the other player's cutscene played here) calls the game's event manager first: GameEventManager.requestEvent(name, nil, false), the call the other mod's story
--      gimmick report says starts a cutscene at once; the old static GameManager.requestEvent(name, transform, null, null) (it threw inside the game 3 times out of 3) is the
--      fallback when the manager or that exact method is not reachable. An answer of nothing is checked 2.5 s later (is a cutscene running?).
--   2. (the garage flag trail is checked in tools/lua_smoke_1019.lua, section 12, where the fake car is)
--   V. the version label: release 0.12, build 12.3, alpha 2 (checked in the older files, next to the older label checks)
local H = ...
local check, Obj, make_td, make_go, vec = H.check, H.Obj, H.make_td, H.make_go, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local push_msgs, run_frames, run_ui, bump_remote = H.push_msgs, H.run_frames, H.run_ui, H.bump_remote

local function live(env, secs, step)
    step = step or 0.05
    for _ = 1, math.floor(secs / step + 0.5) do
        run_frames(env, step, step)
        bump_remote(env)
    end
end

local STORY_BOX = "Story sync: tell the other player when I start a cutscene, and show theirs (hooks app.GameManager.requestEvent). Not remembered"
local FORCE_BOX = "FORCE (BROKEN so far: all 3 calls in the 9.38 log made the game throw an ArgumentNullException inside requestEvent and leave the scene half started, Mia standing frozen; it switches itself off at the first 'no'): PLAY the cutscene the other player starts in my game. Not remembered"
local EM_SIG = "requestEvent(System.String, via.Transform, System.Boolean)"
local PAY = "c03e03_00|5.00|0.00|5.00|6.00|1.00|4.00" -- Bob stands at (5, 0, 5); the game's transform for the cutscene was at (6, 1, 4); I stand at (0, 0, 0)

-- a world whose static app.GameManager.requestEvent records what it is given and answers true, whose via.GameObject.create makes objects, and (em) whose game event manager is
-- reachable: em = { answer = "handle" | "nothing", no_method, throws, start_running (a cutscene starts whatever the call answers), running, calls = {} }
local function fworld(em)
    local env = new_environment()
    build_world(env)
    local rec = { calls = {}, made = {} }
    local td = env.G.sdk.find_type_definition("app.GameManager")
    local md = td._def.methods.requestEvent
    md.static = true
    md.call = function(self, obj, id, xf, d1, d2)
        rec.calls[#rec.calls + 1] = { id = id, xf = xf, d1 = d1, d2 = d2 }
        return true
    end
    make_td("via.GameObject", { methods = {
        ["create(System.String)"] = { static = true, params = { "System.String" }, call = function(_, obj, name)
            local go = make_go(name, vec(0, 0, 0), {})
            rec.made[#rec.made + 1] = go
            return go
        end },
        ["destroy(via.GameObject)"] = { static = true, params = { "via.GameObject" }, call = function() end },
    } })
    if em then
        em.calls = {}
        local mgr = Obj.new("app.GameEventManager", {}, { RunningEventControllers = Obj.new("System.Collections.Generic.List`1<app.GameEventController>",
            { get_Count = function() return em.running or 0 end }) })
        em.mgr = mgr
        env.singletons["app.GameManager"] = Obj.new("app.GameManager", {}, { _CurrentChapter = 4, ["<IsSceneLoading>k__BackingField"] = false,
            RequestChapterJump = false, RequestPlayerChange = false, _GameEventMan = mgr })
        env.singletons["app.MenuManager"] = Obj.new("app.MenuManager", { isPlayingEvent = function() return (em.running or 0) > 0 end })
        local methods = {}
        if not em.no_method then
            methods[EM_SIG] = { params = { "System.String", "via.Transform", "System.Boolean" }, call = function(self, obj, id, xf, flag)
                em.calls[#em.calls + 1] = { obj = obj, id = id, id_type = type(id), xf = xf, flag = flag }
                if em.throws then error("fake: the event manager blew up") end
                if em.start_running then em.running = 1 end -- (the game's cutscene starts, whatever the call answers)
                if em.answer == "nothing" then return nil end
                return Obj.new("app.GameEventManager.Handle", {})
            end }
        end
        make_td("app.GameEventManager", { methods = methods })
    end
    if em and em.managed then -- the game makes managed strings (the real one does): the manager's call is given one, as in the other mod's report
        env.G.sdk.create_managed_string = function(t) return Obj.new("System.String", { ["ToString()"] = function() return t end }) end
    end
    load_script(env)
    host_role_files(env, "join", "tcp")
    live(env, 1.5)
    return env, rec
end
local function tick(env)
    env.check_override[STORY_BOX] = true
    env.check_override[FORCE_BOX] = true
    run_ui(env)
end
local function hear(env, payload, secs)
    push_msgs(env, { { 12, payload } })
    live(env, secs or 0.4)
end
local function fdbg(env) -- the force part of the debug file (a fresh one)
    env.ui_press["Hide them for 60 s"] = true
    run_ui(env)
    live(env, 2.3)
    env.ui_press["Show them now"] = true
    run_ui(env)
    return env.files["re7mp/debug.json"].health.story.force
end

do -- 1. the event manager is reached: the call is (name, nil, false) on it, no static call, no anchor object, and a handle is a "started"
    local em = { answer = "handle" }
    local en, rec = fworld(em)
    tick(en)
    hear(en, PAY)
    check(#rec.calls == 0 and #em.calls == 1, "(12.3 force) the event manager is reached: its requestEvent is called and the old static call is not: static " .. #rec.calls .. ", manager " .. #em.calls)
    local c = em.calls[1] or {}
    check(c.obj == em.mgr and c.id == "c03e03_00" and c.id_type == "string" and c.xf == nil and c.flag == false, "(12.3 force) ...as (name, nil, false) on the manager object")
    check(#rec.made == 0, "(12.3 force) ...and no anchor object is made for a call that takes no transform")
    local fn = fdbg(en)
    check(fn.played_here == 1 and fn.route and fn.route.last == "the event manager" and fn.route.calls.event_manager == 1 and fn.route.calls.handle_back == 1
        and fn.route.calls.static_call == 0, "(12.3 force) ...the file says which route and that a handle came back: " .. tostring(fn.route and fn.route.last))
    check(tostring(fn.last.answer):find("a handle", 1, true) == 1 and tostring(fn.last.anchor):find("none", 1, true) == 1 and fn.last.route == "the event manager",
        "(12.3 force) ...with the answer and the anchor line in the last entry: " .. tostring(fn.last.answer) .. " / " .. tostring(fn.last.anchor))
    live(en, 4)
    check(fdbg(en).on == true, "(12.3 force) ...and a handle needs no second look: FORCE stays on")
end

do -- 1b. the name goes in as a managed string (the report's form); when the game would not make one, as the plain text
    local em = { answer = "handle", managed = true }
    local en, rec = fworld(em)
    tick(en)
    hear(en, PAY)
    local c = em.calls[1] or {}
    local text
    pcall(function() text = c.id:call("ToString()") end)
    check(#em.calls == 1 and c.id_type == "table" and text == "c03e03_00" and c.xf == nil and c.flag == false, "(12.3 force) the name is handed over as a managed string, as in the report: " .. tostring(c.id_type) .. " " .. tostring(text))
end

do -- 2. nothing came back, but a cutscene is running 2.5 s later: it counts as played
    local em = { answer = "nothing", start_running = true }
    local en, rec = fworld(em)
    tick(en)
    hear(en, PAY)
    live(en, 3.5)
    local fn = fdbg(en)
    check(#em.calls == 1 and fn.played_here == 1 and fn.on == true and fn.route.calls.nothing_back == 1 and fn.route.calls.nothing_and_no_cutscene == 0
        and fn.last.cutscene_running_after_s and fn.last.cutscene_running_after_s.running == true,
        "(12.3 force) the manager answers nothing but a cutscene is running 2.5 s later: it counts as played, FORCE stays on")
end

do -- 3. nothing came back and no cutscene is running: refused, FORCE switches itself off
    local em = { answer = "nothing", running = 0 }
    local en, rec = fworld(em)
    tick(en)
    hear(en, PAY)
    live(en, 3.5)
    local fn = fdbg(en)
    check(#rec.calls == 0 and #em.calls == 1 and fn.played_here == 0 and fn.game_said_no == 1 and fn.on == false and fn.route.calls.nothing_and_no_cutscene == 1,
        "(12.3 force) nothing came back and no cutscene runs 2.5 s later: it counts as refused and FORCE switches itself off: on " .. tostring(fn.on) .. ", said no " .. tostring(fn.game_said_no))
    check(tostring(fn.last.result):find("answered nothing and no cutscene is running", 1, true) and tostring(fn.switched_itself_off_because):find("answered nothing", 1, true),
        "(12.3 force) ...and the file says why: " .. tostring(fn.last.result) .. " / " .. tostring(fn.switched_itself_off_because))
end

do -- 4. the manager has no such method: the old static call is made, and the file says why
    local em = { answer = "handle", no_method = true }
    local en, rec = fworld(em)
    tick(en)
    hear(en, PAY)
    local fn = fdbg(en)
    check(#rec.calls == 1 and #em.calls == 0 and fn.played_here == 1 and fn.route.calls.static_call == 1 and fn.route.calls.event_manager == 0,
        "(12.3 force) no requestEvent(String, Transform, Boolean) on the manager: the static call is used")
    check(tostring(fn.route.last):find("the static call", 1, true) == 1 and tostring(fn.route.why_not_the_event_manager):find("not found", 1, true),
        "(12.3 force) ...and the file says why not: " .. tostring(fn.route.why_not_the_event_manager))
    check(#rec.made == 1, "(12.3 force) ...with the anchor object made as before")
end

do -- 5. a world with no event manager at all (the older tests' world): the static call, as before
    local en, rec = fworld(nil)
    tick(en)
    hear(en, PAY)
    local fn = fdbg(en)
    check(#rec.calls == 1 and fn.played_here == 1 and fn.route.calls.static_call == 1, "(12.3 force) no event manager reachable: the static call is made as before")
end

do -- 6. the manager's call fails: counted as a failed call, and the old call is NOT tried as well (it threw inside the game 3 times out of 3)
    local em = { answer = "handle", throws = true }
    local en, rec = fworld(em)
    tick(en)
    hear(en, PAY)
    local fn = fdbg(en)
    check(#rec.calls == 0 and #em.calls == 2 and fn.call_errors == 1 and fn.played_here == 0,
        "(12.3 force) the manager's call fails: counted, nothing else is tried (the plain name, then the managed one): manager calls " .. #em.calls)
end
