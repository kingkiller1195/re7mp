-- Checks of build 12.14 (release 0.12, alpha 3) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1214_file).
--   RE7MP_ONLY_1214=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- What the build changed (all of it AS THE FAKE GAME ANSWERS; nothing here has been seen in the real game):
--   1. THE MENU: Story sync is not "experimental" any more and holds the shadow puzzle, story flag, item use and button boxes; the chapter follow and "match them" go on and off with it;
--      the item journal, enemy models and the other player's body are under Developer tools; the car settings and the two probes have their own Developer section.
--   2. The pool writes the host's health into a BOSS copy by default (remembered).
--   3. The probes keep their record across looks, look at every object's components, leave out the player's collision capsule, list the RigidBodyDynamics bodies of the scene,
--      cap the moves of one object, and the write test has the two-parameter routes (index + vector, vector + vector).
local H = ...
local check, Obj, make_td, make_go, make_scene, vec = H.check, H.Obj, H.make_td, H.make_go, H.make_scene, H.vec
local new_environment, build_world, load_script = H.new_environment, H.build_world, H.load_script
local run_frames, run_ui, ui_has, log_has, calls_have = H.run_frames, H.run_ui, H.ui_has, H.log_has, H.calls_have

local function live(env, secs) for _ = 1, math.floor(secs / 0.05 + 0.5) do run_frames(env, 0.05) end end
local function health(env)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    live(env, 3)
    return env.files["re7mp/debug.json"].health
end
local function add_call(text) local c = H.get_calls() c[#c + 1] = text end

local STORY_BOX = "Story sync: tell the other player when I start a cutscene, and show theirs (hooks app.GameManager.requestEvent). Not remembered"
local BOX_CRATE = "Crate probe (reads only): list what is around me, then watch the breakable crates for 3 minutes while I break some (knife, handgun, a kick), to re7mp/crate_probe.json##crateprobe"
local BOX_PROP = "Prop probe (reads only): list the physics objects around me and watch them for 3 minutes while I push chairs and pop balloons, to re7mp/phys_probe.json##propprobe"
local BTN_TEST = "PROP WRITE TEST: move the nearest watched prop 1 m away from me, one way after another, and read back which way stuck (writes to ONE object)##propwrite"
local BTN_AGAIN = "Crate probe: look around me again##crateagain"

-- a world, and a wrapper round the fake imgui that remembers which tree nodes were open when a box or a node was drawn
local function plain_world(files, extra)
    local env = new_environment()
    build_world(env)
    for k, v in pairs(files or {}) do env.files[k] = v end
    if extra then extra(env) end
    env.G.RE7MP_TEST_VERIFY_ON = nil -- (the real default: the model check is off)
    load_script(env)
    live(env, 1.5)
    run_ui(env) -- (the panel has been drawn once: the boxes are in env.seen_checks)
    return env
end
local function tracker(env)
    local im = env.G.imgui
    local T = { path = {}, where = {}, nodes = {} }
    local node, pop, cb = im.tree_node, im.tree_pop, im.checkbox
    im.tree_node = function(label)
        local r = node(label)
        T.path[#T.path + 1] = tostring(label)
        T.nodes[#T.nodes + 1] = table.concat(T.path, " > ")
        return r
    end
    im.tree_pop = function() T.path[#T.path] = nil return pop() end
    im.checkbox = function(label, v)
        T.where[label] = table.concat(T.path, " > ")
        return cb(label, v)
    end
    function T.draw() T.path, T.where, T.nodes = {}, {}, {} run_ui(env) end
    function T.under(substr) -- the path of the first box whose label has the text, or nil
        for label, where in pairs(T.where) do if label:find(substr, 1, true) then return where, label end end
        return nil
    end
    function T.node_path(substr)
        local found = {}
        for _, p in ipairs(T.nodes) do
            local last = p:match("([^>]*)$") or p
            if last:find(substr, 1, true) then found[#found + 1] = p end
        end
        return found
    end
    return T
end
local function find_label(env, suffix)
    for label, v in pairs(env.seen_checks or {}) do if label:find(suffix, 1, true) then return label, v end end
    return nil
end

-- =============================================================================================
-- 1. THE MENU
-- =============================================================================================
do
    local e = plain_world()
    local T = tracker(e)
    T.draw()
    check(#T.node_path("Story sync") == 1 and T.node_path("Story sync")[1]:find("EXPERIMENTAL", 1, true) == nil, "(12.14) the Story sync node is there once, not labelled experimental: " .. table.concat(T.node_path("Story sync"), " | "))
    for _, needle in ipairs({ "Shadow puzzle sync", "Story flag sync", "Item use sync", "Button sync" }) do
        local where = T.under(needle)
        check(where and where:find("Story sync", 1, true) and not where:find("Developer tools", 1, true), "(12.14) '" .. needle .. "' is a box of the Story sync node: " .. tostring(where))
    end
    local chap, chap_label = T.under("##chapauto")
    local mt, mt_label = T.under("##matchon")
    check(chap and chap:find("Story sync", 1, true) and chap_label:find("EXPERIMENTAL", 1, true) == nil and chap_label:find("Not remembered", 1, true) == nil, "(12.14) the chapter follow box is under Story sync and not labelled experimental / not remembered")
    check(mt and mt:find("Story sync", 1, true) and mt_label:find("EXPERIMENTAL", 1, true) == nil and mt_label:find("Not remembered", 1, true) == nil, "(12.14) the 'match them' box is under Story sync and not labelled experimental / not remembered")
    local anything_experimental = {}
    for label, where in pairs(T.where) do
        if where:find("Story sync", 1, true) and label:find("EXPERIMENTAL", 1, true) then anything_experimental[#anything_experimental + 1] = label:sub(1, 50) end
    end
    check(#anything_experimental == 0, "(12.14) no box of the Story sync node says EXPERIMENTAL: " .. table.concat(anything_experimental, " | "))
    for _, needle in ipairs({ "Items: journal of pickups", "Enemy models", "Other player's body" }) do
        local paths = T.node_path(needle)
        local ok = #paths >= 1
        for _, p in ipairs(paths) do if not p:find("Developer tools", 1, true) then ok = false end end
        check(ok, "(12.14) the node '" .. needle .. "' is only under Developer tools: " .. table.concat(paths, " | "))
    end
    local sect = T.node_path("Garage car, crate probe and prop probe")
    check(#sect == 1 and sect[1]:find("Developer tools", 1, true), "(12.14) the car and probe section is its own node under Developer tools: " .. table.concat(sect, " | "))
    for _, needle in ipairs({ "Garage car probe", "Garage car sync" }) do -- (12.62: the crate and prop probes moved to the developer probe)
        local where = T.under(needle)
        check(where and where:find("Garage car, crate probe and prop probe", 1, true), "(12.14) '" .. needle .. "' is in that section: " .. tostring(where))
    end
    for _, needle in ipairs({ "Shadow puzzle sync", "Story flag sync", "Item use sync", "Button sync", "Garage car sync" }) do
        local where = T.under(needle)
        check(where and not where:find("> Enemies", 1, true), "(12.14) '" .. needle .. "' is not in the Developer Enemies node any more")
    end
end

-- =============================================================================================
-- 2. STORY SYNC LINKS THE CHAPTER FOLLOW AND "MATCH THEM"
-- =============================================================================================
do
    local e = plain_world()
    local _, chap0 = find_label(e, "##chapauto")
    local _, mt0 = find_label(e, "##matchon")
    local _, au0 = find_label(e, "##matchauto")
    check(chap0 == false and mt0 == false and au0 == false, "(12.14) all three start off with story sync off")
    e.check_override[STORY_BOX] = true
    run_ui(e)
    live(e, 1)
    run_ui(e)
    local _, chap1 = find_label(e, "##chapauto")
    local _, mt1 = find_label(e, "##matchon")
    local _, au1 = find_label(e, "##matchauto")
    check(chap1 == true and mt1 == true and au1 == true, "(12.14) ticking Story sync switches the chapter follow, 'match them' and the automatic story points on: " .. tostring(chap1) .. " " .. tostring(mt1) .. " " .. tostring(au1))
    check(log_has(e, "the chapter follow, 'match them' and the automatic story points go with it"), "(12.14) ...and the log says so")
    e.check_override[STORY_BOX] = false
    run_ui(e)
    live(e, 0.5)
    run_ui(e)
    local _, chap2 = find_label(e, "##chapauto")
    local _, mt2 = find_label(e, "##matchon")
    local _, au2 = find_label(e, "##matchauto")
    check(chap2 == false and mt2 == false and au2 == false, "(12.14) unticking it switches all three off again: " .. tostring(chap2) .. " " .. tostring(mt2) .. " " .. tostring(au2))
    live(e, 4)
    check(e.files["re7mp/settings.json"] and e.files["re7mp/settings.json"].story_auto == false, "(12.14) ...and the automatic story points setting follows it into the settings file")

    -- re7mp.exe's own box (re7mp_story.json) does the same
    local x = plain_world({ ["re7mp_story.json"] = { story_sync = true, seq = 1 } })
    live(x, 6)
    run_ui(x)
    local _, chap3 = find_label(x, "##chapauto")
    local _, mt3 = find_label(x, "##matchon")
    local _, au3 = find_label(x, "##matchauto")
    check(chap3 == true and mt3 == true and au3 == true, "(12.14) re7mp.exe's 'Sync story cutscenes' box switches them on too: " .. tostring(chap3) .. " " .. tostring(mt3) .. " " .. tostring(au3))

    -- a story-flow crash marker is not cleared by the link
    local c = plain_world({ ["re7mp/lastcall.json"] = { stage = "flow", call = "story step", time = os.time(), session = 1, clock = 0 } })
    c.check_override[STORY_BOX] = true
    run_ui(c)
    live(c, 1)
    run_ui(c)
    local _, chap4 = find_label(c, "##chapauto")
    local _, mt4 = find_label(c, "##matchon")
    check(chap4 == true and mt4 == false, "(12.14) after a crash inside a story-flow call the chapter follow goes on but 'match them' stays off (its own box clears the marker): " .. tostring(chap4) .. " " .. tostring(mt4))
end

-- =============================================================================================
-- 3. THE POOL WRITES A BOSS'S HEALTH BY DEFAULT
-- =============================================================================================
do
    local e = plain_world()
    local label, v = find_label(e, "##poolbosses")
    check(label and v == true and label:find("EXPERIMENTAL", 1, true) == nil, "(12.14) the boss box is ticked at the start and not labelled experimental")
    check(health(e).boss_pool and health(e).boss_pool.bosses_written == true, "(12.14) the debug file says the pool writes boss health")
    e.check_override[label] = false
    run_ui(e)
    live(e, 4)
    check(e.files["re7mp/settings.json"] and e.files["re7mp/settings.json"].pool_bosses == false, "(12.14) unticking it is remembered: " .. tostring(e.files["re7mp/settings.json"] and e.files["re7mp/settings.json"].pool_bosses))
    local o = plain_world({ ["re7mp/settings.json"] = { pool_bosses = false } })
    check(health(o).boss_pool.bosses_written == false, "(12.14) ...and a new start keeps it off")
    local fh = io.open("data/re7mp/defaults.json", "rb")
    if fh then
        local text = fh:read("*a")
        fh:close()
        check(text:find('"pool_bosses":true', 1, true) and text:find('"item_personal":true', 1, true), "(12.14) the shipped defaults have pool_bosses and item_personal ticked")
    end
end

-- 4. and 5. (12.62) the crate and prop probes moved to the developer probe: their checks went with them

-- =============================================================================================
-- 6. THE MODEL CHECK IS OFF BY DEFAULT (Developer tools > Enemy models)
-- =============================================================================================
do
    local e = plain_world()
    local label, v = find_label(e, "Check the models every 5 s")
    check(label and v == false, "(12.14) the 'check the models every 5 s' box is unticked at the start")
    check(health(e).model_check and health(e).model_check.on == false, "(12.14) the debug file says the model check is off")
    e.check_override[label] = true
    run_ui(e)
    run_ui(e)
    local _, v2 = find_label(e, "Check the models every 5 s")
    check(v2 == true and health(e).model_check.on == true, "(12.14) ticking the box turns it on")
    local where = plain_world()
    local T = tracker(where)
    T.draw()
    local under = T.under("Check the models every 5 s")
    check(under and under:find("Developer tools", 1, true) and under:find("Enemy models", 1, true), "(12.14) the box is in Developer tools > Enemy models: " .. tostring(under))
end
