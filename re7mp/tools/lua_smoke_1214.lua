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
    for _, needle in ipairs({ "Garage car probe", "Garage car sync", "Crate probe (reads only)", "Prop probe (reads only)" }) do
        local where = T.under(needle)
        check(where and where:find("Garage car, crate probe and prop probe", 1, true), "(12.14) '" .. needle .. "' is in that section: " .. tostring(where))
    end
    for _, needle in ipairs({ "Shadow puzzle sync", "Story flag sync", "Item use sync", "Button sync", "Garage car sync", "Crate probe (reads only)" }) do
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

-- =============================================================================================
-- 4. THE CRATE PROBE KEEPS ITS RECORD, AND LOOKS AT EVERY OBJECT
-- =============================================================================================
do
    local R = { crates = {} }
    local function world()
        local env = new_environment()
        build_world(env)
        make_td("app.ItemDropDestruct", { fields = { { "IsBreaked", "System.Boolean" } } })
        make_td("app.SomethingBreakable", { fields = { { "Broken", "System.Boolean" } } })
        local objs = { env.player }
        R.crates, R.destructs = {}, {}
        local comps_of = {}
        for i = 1, 8 do
            local d = Obj.new("app.ItemDropDestruct", {}, { IsBreaked = false })
            local go = make_go("WoodenBox0" .. i, vec(2 + i * 0.1, 0, 1), { d })
            go.m.get_DrawSelf = function() return true end
            go.m.get_UpdateSelf = function() return true end
            d.m.get_GameObject = function() return go end
            R.crates[i], R.destructs[i] = go, d
            objs[#objs + 1] = go
            comps_of[#comps_of + 1] = d
        end
        -- 80 plain decorations nearer to me than the far crate: before 12.14 they used up the 70 objects whose components were read
        for i = 1, 80 do objs[#objs + 1] = make_go("Decor_" .. i, vec(0.5 + i * 0.01, 0, 0.5), {}) end
        local sb = Obj.new("app.SomethingBreakable", {}, { Broken = false })
        R.far_break = make_go("Pottery_A", vec(7, 0, 1), { sb })
        R.far_break.m.get_DrawSelf = function() return true end
        R.far_break.m.get_UpdateSelf = function() return true end
        objs[#objs + 1] = R.far_break
        env.scene = make_scene(objs)
        env.camera_pos = vec(0, 1.6, 0)
        H.weapons_by_type["app.ItemDropDestruct"] = comps_of
        load_script(env)
        live(env, 1.5)
        return env
    end
    local function tick(env, label, on)
        env.check_override[label] = on
        run_ui(env)
        run_ui(env)
    end
    local e = world()
    tick(e, BOX_CRATE, true)
    live(e, 1)
    local f = e.files["re7mp/crate_probe.json"]
    local listed = {}
    for _, o in ipairs(f and f.listed_near_you or {}) do listed[o.name] = o end
    check(listed.Pottery_A and listed.Pottery_A.has_target_component, "(12.14) a breakable that is further out than 80 plain objects is still found (every object's components are read)")
    check(f.look and f.look.objects_components_read and f.look.objects_components_read >= 89 and f.look.look_number == 1, "(12.14) the file says how many objects had their components read: " .. tostring(f.look and f.look.objects_components_read))
    -- break crate 1, look again, break crate 2: both are in the file
    R.destructs[1].f.IsBreaked = true
    live(e, 1)
    e.ui_press[BTN_AGAIN] = true
    run_ui(e)
    live(e, 1)
    R.destructs[2].f.IsBreaked = true
    live(e, 3.5)
    f = e.files["re7mp/crate_probe.json"]
    local first, second
    for _, c in ipairs(f.changes or {}) do
        if c.what == "app.ItemDropDestruct.IsBreaked" and c.object == "WoodenBox01" then first = c end
        if c.what == "app.ItemDropDestruct.IsBreaked" and c.object == "WoodenBox02" then second = c end
    end
    check(first and first.look == 1, "(12.14) the break before the second look is still in the file, tagged look 1")
    check(second and second.look == 2, "(12.14) the break after it is tagged look 2")
    check(f.looks and #f.looks == 2 and f.looks[2].look == 2, "(12.14) the file has a log of both looks")
    -- several things changing in one read are flagged
    for i = 3, 8 do R.destructs[i].f.IsBreaked = true end
    live(e, 3.5)
    f = e.files["re7mp/crate_probe.json"]
    local flagged, summary = 0, false
    for _, c in ipairs(f.changes or {}) do
        if c.mass_tick then flagged = flagged + 1 end
        if tostring(c.what):find("MASS CHANGE", 1, true) then summary = true end
    end
    check(flagged >= 6 and summary, "(12.14) six crates changing in the same read are flagged as a mass change (a room unloading): " .. flagged)
    -- ticking the box off and on starts a new record
    tick(e, BOX_CRATE, false)
    tick(e, BOX_CRATE, true)
    live(e, 3.5)
    f = e.files["re7mp/crate_probe.json"]
    check(#(f.changes or {}) == 0 and #(f.looks or {}) == 1, "(12.14) ticking the probe off and on again starts a new record")
end

-- =============================================================================================
-- 5. THE PROP PROBE: NO CAPSULE, THE SCENE'S BODIES LISTED, ONE OBJECT CAN'T FILL THE LIST, AND THE TWO-PARAMETER WRITE ROUTES
-- =============================================================================================
do
    local R = {}
    local function world()
        local env = new_environment()
        build_world(env)
        make_td("app.Havok.RigidBodyDynamics", { fields = { { "Mass", "System.Single" } }, methods = {
            get_Enabled = { ret = "System.Boolean" },
            setImpulse = { params = { "via.vec3", "via.vec3" }, call = function(_, _, a, b) add_call("Chair01.rb.setImpulse " .. tostring(a ~= nil and b ~= nil)) end },
            setCenterImpulse = { params = { "via.vec3", "System.Single" }, call = function(_, _, a, b) add_call("Chair01.rb.setCenterImpulse " .. tostring(type(b))) end },
        } })
        make_td("via.dynamics.RigidBodySet", { methods = {
            get_Enabled = { ret = "System.Boolean" },
            setPosition = { params = { "System.Int32", "via.vec3" }, call = function(_, _, i, v) add_call("Chair01.set.setPosition " .. tostring(i)) R.chair_move(v) end },
            setLinearVelocity = { params = { "System.Int32", "via.vec3" }, call = function(_, _, i, v)
                add_call("Chair01.set.setLinearVelocity " .. tostring(i))
                local p = R.chair.xf:call("get_Position")
                R.chair_move(vec(p.x + v.x * 0.4, p.y, p.z + v.z * 0.4))
            end },
            addForce = { params = { "System.Int32", "via.vec3" }, call = function() add_call("Chair01.set.addForce") end },
            setAngularVelocity = { params = { "via.GameObject", "via.vec3" }, call = function() add_call("Chair01.set.setAngularVelocity (should never be tried)") end },
        } })
        make_td("app.Havok.RigidBodyCollideWorldCollidableController", { fields = { { "Radius", "System.Single" } } })
        R.rb = Obj.new("app.Havok.RigidBodyDynamics", { get_Enabled = function() return true end }, { Mass = 4.5 })
        R.set = Obj.new("via.dynamics.RigidBodySet", { get_Enabled = function() return true end })
        R.chair = make_go("Chair01", vec(0, 0, 3), { R.rb, R.set })
        local orig = R.chair.xf.m.set_Position
        R.chair_move = function(v) orig(R.chair.xf, v) end
        R.chair.xf.m.set_Position = function() end -- the physics ignores a transform write
        R.rb.m.get_GameObject = function() return R.chair end
        R.set.m.get_GameObject = function() return R.chair end
        R.far_rb = Obj.new("app.Havok.RigidBodyDynamics", { get_Enabled = function() return true end }, { Mass = 2 })
        R.far = make_go("FarChair", vec(0, 0, 40), { R.far_rb })
        R.far_rb.m.get_GameObject = function() return R.far end
        R.cap_c = Obj.new("app.Havok.RigidBodyCollideWorldCollidableController", { get_Enabled = function() return true end }, { Radius = 0.3 })
        R.cap = make_go("PlayerCapsule", vec(0, 0, 0.2), { R.cap_c })
        env.scene = make_scene({ env.player, R.chair, R.far, R.cap })
        env.camera_pos = vec(0, 1.6, 0)
        H.weapons_by_type["app.Havok.RigidBodyDynamics"] = { R.rb, R.far_rb }
        load_script(env)
        live(env, 1.5)
        return env
    end
    local function tick(env, label, on)
        env.check_override[label] = on
        run_ui(env)
        run_ui(env)
    end
    local p = world()
    tick(p, BOX_PROP, true)
    live(p, 1)
    local pf = p.files["re7mp/phys_probe.json"]
    local names = {}
    for _, w in ipairs(pf.watched_at_rest or {}) do names[#names + 1] = w.name end
    check(#names == 1 and names[1] == "Chair01", "(12.14) only the chair is watched (the player's collision capsule is left out, the far chair is beyond 30 m): " .. table.concat(names, ","))
    local pk = {}
    for _, row in ipairs(pf.known_types or {}) do pk[row.type] = row end
    local dyn = pk["app.Havok.RigidBodyDynamics"]
    check(dyn and dyn.in_scene == 2 and dyn.nearest and #dyn.nearest == 2 and dyn.nearest[1].name == "Chair01" and dyn.nearest[2].name == "FarChair" and dyn.nearest[2].metres >= 39,
        "(12.14) the file lists the scene's physics bodies with their names and distances, the far one too")
    local comps = table.concat(dyn and dyn.nearest and dyn.nearest[1].components or {}, ",")
    check(comps:find("RigidBodyDynamics", 1, true) and comps:find("RigidBodySet", 1, true), "(12.14) ...the nearest ones with their component types: " .. comps)
    -- one object moving over and over can't fill the list
    for i = 1, 16 do
        R.chair_move(vec(0.4 * i, 0, 3))
        live(p, 0.15)
    end
    pf = p.files["re7mp/phys_probe.json"]
    local n_chair = 0
    for _, m in ipairs(pf.moves or {}) do if m.object == "Chair01" then n_chair = n_chair + 1 end end
    check(n_chair == 12 and (pf.counts.moves_dropped or 0) >= 3, "(12.14) one object's moves are capped at 12 records (the rest are only counted): " .. n_chair .. ", dropped " .. tostring(pf.counts.moves_dropped))
    -- the write test: the chair is back in front of me
    R.chair_move(vec(0, 0, 3))
    live(p, 0.3)
    p.ui_press[BTN_TEST] = true
    run_ui(p)
    live(p, 40)
    pf = p.files["re7mp/phys_probe.json"]
    local wt = pf.write_test
    local by = {}
    for _, rr in ipairs(wt and wt.results or {}) do by[rr.route] = rr end
    local ids = table.concat(wt and wt.routes_available or {}, " ")
    check(wt and wt.status == "finished" and #wt.results == 6, "(12.14) the write test finished with 6 routes: " .. tostring(wt and #wt.results) .. " " .. ids)
    local sp = by["setPosition(int,vec)@via.dynamics.RigidBodySet"]
    check(sp and sp.verdict:find("STUCK", 1, true) and calls_have("Chair01.set.setPosition 0"), "(12.14) setPosition(index, vector) is called with index 0 and reported: " .. tostring(sp and sp.verdict))
    local lv = by["setLinearVelocity(int,vec)@via.dynamics.RigidBodySet"]
    check(lv and lv.verdict:find("STUCK", 1, true) and calls_have("Chair01.set.setLinearVelocity 0"), "(12.14) setLinearVelocity(index, vector) is tried as a push: " .. tostring(lv and lv.verdict))
    check(by["addForce(int,vec)@via.dynamics.RigidBodySet"] and calls_have("Chair01.set.addForce"), "(12.14) addForce(index, vector) is tried")
    check(by["setImpulse(vec,vec)@app.Havok.RigidBodyDynamics"] and calls_have("Chair01.rb.setImpulse true"), "(12.14) setImpulse(vector, vector) is tried with two vectors")
    check(by["setCenterImpulse(vec,float)@app.Havok.RigidBodyDynamics"] and calls_have("Chair01.rb.setCenterImpulse number"), "(12.14) setCenterImpulse(vector, number) is tried with a number second")
    check(not ids:find("setAngularVelocity", 1, true) and not calls_have("should never be tried"), "(12.14) a method with a GameObject parameter is listed but never tried")
    local meth = table.concat(wt and wt.methods_seen_on_it or {}, " ")
    check(meth:find("setPosition(Int32,vec3)", 1, true) and meth:find("setAngularVelocity(GameObject,vec3)", 1, true) and meth:find("setCenterImpulse(vec3,Single)", 1, true),
        "(12.14) the methods the type has are listed with their parameter types: " .. meth)
end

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
