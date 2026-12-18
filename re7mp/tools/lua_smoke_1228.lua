-- Checks of build 12.28 (release 0.12, alpha 6) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1228_file).
--   RE7MP_ONLY_1228=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- AS THE FAKE GAME ANSWERS; none of it has been seen in the real game. The owner (28 Nov 03:24, a screenshot of FORCE playing c01e00_00 at the Mia scene): "look through the molded
-- together notes on how they solved it". Their story script treats a scene as part of a SEQUENCE (c01e00_01 is part 1 of c01e00) and FORCE now follows the same rules:
--   1. a scene already played here (my own game's, or by FORCE) is not played again until a load;
--   2. a scene of a sequence MY OWN game has started is left to my game (it plays the rest itself), unless my game is already past it;
--   3. a scene numbered 1 to 9 of a sequence nothing has started here is replaced by the sequence's _00 when that is loaded, else not played;
--   4. a scene played here FOR the other player is not "my own" sequence: their next part plays here too;
--   5. scenes numbered 10 and up are side scenes and are played as they are;
--   6. isSameEventRequested(name) before the call: when my own game has just asked for the scene, it is not asked for twice.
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

-- 1. a later part of a sequence nothing has started here: the sequence's _00 plays first (the Mia scene's c01e00_01 forced with c01e00_00 never played here)
do
    local em = { settings = { "c01e00_00", "c01e00_01" } }
    local en = fworld(em)
    tick(en)
    hear(en, "c01e00_01")
    check(#em.calls == 1 and em.calls[1].id == "c01e00_00", "(12.28 seq) the other player's c01e00_01, with c01e00_00 not started here: c01e00_00 is played first: " .. ids(em))
    local fn = fdbg(en)
    check(fn.sequence and fn.sequence.counts.substituted == 1 and fn.sequence.last and fn.sequence.last.id == "c01e00_01" and fn.sequence.last.play == "c01e00_00",
        "(12.28 seq) ...and the file says what was decided: " .. tostring(fn.sequence and fn.sequence.last and fn.sequence.last.play))
    check(fn.sequence.seen and fn.sequence.seen.c01e00_00 and fn.sequence.seen.c01e00_00.own == false, "(12.28 seq) ...and c01e00_00 is listed as played FOR the other player, not as my own")
    waited(en, 30)
    hear(en, "c01e00_01")
    check(#em.calls == 2 and em.calls[2].id == "c01e00_01", "(12.28 seq) their next part c01e00_01 then plays here too (a scene played for them is not my own sequence): " .. ids(em))
    waited(en, 30)
    hear(en, "c01e00_01")
    check(#em.calls == 2, "(12.28 seq) the old 60 s repeat guard still holds the same scene back: " .. ids(em))
    waited(en, 70) -- past the old 60 s guard: only the new rule stands in the way now
    hear(en, "c01e00_01")
    check(#em.calls == 2, "(12.28 seq) a scene that already played here is not played again, not even after the 60 s: " .. ids(em))
    check(fdbg(en).sequence.counts.already >= 1, "(12.28 seq) ...and the file counts it")
end

-- 2. the sequence's _00 is not loaded here: nothing is played ("partway through a sequence my game has not started")
do
    local em = { settings = { "c01e00_01" } }
    local en = fworld(em)
    tick(en)
    hear(en, "c01e00_01")
    local fn = fdbg(en)
    check(#em.calls == 0 and fn.sequence.counts.partway == 1 and tostring(next(fn.not_played_because) and table.concat((function() local t = {} for k in pairs(fn.not_played_because) do t[#t + 1] = k end return t end)(), " ")):find("partway", 1, true),
        "(12.28 seq) c01e00_00 not loaded here: c01e00_01 is not played: " .. ids(em))
end

-- 3. the list of loaded scenes cannot be read: nothing is played for a later part (it cannot be told whether the sequence has started)
do
    local em = {} -- no EventSettings
    local en = fworld(em)
    tick(en)
    hear(en, "c01e00_01")
    check(#em.calls == 0 and fdbg(en).sequence.counts.unreadable == 1, "(12.28 seq) the loaded scenes cannot be read: a later part is not played: " .. ids(em))
    -- a first part needs no list at all
    local em2 = {}
    local e2 = fworld(em2)
    tick(e2)
    hear(e2, "c03e03_00")
    check(#em2.calls == 1 and em2.calls[1].id == "c03e03_00", "(12.28 seq) a scene numbered _00 needs no list: it is played as it is")
end

-- 4. my own game has started the sequence: its later parts are left to my game
do
    local em = { settings = { "c01e00_00", "c01e00_01" } }
    local en = fworld(em)
    tick(en)
    own_start(en, "c01e00_00")
    waited(en, 30)
    hear(en, "c01e00_01")
    local fn = fdbg(en)
    check(#em.calls == 0 and fn.sequence.counts.own_sequence == 1, "(12.28 seq) my own game started c01e00_00: the other player's c01e00_01 is left to my game: " .. ids(em))
    check(fn.sequence.seen.c01e00_00 and fn.sequence.seen.c01e00_00.own == true, "(12.28 seq) ...and the file lists c01e00_00 as my own game's")
    -- my game is already PAST the scene (it started _01; the other player's _00 comes late): it is played
    local em2 = { settings = { "c01e00_00", "c01e00_01" } }
    local e2 = fworld(em2)
    tick(e2)
    own_start(e2, "c01e00_01")
    waited(e2, 30)
    hear(e2, "c01e00_00")
    check(#em2.calls == 1 and em2.calls[1].id == "c01e00_00" and fdbg(e2).sequence.counts.past_played == 1, "(12.28 seq) my game is already past c01e00_00 (it started _01): the other player's _00 is played: " .. ids(em2))
end

-- 5. side scenes (numbered 10 and up) are played as they are; another sequence is not touched by this one
do
    local em = { settings = { "c03e02_00", "c03e02_10" } }
    local en = fworld(em)
    tick(en)
    hear(en, "c03e02_10")
    check(#em.calls == 1 and em.calls[1].id == "c03e02_10", "(12.28 seq) a side scene numbered 10 or more is played as it is: " .. ids(em))
    waited(en, 30)
    own_start(en, "c01e00_00")
    waited(en, 30)
    hear(en, "c03e03_00")
    check(#em.calls == 2 and em.calls[2].id == "c03e03_00", "(12.28 seq) my own game's c01e00 sequence does not stop a scene of another sequence: " .. ids(em))
end

-- 6. my own game has just asked for the same scene (isSameEventRequested): it is not asked for twice
do
    local em = { settings = { "c01e00_00" }, same = { c01e00_00 = true } }
    local en = fworld(em)
    tick(en)
    hear(en, "c01e00_00")
    local fn = fdbg(en)
    check(#em.calls == 0 and fn.sequence.counts.same_requested == 1 and em.asked[1] == "c01e00_00", "(12.28 same) the game says c01e00_00 is already requested here: it is not asked for again: " .. ids(em))
    check(fn.sequence.seen.c01e00_00 and fn.sequence.seen.c01e00_00.own == true, "(12.28 same) ...and it counts as my own game's scene")
    local em2 = { settings = { "c01e00_00" }, same = {} }
    local e2 = fworld(em2)
    tick(e2)
    hear(e2, "c01e00_00")
    check(#em2.calls == 1 and em2.asked[1] == "c01e00_00", "(12.28 same) (control) the game says no: the scene is played (and the game was asked first)")
end

-- the label
do
    local fh = io.open("lua/re7mp.lua", "rb")
    local head = fh and fh:read(16384) or ""
    if fh then fh:close() end
    check(head:find('BUILD = "12.67"', 1, true) and head:find('ALPHA = "127"', 1, true) and head:find('RELEASE = "0.12"', 1, true), "(12.28) release 0.12, alpha 6, build 12.28")
end

