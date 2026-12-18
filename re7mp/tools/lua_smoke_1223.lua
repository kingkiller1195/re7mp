-- Checks of build 12.23 (release 0.12, alpha 5) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1223_file).
--   RE7MP_ONLY_1223=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- What the build changed (as the fake game answers; NOT seen in the real game). The owner (27 Nov 05:05): "The Ethan cutscene in the beginning before you are in the car, when it ends it
-- will show a black screen for one player even though the game itself runs normally and they cannot open any menus". The other mod's notes (2 Nov 2026, "Pause menu blocked"): after a
-- cut-short cutscene video MenuManager.IsPlayInGameFullScreenMovie stayed true, the pause menu was refused, and set_IsPlayInGameFullScreenMovie(false) brought it back (they clear it when no
-- cutscene runs and isCanInteract has been true for 5 s). The script now does the same with its own quiet check (CFG.movie):
--   1. flag on + quiet + player up + isCanInteract true for 5 s in a row -> set false (once, and the file says what it read and did);
--   2. a flag that is on during a load, a cutscene (and the 4 s after), or while the game says the player cannot interact is left alone, and the 5 s start again afterwards;
--   3. a flag that is on again right after a clear (a real movie, or the clear did nothing) makes the wait grow (30 -> 60 -> 120 -> 240 s) and after 4 returns the watchdog is off;
--   4. a flag that cannot be read is left alone; a session that ended inside the call leaves the watchdog off next time.
-- (12.27) CHANGED: the host file of 28 Nov 03:02 (build 12.26) showed the 5 s rule cutting the OPENING MOVIE (the flag came on at 215 s, was cleared at 224 s, the other player's EndMovie
-- flag only arrived at 259.6 s). The flag is now cleared only after 150 s, or after 30 s once the player has walked 1.5 m (he is in control: not a movie). The waits below are those.
local H = ...
local check, Obj, make_td, make_go, vec = H.check, H.Obj, H.make_td, H.make_go, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, log_has = H.run_frames, H.run_ui, H.log_has

local function live(env, secs)
    for _ = 1, math.floor(secs / 0.05 + 0.5) do run_frames(env, 0.05) end
end
local function slow(env, secs) -- one-second frames: for the long waits (the watchdog reads once a second)
    for _ = 1, math.floor(secs) do run_frames(env, 1.0) end
end
local function health(env)
    live(env, 1.2)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    live(env, 0.6)
    return env.files["re7mp/debug.json"].health
end
-- a game with a MenuManager that holds the movie flag. st: flag, can (nil = isCanInteract does not exist), n (running cutscenes), playing, sets, sticky (the setter does nothing), noflag (the flag cannot be read)
local function movie_setup(st)
    return function(env)
        st.n, st.playing, st.sets = st.n or 0, true, 0
        if st.can == nil and not st.no_can then st.can = true end
        local gm = Obj.new("app.GameManager", {}, { _CurrentChapter = 4, ["<IsSceneLoading>k__BackingField"] = false, RequestChapterJump = false, RequestPlayerChange = false,
            _GameEventMan = Obj.new("app.GameEventManager", {}, { RunningEventControllers = Obj.new("System.Collections.Generic.List`1<app.GameEventController>", { get_Count = function() return st.n end }) }) })
        st.gm = gm
        env.singletons["app.GameManager"] = gm
        local m = { isPlayingEvent = function() return st.playing end }
        if not st.noflag then
            m.get_IsPlayInGameFullScreenMovie = function() return st.flag end
            m.set_IsPlayInGameFullScreenMovie = function(_, v) st.sets = st.sets + 1 st.last_set = v if not st.sticky then st.flag = v end end
        end
        if not st.no_can then m.isCanInteract = function() return st.can end end
        env.singletons["app.MenuManager"] = Obj.new("app.MenuManager", m)
        local types = H.get_types()
        types["app.MenuManager"] = make_td("app.MenuManager", { methods = { get_IsPlayInGameFullScreenMovie = { params = {}, ret = "System.Boolean" },
            set_IsPlayInGameFullScreenMovie = { params = { "System.Boolean" }, ret = "System.Void" }, isCanInteract = { params = {}, ret = "System.Boolean" },
            isPlayingEvent = { params = {}, ret = "System.Boolean" }, Update = { params = {}, ret = "System.Void" } } })
    end
end
local function world(setup, role)
    local env = new_environment()
    build_world(env)
    setup(env)
    load_script(env)
    host_role_files(env, role or "join", "tcp")
    live(env, 1.5)
    return env
end

-- =============================================================================================
-- 1. A FLAG THAT IS ON IN A QUIET GAME IS A MOVIE UNTIL IT HAS BEEN ON FOR 150 S (OR 30 S AND THE PLAYER WALKS): THEN IT IS CLEARED, ONCE
-- =============================================================================================
do
    local st = { flag = true }
    local env = world(movie_setup(st))
    slow(env, 20)
    check(st.sets == 0 and st.flag == true, "(12.27 movie) the flag has been on for about 21 s in a quiet game: it is a movie, not cleared (sets " .. st.sets .. ")")
    slow(env, 100)
    check(st.sets == 0 and st.flag == true, "(12.27 movie) ...nor after 2 minutes (the opening movie runs 45 s or more: 28 Nov file): sets " .. st.sets)
    slow(env, 45)
    check(st.sets == 1 and st.flag == false and st.last_set == false, "(12.27 clear) after 150 s of quiet play with the flag on, the game's own setter is called once with false (sets " .. st.sets .. ")")
    check(log_has(env, "movie flag: the game's full-screen-movie flag stayed on for"), "(12.23 clear) ...and the journal says so")
    check(log_has(env, "movie flag: the game's full-screen movie flag came on (chapter 4)"), "(12.27 runs) ...and the journal says when the flag came on, with the chapter")
    live(env, 40)
    check(st.sets == 1, "(12.23 clear) ...and it is not called again while the flag stays clear: " .. st.sets)
    local h = health(env)
    local m = h.movie_flag
    check(m and m.counts.fired == 1 and m.counts.true_runs == 1 and m.flag_read_by == "getter" and m.can_interact_read_by == "isCanInteract" and m.flag_now == false,
        "(12.23 clear) the file says what it read (getter, isCanInteract) and that it cleared once: " .. tostring(m and m.counts and m.counts.fired) .. " " .. tostring(m and m.flag_read_by))
    check(m and m.clears and m.clears[1] and m.clears[1].call_ok == true and m.clears[1].flag_after == false and m.clears[1].true_for_s >= 148, "(12.23 clear) ...with the clear listed (call ok, flag false straight after, on for 150 s)")
    check(m.runs and #m.runs == 1 and m.runs[1].how == "cleared by the watchdog" and m.runs[1].seconds >= 148 and m.runs[1].chapter == 4, "(12.27 runs) ...and the run of the flag is listed: how it ended, how long, the chapter")
    check(m.min_on_s == 30 and m.walk_m == 1.5 and m.long_s == 150, "(12.27 runs) ...with the rules in the file")
    check(type(m.menu_manager_names_with_movie_fade_black_interact) == "table" and #m.menu_manager_names_with_movie_fade_black_interact >= 2, "(12.23 clear) ...and the MenuManager names with movie / interact in them are listed once")
    check(h.fade_watchdog ~= nil, "(12.23 clear) the black-screen watchdog's own section is still in the file")
    -- a second stuck flag later is cleared again once the wait between clears has passed
    st.flag = true
    slow(env, 155)
    check(st.sets == 2 and st.flag == false, "(12.23 clear) a new stuck flag 40 s later is cleared too, after its own 150 s (sets " .. st.sets .. ")")
end
do -- a movie that ends by itself is never touched, and its run is written down
    local st = { flag = true }
    local env = world(movie_setup(st))
    slow(env, 47)
    st.flag = false -- the movie ended by itself after about 48 s (as the opening did on the other player's side)
    slow(env, 5)
    slow(env, 200)
    check(st.sets == 0, "(12.27 movie) a movie that ends by itself after 48 s is never cleared (sets " .. st.sets .. ")")
    local m = health(env).movie_flag
    check(m.runs and #m.runs == 1 and m.runs[1].how == "ended by itself" and m.runs[1].seconds >= 46 and m.runs[1].seconds <= 52, "(12.27 runs) ...and its run says it ended by itself after about 48 s: " .. tostring(m.runs and m.runs[1] and m.runs[1].seconds))
    check(log_has(env, "movie flag: the game's full-screen movie flag went off after"), "(12.27 runs) ...and the journal says so")
end
do -- the player walks while the flag stays on: cleared after 30 s of flag and 1.5 m of walking (not a movie: the player is in control)
    local st = { flag = true }
    local env = world(movie_setup(st))
    slow(env, 10)
    local xf = env.player:call("get_Transform")
    xf:call("set_Position", vec(3, 0, 0)) -- walked 3 m at 12 s, but the flag has not been on 30 s yet
    slow(env, 10)
    check(st.sets == 0, "(12.27 walk) walking 3 m at 12 s does not clear a flag that has been on only 22 s (sets " .. st.sets .. ")")
    slow(env, 12)
    check(st.sets == 1 and st.flag == false, "(12.27 walk) ...it is cleared once the flag has been on 30 s and he has walked 1.5 m (sets " .. st.sets .. ")")
end
do -- standing still with the flag on for 40 s: nothing (a movie holds the player still)
    local st = { flag = true }
    local env = world(movie_setup(st))
    slow(env, 60)
    check(st.sets == 0, "(12.27 walk) standing still for 60 s with the flag on: not cleared (sets " .. st.sets .. ")")
end
do -- a flag that is off is left alone
    local st = { flag = false }
    local env = world(movie_setup(st))
    live(env, 15)
    check(st.sets == 0, "(12.23 off) the flag is clear: nothing is set")
end

-- =============================================================================================
-- 2. NOT A QUIET MOMENT: a cutscene, a load, a game that says the player cannot interact
-- =============================================================================================
do
    local st = { flag = true, n = 1 }
    local env = world(movie_setup(st))
    slow(env, 10)
    check(st.sets == 0, "(12.23 cutscene) a flag that is on during a running cutscene is left alone (a real video)")
    st.n = 0
    slow(env, 3)
    check(st.sets == 0, "(12.23 cutscene) ...also 3 s after the cutscene ended (the quiet check holds 4 s)")
    slow(env, 160)
    check(st.sets == 1 and st.flag == false, "(12.23 cutscene) ...and cleared once the cutscene is over, the moment is quiet and the flag has been on 150 s (sets " .. st.sets .. ")")
    local m = health(env).movie_flag
    check(m.counts.not_quiet > 0, "(12.23 cutscene) the file counts the not-quiet moments: " .. tostring(m.counts.not_quiet))
end
do
    local st = { flag = true }
    local env = world(movie_setup(st))
    st.gm.f["<IsSceneLoading>k__BackingField"] = true
    slow(env, 12)
    check(st.sets == 0, "(12.23 load) a flag that is on during a load is left alone")
    st.gm.f["<IsSceneLoading>k__BackingField"] = false
    slow(env, 140)
    check(st.sets == 0, "(12.23 load) ...and the count starts again after the load (a flag that has been on 140 s since the load is still a movie)")
    slow(env, 25)
    check(st.sets == 1, "(12.23 load) ...then it is cleared (sets " .. st.sets .. ")")
end
do
    local st = { flag = true, can = false }
    local env = world(movie_setup(st))
    slow(env, 12)
    check(st.sets == 0, "(12.23 interact) the game says the player cannot interact: the flag is left alone")
    st.can = true
    slow(env, 100)
    check(st.sets == 0, "(12.23 interact) ...still alone 100 s after isCanInteract turns true (the flag has been on 112 s)")
    slow(env, 60)
    check(st.sets == 1, "(12.23 interact) ...cleared once the flag has been on 150 s and isCanInteract is true (sets " .. st.sets .. ")")
    check(health(env).movie_flag.counts.cant_interact > 0, "(12.23 interact) the file counts the refusals")
end
do -- a game that has no isCanInteract at all: the quiet check alone decides
    local st = { flag = true, no_can = true }
    local env = world(movie_setup(st))
    slow(env, 8)
    check(st.sets == 0, "(12.23 no isCanInteract) with no such call on the game a flag on for 9 s is a movie (sets " .. st.sets .. ")")
    slow(env, 150)
    check(st.sets == 1, "(12.23 no isCanInteract) ...after 150 s the quiet check alone clears it (sets " .. st.sets .. ")")
    check(health(env).movie_flag.can_interact_read_by == nil, "(12.23 no isCanInteract) ...and the file says the call was not found")
end

-- =============================================================================================
-- 3. A FLAG THAT COMES BACK (a real movie, or the clear did nothing): the wait grows, then it is off
-- =============================================================================================
do
    local st = { flag = true, sticky = true }
    local env = world(movie_setup(st))
    slow(env, 155)
    check(st.sets == 1, "(12.23 back) the first clear is made (the setter does nothing here): sets " .. st.sets)
    slow(env, 20)
    check(st.sets == 1, "(12.23 back) the flag is still on: it is NOT cleared again at once (sets " .. st.sets .. ")")
    local m = health(env).movie_flag
    check(m.counts.came_back == 1 and m.wait_between_clears_s == 60, "(12.23 back) the file says it came back and the wait doubled: " .. tostring(m.counts.came_back) .. " / " .. tostring(m.wait_between_clears_s))
    slow(env, 700)
    m = health(env).movie_flag
    check(m.disabled == true and st.sets == 4 and m.counts.came_back == 4, "(12.23 back) after 4 returns the watchdog is off for the session (sets " .. st.sets .. ", came back " .. tostring(m.counts.came_back) .. ")")
    local sets = st.sets
    slow(env, 300)
    check(st.sets == sets, "(12.23 back) ...and it never touches the flag again: " .. st.sets)
end

-- =============================================================================================
-- 4. UNREADABLE FLAG, CRASH BREADCRUMB
-- =============================================================================================
do
    local st = { flag = true, noflag = true }
    local env = world(movie_setup(st))
    live(env, 12)
    local m = health(env).movie_flag
    check(st.sets == 0 and m.counts.unreadable > 0 and m.flag_now == nil, "(12.23 unreadable) a flag the game does not answer is left alone and counted: " .. tostring(m.counts.unreadable))
end
do
    local st = { flag = true }
    local env = new_environment()
    build_world(env)
    movie_setup(st)(env)
    env.files["re7mp/lastcall.json"] = { session = "an older session", stage = "movie", call = "set_IsPlayInGameFullScreenMovie(false)", time = os.time() }
    load_script(env)
    host_role_files(env, "join", "tcp")
    live(env, 14)
    local m = health(env).movie_flag
    check(st.sets == 0 and m.disabled == true and m.previous_session_ended_inside_it == true, "(12.23 crumb) after a session that ended inside the call the watchdog stays off (sets " .. st.sets .. ")")
end
-- =============================================================================================
-- 5. (12.31e) THE OPENING WATCH. The owner (28 Nov 23:48): the Ethan-in-the-car movie at the start shows a black screen; pause + Retry gets past it. The two 28 Nov files (one session, both sides)
--    show the movie running its full 44 s on both games, so the cause is NOT proven: the script records the window of the flag, clears the flag 3 s after the story's own "movie over"
--    (c01_Main_EndMovie) turns on while the flag is on, says "Esc, Retry" after 60 s in Chapter 1, and has a button.
-- =============================================================================================
local function hub_setup(h) -- a fake variables hub: h.vals (read), h.writes (written)
    return function(env)
        local sets = {}
        for _, sd in ipairs(h.sets) do
            local vars = {}
            for _, name in ipairs(sd.vars) do
                vars[#vars + 1] = Obj.new("via.userdata.Variable", { get_Name = function() return name end, get_Bool = function() return h.vals[name] == true end,
                    set_Bool = function(_, v) h.writes[#h.writes + 1] = name h.vals[name] = v end })
            end
            sets[#sets + 1] = Obj.new("via.userdata.VariablesSet", { get_Name = function() return sd.name end, getVariableCount = function() return #vars end, getVariable = function(_, j) return vars[j + 1] end })
        end
        local hub = Obj.new("via.userdata.VariablesHub", { getUserVariablesCount = function() return #sets end, getUserVariables = function(_, i) return sets[i + 1] end })
        make_td("via.userdata.GlobalUserData", { methods = { get_VariablesHub = { static = true, params = {}, call = function() return hub end } } })
    end
end
local function opening_hub() return { vals = {}, writes = {}, sets = { { name = "c01_Main_Flag", vars = { "c01_Main_EndMovie", "c01_Main_Other" } } } } end
local function both(a, b) return function(env) a(env) b(env) end end

do -- 5a. the flag comes on with the story's flag off; the story's flag turns on: 3 s later the movie flag is cleared (not before), and the window says so
    local st, h = { flag = false }, opening_hub()
    local env = world(both(movie_setup(st), hub_setup(h)))
    slow(env, 8) -- the flag sync has looked through the hub
    st.flag = true
    slow(env, 10)
    check(st.sets == 0 and st.flag == true, "(12.31e opening) the movie flag on for 10 s with the story's flag still off: left alone (sets " .. st.sets .. ")")
    h.vals.c01_Main_EndMovie = true
    slow(env, 2)
    check(st.sets == 0 and st.flag == true, "(12.31e opening) the story says the movie is over: not cleared in the first 2 s (sets " .. st.sets .. ")")
    slow(env, 4)
    check(st.sets == 1 and st.flag == false and st.last_set == false, "(12.31e opening) ...but cleared about 3 s after (sets " .. st.sets .. ", flag " .. tostring(st.flag) .. ")")
    check(log_has(env, "after the story said the movie was over"), "(12.31e opening) ...and the journal says why")
    local h2 = health(env)
    local o = h2.opening_watch
    check(o and o.counts.windows == 1 and o.counts.early_clears == 1 and o.windows[1].cleared_early ~= nil and o.windows[1].story_end_at_start == false,
        "(12.31e opening) the file lists the window, the early clear and the story flag's value when the flag came on: " .. tostring(o and o.counts.early_clears))
    local first, last = o.windows[1].samples[1], o.windows[1].samples[#o.windows[1].samples]
    check(first and first.flag == true and first.story_end == false and type(first.camera) == "string" and first.t == 0, "(12.31e opening) ...the first sample: flag on, story flag off, the camera named, t 0: " .. tostring(first and first.camera))
    check(last and last.flag == false, "(12.31e opening) ...a later sample has the flag off after the clear")
    local saw_end = false
    for _, smp in ipairs(o.windows[1].samples) do if smp.story_end == true then saw_end = true end end
    check(saw_end, "(12.31e opening) ...and one has the story flag on")
    check(o.windows[1].samples[2] ~= nil and #o.windows[1].samples <= 6, "(12.31e opening) only CHANGES are written (a few samples for a 17 s window): " .. #o.windows[1].samples)
    check(type(o.movie_types_the_game_has) == "table" and type(o.game_manager_fields_with_movie) == "table", "(12.31e opening) the movie types and GameManager's movie fields are looked up once")
    slow(env, 65)
    check(env.files["re7mp/debug.json"] ~= nil and health(env).opening_watch.windows[1].open_s ~= nil, "(12.31e opening) the window closes 60 s after the flag went off")
    check(not log_has(env, "script error"), "(12.31e opening) no script error")
end
do -- (12.53, 4 Dec: "whoever loads the cutscene ahead of the other person ... doesnt get the black screen but the second loader does") the other player's "movie over" waits for MY movie
    local function slowp(env2, secs) for _ = 1, math.floor(secs) do run_frames(env2, 0.5) H.bump_remote(env2) run_frames(env2, 0.5) H.bump_remote(env2) end end -- the other player is here (copied flags are applied only then)
    local st, h = { flag = false }, opening_hub()
    local env = world(both(movie_setup(st), hub_setup(h)))
    slowp(env, 8) -- the flag sync has looked through the hub
    st.flag = true -- my opening movie starts (I am the second to load)
    slowp(env, 3)
    H.push_msgs(env, { { 24, "g|c01_Main_Flag|!c01_Main_EndMovie" } }) -- the first loader's movie is over: its story flag arrives
    slowp(env, 12)
    check(h.vals.c01_Main_EndMovie ~= true and #h.writes == 0, "(12.53 opening) the other player's movie-over flag is NOT written while my movie plays: writes " .. #h.writes)
    check(st.sets == 0 and st.flag == true, "(12.53 opening) ...and my movie is not cut (sets " .. st.sets .. ")")
    st.flag = false -- my movie ends by itself
    slowp(env, 2)
    check(#h.writes == 0, "(12.53 opening) ...not in the first moments after my movie ends either: writes " .. #h.writes)
    slowp(env, 6)
    check(h.vals.c01_Main_EndMovie == true, "(12.53 opening) ...but it is written a few seconds after my movie ended (kept, not dropped)")
    check(not log_has(env, "script error"), "(12.53 opening) no script error")
end

do -- (12.57, "look into how molded together sorts the ethan black screen") their busy check: the TITLE SCREEN and the first SETTLE_S after a NEW GAME call hold the other player's story too
    local function slowp(env2, secs) for _ = 1, math.floor(secs) do run_frames(env2, 0.5) H.bump_remote(env2) run_frames(env2, 0.5) H.bump_remote(env2) end end
    local st, h = { flag = false }, opening_hub()
    local function new_game_method(e) e.G.sdk.find_type_definition("app.GameManager")._def.methods.newGameRequest = {} end -- (this test only: the base fake type has no newGameRequest)
    local env = world(both(both(movie_setup(st), hub_setup(h)), new_game_method))
    local gm = env.singletons["app.GameManager"]
    slowp(env, 8)
    gm.f.IsTitleDisp = true -- I am still on the title screen
    slowp(env, 1)
    H.push_msgs(env, { { 24, "g|c01_Main_Flag|!c01_Main_EndMovie" } }) -- the first loader's opening is over: its story flag arrives
    slowp(env, 6)
    check(#h.writes == 0, "(12.57 opening) on my title screen the other player's story flag is NOT written: writes " .. #h.writes)
    gm.f.IsTitleDisp = false -- I press New Game: the call goes through the hook (held for the ready check or not, it settles)
    local hk = env.hooks["app.GameManager.newGameRequest"]
    check(hk ~= nil, "(12.57 opening) set-up: newGameRequest is hooked")
    if hk then pcall(hk, { 0, gm, 0 }) end
    slowp(env, 6)
    check(#h.writes == 0, "(12.57 opening) ...nor in the first seconds after my New Game call (the settle time): writes " .. #h.writes)
    local sh = health(env).opening_watch.story_held
    check(sh and sh.new_game_calls >= 1 and sh.times > 0, "(12.57 opening) the debug file counts the new-game call and the holds: " .. tostring(sh and sh.new_game_calls) .. " / " .. tostring(sh and sh.times))
    slowp(env, 10)
    check(h.vals.c01_Main_EndMovie == true, "(12.57 opening) ...and it is written once my game has started and settled (kept, not dropped)")
    check(not log_has(env, "script error"), "(12.57 opening) no script error")
end

do -- (12.59, "flags need to update more frequently to prevent falling behind") a LONG event (the opening drive runs 155 s, Molded Together v0.56) holds the other player's story only 130 s
    local function slowp(env2, secs) for _ = 1, math.floor(secs) do run_frames(env2, 0.5) H.bump_remote(env2) run_frames(env2, 0.5) H.bump_remote(env2) end end
    local st, h = { flag = false }, opening_hub()
    local env = world(both(movie_setup(st), hub_setup(h)))
    slowp(env, 8)
    st.n, st.playing = 1, true -- an event starts here and keeps running
    slowp(env, 20)
    H.push_msgs(env, { { 24, "g|c01_Main_Flag|!c01_Main_EndMovie" } })
    slowp(env, 30)
    check(#h.writes == 0, "(12.59 long event) while an event runs (under 130 s) the other player's flag waits: writes " .. #h.writes)
    slowp(env, 90) -- the event has run about 140 s now
    check(h.vals.c01_Main_EndMovie == true, "(12.59 long event) ...once it has run past 130 s, the flag is switched on anyway")
    check(log_has(env, "an event has been running here for"), "(12.59 long event) ...and the journal says why")
    check(not log_has(env, "script error"), "(12.59 long event) no script error")
end

do -- (12.60, "when this is fired, the person that fired it should teleport the other player to them") my game raises c01_Main_BackdoorLock itself: the pull goes out; a COPIED one does not
    local function slowp(env2, secs) for _ = 1, math.floor(secs) do run_frames(env2, 0.5) H.bump_remote(env2) run_frames(env2, 0.5) H.bump_remote(env2) end end
    local function sent34(e) local n = 0 for _, l in ipairs(H.messages_of_kind(e, 34)) do if tostring(l) == "p|c01_Main_BackdoorLock" then n = n + 1 end end return n end
    local st, h = { flag = false }, { vals = {}, writes = {}, sets = { { name = "c01_Main_Flag", vars = { "c01_Main_BackdoorLock", "c01_Main_EndMovie" } } } }
    local env = world(both(movie_setup(st), hub_setup(h)))
    slowp(env, 8)
    h.vals.c01_Main_BackdoorLock = true -- the back door locks behind me
    slowp(env, 3)
    check(sent34(env) == 1, "(12.60 pull) my game raised the back-door lock: 'p|c01_Main_BackdoorLock' is sent once: " .. sent34(env))
    check(log_has(env, "c01_Main_BackdoorLock turned on here: the other player is brought to me"), "(12.60 pull) ...and the journal says so")
    local env2 = world(both(movie_setup({ flag = false }), hub_setup({ vals = {}, writes = {}, sets = h.sets })))
    slowp(env2, 8)
    H.push_msgs(env2, { { 24, "g|c01_Main_Flag|!c01_Main_BackdoorLock" } }) -- the OTHER player's lock, copied here: no pull back
    slowp(env2, 6)
    check(sent34(env2) == 0, "(12.60 pull) a lock copied from the other player sends no pull: " .. sent34(env2))
    check(not log_has(env, "script error") and not log_has(env2, "script error"), "(12.60 pull) no script error")
end

do -- 5b. the story's flag was ALREADY on when the movie flag came on: it says nothing about this movie: the old 150 s rule applies
    local st, h = { flag = false }, opening_hub()
    h.vals.c01_Main_EndMovie = true
    local env = world(both(movie_setup(st), hub_setup(h)))
    slow(env, 8)
    st.flag = true
    slow(env, 40)
    check(st.sets == 0 and st.flag == true, "(12.31e opening) the story's flag already on when the movie flag came on: not cleared early (sets " .. st.sets .. ")")
    check(health(env).opening_watch.counts.end_already_on > 0, "(12.31e opening) ...and the file counts it")
end
do -- 5c. no story flag to read (the flag sync has no hub): the old rules only, and the recorder still works
    local st = { flag = true }
    local env = world(movie_setup(st))
    slow(env, 30)
    check(st.sets == 0 and st.flag == true, "(12.31e opening) no story flag readable: not cleared early (sets " .. st.sets .. ")")
    local o = health(env).opening_watch
    check(o.counts.windows == 1 and o.windows[1].samples[1] ~= nil and o.windows[1].samples[1].story_end == nil and o.counts.end_unreadable > 0, "(12.31e opening) ...the recorder says the story flag is unreadable")
end
do -- 5d. the hint: the flag on for 60 s in Chapter 1: one note, then another 45 s later, three at most; and the 150 s rule is unchanged
    local st = { flag = true }
    local env = world(movie_setup(st))
    slow(env, 55)
    check(not log_has(env, "Black screen at the start? Press Esc"), "(12.31e opening) no note in the first 55 s (the movie is 44 s)")
    slow(env, 12)
    check(log_has(env, "Black screen at the start? Press Esc and choose Retry"), "(12.31e opening) after 60 s in Chapter 1 the journal and the screen say: press Esc, Retry")
    check(health(env).opening_watch.counts.hints == 1, "(12.31e opening) ...once so far")
    slow(env, 90)
    check(st.sets == 1 and st.flag == false, "(12.31e opening) the 150 s rule still clears a flag that stays on (sets " .. st.sets .. ")")
    check(health(env).opening_watch.counts.hints <= 3, "(12.31e opening) ...and the notes never exceed three")
end
do -- 5d2. a long full-screen movie in another chapter (the ending, a tape) gets no "black screen at the start" note
    local st = { flag = true }
    local env = world(both(movie_setup(st), function(e)
        e.singletons["app.GameManager"] = Obj.new("app.GameManager", {}, { _CurrentChapter = 17, ["<IsSceneLoading>k__BackingField"] = false, RequestChapterJump = false, RequestPlayerChange = false,
            _GameEventMan = Obj.new("app.GameEventManager", {}, { RunningEventControllers = Obj.new("System.Collections.Generic.List`1<app.GameEventController>", { get_Count = function() return 0 end }) }) })
    end))
    slow(env, 75)
    check(not log_has(env, "Black screen at the start? Press Esc") and health(env).opening_watch.counts.hints == 0, "(12.31e opening) a movie that runs 75 s in another chapter (17) gets no note")
    check(health(env).opening_watch.windows[1].chapter == 17, "(12.31e opening) ...and its window records the chapter")
end
do -- 5e. the button: clears a stuck flag and writes down what it found; pressed again with nothing stuck it says so
    local st = { flag = true }
    local env = world(movie_setup(st))
    slow(env, 5)
    env.ui_press["Black screen at the start? Try to fix it now##openfix"] = true
    run_ui(env)
    live(env, 0.5)
    check(st.sets == 1 and st.flag == false, "(12.31e opening) the button clears the movie flag (sets " .. st.sets .. ")")
    check(log_has(env, "opening: the black-screen button: cleared the game's movie flag"), "(12.31e opening) ...and the journal says so")
    env.ui_press["Black screen at the start? Try to fix it now##openfix"] = true
    run_ui(env)
    live(env, 0.5)
    check(st.sets == 1 and log_has(env, "nothing was stuck"), "(12.31e opening) pressed again with nothing stuck: nothing is called, and it says what to do instead")
    local o = health(env).opening_watch
    check(#o.rescues == 2 and o.rescues[1].flag_before == true and o.rescues[1].flag_after == false and o.counts.rescues == 2, "(12.31e opening) ...both presses are in the file with what was read")
    check(not log_has(env, "script error"), "(12.31e opening) no script error")
end

do -- the label and the alpha
    local st = { flag = false }
    local env = world(movie_setup(st))
    local d = env.files["re7mp/debug.json"]
    local h = health(env)
    d = env.files["re7mp/debug.json"]
    check(d and d.build == "12.67" and d.release == "0.12" and d.alpha == 124, "(12.31, 29 Nov label) build 12.31, release 0.12, alpha 8: " .. tostring(d and d.build) .. " " .. tostring(d and d.release) .. " " .. tostring(d and d.alpha))
end
