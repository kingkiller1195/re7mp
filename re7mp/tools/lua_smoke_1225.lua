-- Checks of build 12.25 (release 0.12, alpha 6) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1225_file).
--   RE7MP_ONLY_1225=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- This file covers PULLING THE OTHER PLAYER INTO A TAPE, ONLY IF THEY SAY YES (CFG.tapejoin, message kind 30), as the fake game answers; NOT seen in the real game.
-- The owner (27 Nov 23:52): "I would like to do the tape pull in for both players except the other player has to consent to get pulled in".
--   * a tape (FoundFootage000/030/040/050) that goes into the video deck on my game sends "offer|<item>|<chapter>" (host or joiner: both ways)
--   * the other player sees the question (Y yes / N no, or the panel's two buttons); ONLY a yes loads the tape's chapter for them (the 12.6 chapter jump, with all of its gates)
--   * a no, or no answer in 30 s, leaves them alone; they are told so; "there" / "busy" / "off" answers; a newer offer replaces an older one
--   * the question is not shown while the game loads; a key held when it appears is not an answer; the jump waits for a quiet moment (never into a cutscene)
-- Switch (remembered): tape_join.
local H = ...
local check, Obj, make_td, make_go, vec = H.check, H.Obj, H.make_td, H.make_go, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, log_has, bump_remote, push_msgs, messages_of_kind, texts_have = H.run_frames, H.run_ui, H.log_has, H.bump_remote, H.push_msgs, H.messages_of_kind, H.texts_have

local BOX_FADE = "Black-screen watchdog: a screen that stays black for 25 s with nothing loading or playing is faded back in with the game's own fade control (at most once a minute; remembered)##fadewatch"
local BOX_TAPE = "TAPES: when a tape goes in the video deck, ask the other player to join it (they answer Y = yes, N = no; only a yes loads it for them). Needs item use sync. Remembered##tapejoin"
local BTN_YES, BTN_NO = "Join the tape (same as Y)##tapeyes", "Stay here (same as N)##tapeno"
local Y, N = 0x59, 0x4E

local function live(env, secs, step)
    step = step or 0.05
    for _ = 1, math.floor(secs / step + 0.5) do
        run_frames(env, step)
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
local function press(env, vk)
    env.keys[vk] = true
    live(env, 0.15)
    env.keys[vk] = false
    live(env, 0.15)
end
local function replies(env) -- what this game told the other player on kind 30
    return messages_of_kind(env, 30)
end
local function has_reply(env, text)
    for _, s in ipairs(replies(env)) do if s == text then return true end end
    return false
end
local function seen(env, needle) -- is this text on screen in the next 0.2 s?
    env.texts = {}
    live(env, 0.2)
    return texts_have(env, needle)
end

-- a game with a manager of its own (chapter, running cutscenes, the jumps asked for) and the video deck's reaction (the tryUseItem call is hooked at load)
local function game_setup(st)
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
        make_td("app.ItemSelectReaction", { methods = { tryUseItem = {} } })
        local comps = {}
        local go = make_go("InteractVideoDeck", vec(1, 2, 3), comps)
        local list = { Obj.new("app.ItemSelectReaction.ReactionSetting", {}, { ItemID = "DogHeadA", StateName = "SelectSuccessA", Result = 0 }) }
        local lst = { get_Count = function() return #list end, get_Item = function(_, i) return list[i + 1] end }
        env.react = Obj.new("app.ItemSelectReaction", { get_GameObject = function() return go end }, { ReactionSettings = Obj.new("System.Collections.Generic.List", lst), FsmObj = go })
        comps[1] = env.react
    end
end
-- role (join / host), the game (st), remembered settings. A save is loaded right after the start (as in the 12.24 file), then 12 s go by so no load is settling.
local function world(role, st, settings)
    local env = new_environment()
    build_world(env)
    game_setup(st)(env)
    if settings then env.files["re7mp/settings.json"] = settings end
    load_script(env)
    host_role_files(env, role, "tcp")
    live(env, 1.0)
    st.gm.f["<IsSceneLoading>k__BackingField"] = true
    live(env, 1.5)
    st.gm.f["<IsSceneLoading>k__BackingField"] = false
    live(env, 12)
    return env
end
-- a tape (or any item) goes into the video deck on this game and the game answers "success"
local function use_item(env, id)
    local item = Obj.new("System.String", { ["ToString()"] = function() return id end })
    env.hooks["app.ItemSelectReaction.tryUseItem"]({ nil, env.react, item })
    env.posthooks["app.ItemSelectReaction.tryUseItem"](0)
    live(env, 0.5)
end
-- the other player's offer arrives
local function offer(env, item, chapter)
    push_msgs(env, { { 30, string.format("offer|%s|%d", item, chapter) } })
    live(env, 0.5)
end

-- =============================================================================================
-- 1. MY TAPE: an offer goes to the other player, from the host and from the joiner (both ways); other items and unknown tapes ask nobody
-- =============================================================================================
for _, role in ipairs({ "host", "join" }) do
    local st = { chapter = 4 }
    local env = world(role, st)
    check(env.hooks["app.ItemSelectReaction.tryUseItem"] ~= nil, "(12.25 offer) the item-use call is hooked (" .. role .. ")")
    env.texts = {}
    use_item(env, "FoundFootage030")
    local m = replies(env)
    check(#m == 1 and m[1] == "offer|FoundFootage030|10", "(12.25 offer) a tape in the deck sends the offer with its chapter (" .. role .. "): " .. table.concat(m, " ; "))
    check(texts_have(env, "Asked") and texts_have(env, "FF030"), "(12.25 offer) ...and says on screen who was asked and which tape (" .. role .. ")")
    check(#st.jumps == 0, "(12.25 offer) ...and my own game is not asked to jump anywhere by the offer (" .. role .. "): " .. #st.jumps)
    local h = health(env).tape_join
    check(h.counts.offered == 1 and h.my_offer and h.my_offer.item == "FoundFootage030" and h.my_offer.chapter == 10, "(12.25 offer) the debug file keeps my offer (" .. role .. ")")
    if role == "host" then
        use_item(env, "DogHeadA")
        use_item(env, "FoundFootage099")
        check(#replies(env) == 1, "(12.25 offer) another item and a tape the script does not know ask nobody: " .. #replies(env))
        for _, p in ipairs({ { "FoundFootage000", 7 }, { "FoundFootage040", 11 }, { "FoundFootage050", 12 } }) do
            use_item(env, p[1])
            check(has_reply(env, string.format("offer|%s|%d", p[1], p[2])), "(12.25 offer) " .. p[1] .. " is chapter " .. p[2])
        end
    end
end

-- =============================================================================================
-- 2. THEIR OFFER: a question on screen, nothing happens until I answer; Y = yes loads the tape's chapter (once); the other player is told
-- =============================================================================================
do
    local st = { chapter = 4 }
    local env = world("join", st)
    offer(env, "FoundFootage000", 7)
    check(seen(env, "put a tape in the video deck (FF000). Join them?   Y = yes   N = no"), "(12.25 yes) the question is on screen")
    live(env, 10)
    check(#st.jumps == 0 and #replies(env) == 0, "(12.25 yes) with no answer nothing is loaded and nothing is said: jumps " .. #st.jumps .. ", replies " .. #replies(env))
    press(env, Y)
    check(has_reply(env, "reply|FoundFootage000|yes"), "(12.25 yes) Y tells them yes: " .. table.concat(replies(env), " ; "))
    live(env, 3)
    check(#st.jumps == 1 and st.keys[1] == 7 and st.jumps[1].key == "Chapter7_Start", "(12.25 yes) ...and my game is asked to load the tape's chapter, once: " .. #st.jumps .. " jumps")
    check(has_reply(env, "reply|FoundFootage000|joined"), "(12.25 yes) ...and they are told it is loading")
    live(env, 20)
    check(#st.jumps == 1, "(12.25 yes) no second jump: " .. #st.jumps)
    check(not seen(env, "Join them?"), "(12.25 yes) the question is gone")
    local h = health(env).tape_join
    check(h.counts.offers_in == 1 and h.counts.yes == 1 and h.counts.jumped == 1 and h.asking_me == nil and h.tapes_i_have_played.FoundFootage000 == true,
        "(12.25 yes) the file counts it and remembers the tape was played: offers " .. tostring(h.counts.offers_in) .. ", yes " .. tostring(h.counts.yes) .. ", jumped " .. tostring(h.counts.jumped))
    check(log_has(env, "[tape]"), "(12.25 yes) the journal has the tape lines")
end

-- the other direction too: the host is the one who answers (the question does not depend on the role)
do
    local st = { chapter = 13 }
    local env = world("host", st)
    offer(env, "FoundFootage040", 11)
    check(seen(env, "(FF040). Join them?"), "(12.25 yes) the host is asked as well")
    press(env, Y)
    live(env, 3)
    check(#st.jumps == 1 and st.keys[1] == 11, "(12.25 yes) ...and the host's game loads the tape: " .. #st.jumps)
end

-- =============================================================================================
-- 3. NO, NO ANSWER, THE PANEL'S BUTTONS
-- =============================================================================================
do -- N
    local st = { chapter = 4 }
    local env = world("join", st)
    offer(env, "FoundFootage030", 10)
    press(env, N)
    check(has_reply(env, "reply|FoundFootage030|no"), "(12.25 no) N tells them no")
    live(env, 30)
    check(#st.jumps == 0 and not seen(env, "Join them?"), "(12.25 no) ...nothing is ever loaded and the question is gone: " .. #st.jumps)
    local h = health(env).tape_join
    check(h.counts.no == 1 and h.counts.jumped == 0, "(12.25 no) the file counts the no")
end
do -- no answer
    local st = { chapter = 4 }
    local env = world("join", st)
    offer(env, "FoundFootage030", 10)
    live(env, 25)
    check(seen(env, "Join them?") and #replies(env) == 0, "(12.25 late) after 25 s the question is still there")
    live(env, 8)
    check(has_reply(env, "reply|FoundFootage030|late") and #st.jumps == 0 and not seen(env, "Join them?"), "(12.25 late) after 30 s it counts as a no, they are told, nothing is loaded: " .. table.concat(replies(env), " ; "))
    press(env, Y)
    live(env, 3)
    check(#st.jumps == 0, "(12.25 late) a late Y does nothing: " .. #st.jumps)
end
do -- the panel's buttons
    local st = { chapter = 4 }
    local env = world("join", st)
    offer(env, "FoundFootage050", 12)
    run_ui(env)
    check(H.ui_has(env, "asks you to join the tape FF050"), "(12.25 buttons) the panel says who asks (and offers Join and Stay) while a question is open")
    env.ui_press[BTN_YES] = true
    run_ui(env)
    live(env, 3)
    check(has_reply(env, "reply|FoundFootage050|yes") and #st.jumps == 1 and st.keys[1] == 12, "(12.25 buttons) the Join button is the same as Y: " .. #st.jumps)
end
do
    local st = { chapter = 4 }
    local env = world("join", st)
    offer(env, "FoundFootage050", 12)
    env.ui_press[BTN_NO] = true
    run_ui(env)
    live(env, 3)
    check(has_reply(env, "reply|FoundFootage050|no") and #st.jumps == 0, "(12.25 buttons) the Stay button is the same as N")
end

-- =============================================================================================
-- 4. GATES: not shown while loading; a held key is not an answer; a yes never loads into a cutscene
-- =============================================================================================
do
    local st = { chapter = 4 }
    local env = world("join", st)
    st.gm.f["<IsSceneLoading>k__BackingField"] = true
    live(env, 1)
    offer(env, "FoundFootage000", 7)
    check(not seen(env, "Join them?"), "(12.25 gates) the question is not shown while the game is loading")
    press(env, Y)
    check(#replies(env) == 0, "(12.25 gates) ...and a key press then is not an answer: " .. #replies(env))
    st.gm.f["<IsSceneLoading>k__BackingField"] = false
    live(env, 2)
    check(seen(env, "Join them?"), "(12.25 gates) ...it appears when the load is over")
end
do -- a key already held when the question appears is not an answer
    local st = { chapter = 4 }
    local env = world("join", st)
    env.keys[Y] = true
    offer(env, "FoundFootage000", 7)
    live(env, 1)
    check(#replies(env) == 0 and seen(env, "Join them?"), "(12.25 gates) a key held down when the question appears is not an answer: " .. #replies(env))
    env.keys[Y] = false
    live(env, 0.2)
    press(env, Y)
    check(has_reply(env, "reply|FoundFootage000|yes"), "(12.25 gates) ...pressing it afterwards is")
end
do -- a yes in a cutscene waits
    local st = { chapter = 4, n = 1 }
    local env = world("join", st)
    offer(env, "FoundFootage000", 7)
    press(env, Y)
    live(env, 20)
    check(#st.jumps == 0, "(12.25 cutscene) after a yes nothing is loaded while a cutscene runs: " .. #st.jumps)
    check(seen(env, "Joining") and seen(env, "waiting"), "(12.25 cutscene) ...the screen says it is waiting")
    st.n = 0
    live(env, 15)
    check(#st.jumps == 1 and st.keys[1] == 7, "(12.25 cutscene) ...and when the cutscene is over the tape is loaded: " .. #st.jumps)
end
do -- a yes that cannot be carried out in 60 s gives up and says so
    local st = { chapter = 4, n = 1 }
    local env = world("join", st)
    offer(env, "FoundFootage000", 7)
    press(env, Y)
    live(env, 66)
    check(#st.jumps == 0 and has_reply(env, "reply|FoundFootage000|failed"), "(12.25 cutscene) after 60 s of waiting it gives up and tells them: " .. table.concat(replies(env), " ; "))
    check(health(env).tape_join.counts.jump_failed == 1, "(12.25 cutscene) ...and the file counts it")
end

-- Y and N are ordinary typing keys: while the REFramework window is open (typing in a text box) they are not an answer
do
    local st = { chapter = 4 }
    local env = world("join", st)
    local drawing = true
    env.G.reframework.is_drawing_ui = function() return drawing end
    offer(env, "FoundFootage000", 7)
    press(env, Y)
    check(#replies(env) == 0, "(12.25 typing) a Y typed while the REFramework window is open is not an answer: " .. #replies(env))
    drawing = false
    live(env, 0.3)
    press(env, Y)
    check(has_reply(env, "reply|FoundFootage000|yes"), "(12.25 typing) ...and with the window closed it is")
end

-- =============================================================================================
-- 5. ANSWERS WITHOUT A QUESTION: already there, already in a tape, switched off; a newer offer replaces an older one
-- =============================================================================================
do
    local st = { chapter = 7 }
    local env = world("join", st)
    offer(env, "FoundFootage000", 7)
    check(has_reply(env, "reply|FoundFootage000|there") and not seen(env, "Join them?") and #st.jumps == 0, "(12.25 there) already in that tape: they are told, no question, no jump")
end
do
    local st = { chapter = 10 }
    local env = world("join", st)
    offer(env, "FoundFootage000", 7)
    check(has_reply(env, "reply|FoundFootage000|busy") and not seen(env, "Join them?") and #st.jumps == 0, "(12.25 busy) in another tape already: they are told, no question, no jump")
end
do
    local st = { chapter = 4 }
    local env = world("join", st)
    offer(env, "FoundFootage000", 7)
    offer(env, "FoundFootage030", 10)
    check(has_reply(env, "reply|FoundFootage000|late") and seen(env, "(FF030). Join them?"), "(12.25 newer) a newer offer replaces the old one (the old one is answered late)")
    press(env, Y)
    live(env, 3)
    check(#st.jumps == 1 and st.keys[1] == 10, "(12.25 newer) ...and a yes is for the new one: " .. tostring(st.keys[1]))
end
do -- bad messages
    local st = { chapter = 4 }
    local env = world("join", st)
    offer(env, "FoundFootage030", 11) -- the chapter does not belong to the tape
    push_msgs(env, { { 30, "garbage" }, { 30, "offer|NotATape|7" } })
    live(env, 0.5)
    check(not seen(env, "Join them?") and #replies(env) == 0 and #st.jumps == 0, "(12.25 bad) a wrong tape/chapter pair and garbage ask nothing and load nothing")
    check(health(env).tape_join.counts.bad_message == 3, "(12.25 bad) ...and are counted: " .. tostring(health(env).tape_join.counts.bad_message))
end

-- =============================================================================================
-- 6. THE ANSWER TO MY OFFER, ON MY SCREEN
-- =============================================================================================
do
    local st = { chapter = 4 }
    local env = world("host", st)
    use_item(env, "FoundFootage030")
    env.texts = {}
    push_msgs(env, { { 30, "reply|FoundFootage030|yes" } })
    live(env, 0.5)
    check(texts_have(env, "said yes"), "(12.25 answers) their yes is shown")
    push_msgs(env, { { 30, "reply|FoundFootage030|no" } })
    env.texts = {}
    live(env, 0.5)
    check(texts_have(env, "stays where they are"), "(12.25 answers) their no is shown")
    for _, p in ipairs({ { "late", "did not answer" }, { "busy", "is in a tape already" }, { "there", "already in that tape" }, { "off", "switched off" }, { "failed", "could not load" }, { "joined", "is loading your tape" } }) do
        push_msgs(env, { { 30, "reply|FoundFootage030|" .. p[1] } })
        env.texts = {}
        live(env, 0.5)
        check(texts_have(env, p[2]), "(12.25 answers) their " .. p[1] .. " is shown")
    end
    local h = health(env).tape_join
    check(h.counts.replies_in == 8 and h.my_offer and h.my_offer.answer == "joined", "(12.25 answers) the file counts them: " .. tostring(h.counts.replies_in))
end

-- =============================================================================================
-- 7. THE SWITCH (remembered): off = no offers sent, none shown, the other player is told "off"
-- =============================================================================================
do
    local st = { chapter = 4 }
    local env = world("host", st, { tape_join = false })
    use_item(env, "FoundFootage030")
    check(#replies(env) == 0, "(12.25 switch) with the box off a tape in the deck asks nobody: " .. #replies(env))
    offer(env, "FoundFootage000", 7)
    check(has_reply(env, "reply|FoundFootage000|off") and not seen(env, "Join them?") and #st.jumps == 0, "(12.25 switch) ...and an offer to me is answered off, no question, no jump")
    local h = health(env).tape_join
    check(h.on == false and h.counts.not_offered == 1, "(12.25 switch) the file says it is off and counts the tape not offered")
    -- remembered: the next settings rewrite carries the key
    env.check_override[BOX_FADE] = false
    run_ui(env)
    run_ui(env)
    live(env, 1)
    local sf = env.files["re7mp/settings.json"] or {}
    check(sf.tape_join == false, "(12.25 switch) the switch is in the settings file: " .. tostring(sf.tape_join))
end
do -- the panel's box turns it on and off
    local st = { chapter = 4 }
    local env = world("host", st)
    env.check_override[BOX_TAPE] = false
    run_ui(env)
    run_ui(env)
    use_item(env, "FoundFootage030")
    check(#replies(env) == 0, "(12.25 switch) the box in the panel switches it off")
    env.check_override[BOX_TAPE] = true
    run_ui(env)
    run_ui(env)
    use_item(env, "FoundFootage000")
    check(has_reply(env, "offer|FoundFootage000|7"), "(12.25 switch) ...and on again")
end
