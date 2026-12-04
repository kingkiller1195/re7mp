-- Checks of build 12.13 (release 0.12, alpha 3) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1213_file).
--   RE7MP_ONLY_1213=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- What the build added (all of it AS THE FAKE GAME ANSWERS; nothing here has been seen in the real game):
--   1. PERSONAL WEAPONS: a knife (Knife, MiaKnife) and a handgun (Handgun_...) are not announced to the other player and never taken from this world; the Magnum, the other weapons,
--      the throwables and every kind of ammo are shared as before; a box turns the rule off.
--   2. THE CRATE PROBE (reads only): which Destruct types exist, what is near the player, every change of a Destruct / Break object, and "gone".
--   3. THE PROP PROBE: the physics objects near the player, the ones that move, and the write test (which route of moving a prop sticks).
local H = ...
local check, Obj, make_td, make_go, make_scene, vec = H.check, H.Obj, H.make_td, H.make_go, H.make_scene, H.vec
local new_environment, build_world, load_script = H.new_environment, H.build_world, H.load_script
local run_frames, run_ui, ui_has, log_has, calls_have = H.run_frames, H.run_ui, H.ui_has, H.log_has, H.calls_have
local messages_of_kind, push_msgs = H.messages_of_kind, H.push_msgs

local BOX_PERSONAL = "Knives and handguns are each player's own (picking one up does not take it from the other player's world)"
local BOX_CRATE = "Crate probe (reads only): list what is around me, then watch the breakable crates for 3 minutes while I break some (knife, handgun, a kick), to re7mp/crate_probe.json##crateprobe"
local BOX_PROP = "Prop probe (reads only): list the physics objects around me and watch them for 3 minutes while I push chairs and pop balloons, to re7mp/phys_probe.json##propprobe"
local BTN_TEST = "PROP WRITE TEST: move the nearest watched prop 1 m away from me, one way after another, and read back which way stuck (writes to ONE object)##propwrite"

local function live(env, secs) for _ = 1, math.floor(secs / 0.05 + 0.5) do run_frames(env, 0.05) end end
local function health(env)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    live(env, 3)
    return env.files["re7mp/debug.json"].health
end
local function add_call(text) local c = H.get_calls() c[#c + 1] = text end

-- =============================================================================================
-- 1. PERSONAL WEAPONS
-- =============================================================================================
do
    local CATS = { Knife = 1, MiaKnife = 1, Handgun_G17 = 1, Handgun_M19 = 1, Handgun_MPM = 1, Handgun_Albert = 1, Magnum = 1, M21Shotgun = 1, LiquidBomb = 8,
        HandgunBullet = 2, HandgunBulletL = 2, MagnumBullet = 2, Herb = 3 }
    local function world(settings)
        local env = new_environment()
        build_world(env)
        env.files["re7mp/settings.json"] = settings or {}
        env.item_categories = CATS
        load_script(env)
        live(env, 2)
        return env
    end
    local addr = 0x50000
    local function floor_item(env, id, x, z)
        local go = make_go("wp1213_" .. id .. "_Item", vec(x or 2, 0, z or 1))
        local item = env.make_item(id, 1)
        item.m.get_GameObject = function() return go end
        addr = addr + 0x100
        item.addr = addr
        return item
    end
    local function pickup(env, item) return env.hooks["app.Inventory.addItem(4)"]({ 0, env.inventory, item, env.player, false, nil }) end
    local function lying(env, id, x, z)
        local name = "wp1213_" .. id .. "_Item"
        local comp = Obj.new("app.Item", { disableFromScene = function() add_call("Item.disableFromScene " .. name) end })
        local go = make_go(name, vec(x, 0, z), { comp })
        table.insert(env.scene_objects, go)
        env.scene = make_scene(env.scene_objects)
        return go
    end

    -- ---- the sender: with the real default (only consumables and weapons are shared, by category) ----
    local e = world()
    for i, id in ipairs({ "Knife", "MiaKnife", "Handgun_G17", "Handgun_M19", "Handgun_MPM", "Handgun_Albert" }) do
        pickup(e, floor_item(e, id, i, 1))
        live(e, 0.4)
    end
    check(#messages_of_kind(e, 3) == 0, "(12.13) picking up a knife or a handgun (6 kinds) sends nothing: " .. #messages_of_kind(e, 3))
    for i, id in ipairs({ "Magnum", "M21Shotgun", "LiquidBomb", "HandgunBullet", "HandgunBulletL", "MagnumBullet", "Herb" }) do
        pickup(e, floor_item(e, id, i, 2))
        live(e, 0.4)
    end
    local m3 = messages_of_kind(e, 3)
    check(#m3 == 7, "(12.13) the Magnum, a shotgun, the throwable and every kind of ammo and heal are still shared (7 sent): " .. #m3)
    check(m3[1] and m3[1]:find("^Magnum|"), "(12.13) ...the Magnum among them: " .. tostring(m3[1]))
    local it = health(e).item_sync
    check(it.personal_weapons and it.personal_weapons.on == true and it.personal_weapons.kept_mine_not_sent == 6 and it.personal_weapons.kept_theirs_not_removed == 0,
        "(12.13) the debug file counts the six knives and handguns left alone")
    check(it.personal_weapons.by_id.Knife == 1 and it.personal_weapons.by_id.Handgun_MPM == 1 and it.personal_weapons.last == "you: Handgun_Albert", "(12.13) ...by id, with the last one")
    local acts = {}
    for _, r in ipairs(it.ring) do acts[#acts + 1] = tostring(r.action) end
    check(table.concat(acts, " / "):find("a knife or a handgun is each player's own", 1, true), "(12.13) ...and the ring says why they were not sent")
    check(log_has(e, "you picked up Knife: a knife or a handgun is your own, so it is not shared"), "(12.13) ...and the log says it in words")
    check(it.sent == 7 and it.weapons_taken_for_the_other_player == 0, "(12.13) sent 7, and nothing was taken from anybody: " .. tostring(it.sent))

    -- ---- the receiver: an older build that still announces a knife or a handgun ----
    local r = world({ item_safe_only = false })
    lying(r, "Handgun_MPM", 2, 1)
    lying(r, "Knife", 3, 1)
    lying(r, "Magnum", 4, 1)
    lying(r, "HandgunBullet", 5, 1)
    push_msgs(r, { { 3, "Handgun_MPM|wp1213_Handgun_MPM_Item|2.00|0.00|1.00" }, { 3, "Knife|wp1213_Knife_Item|3.00|0.00|1.00" } })
    live(r, 0.5)
    check(not calls_have("Item.disableFromScene wp1213_Handgun_MPM_Item") and not calls_have("Item.disableFromScene wp1213_Knife_Item"),
        "(12.13) a handgun or a knife the other player took stays in this world")
    push_msgs(r, { { 3, "Magnum|wp1213_Magnum_Item|4.00|0.00|1.00" }, { 3, "HandgunBullet|wp1213_HandgunBullet_Item|5.00|0.00|1.00" } })
    live(r, 0.5)
    check(calls_have("Item.disableFromScene wp1213_Magnum_Item") and calls_have("Item.disableFromScene wp1213_HandgunBullet_Item"),
        "(12.13) the Magnum and the ammo they took are still taken from this world")
    local ir = health(r).item_sync
    check(ir.received == 4 and ir.removed_here == 2 and ir.personal_weapons.kept_theirs_not_removed == 2 and ir.weapons_taken_for_the_other_player == 0 or ir.weapons_taken_for_the_other_player == 1,
        "(12.13) the counts: 4 heard, 2 removed, 2 left alone: " .. tostring(ir.received) .. " / " .. tostring(ir.removed_here) .. " / " .. tostring(ir.personal_weapons.kept_theirs_not_removed))
    check(log_has(r, "took Handgun_MPM: a knife or a handgun is each player's own, so it stays here"), "(12.13) ...and the log says it")

    -- ---- the box turns the rule off (and it is remembered) ----
    local o = world()
    o.check_override[BOX_PERSONAL] = false
    run_ui(o)
    pickup(o, floor_item(o, "Knife", 2, 1))
    live(o, 0.4)
    check(#messages_of_kind(o, 3) == 1 and messages_of_kind(o, 3)[1]:find("^Knife|"), "(12.13) with the box unticked a knife is shared like any other weapon")
    check(ui_has(o, "knives and handguns left alone 0"), "(12.13) the panel shows the count of the knives and handguns left alone")
    live(o, 3)
    check(o.files["re7mp/settings.json"] and o.files["re7mp/settings.json"].item_personal == false, "(12.13) ...and the choice is saved: " .. tostring(o.files["re7mp/settings.json"] and o.files["re7mp/settings.json"].item_personal))
    local o2 = world({ item_personal = false })
    check(health(o2).item_sync.personal_weapons.on == false, "(12.13) ...and read back at the next start")
    local o3 = world()
    check(health(o3).item_sync.personal_weapons.on == true, "(12.13) the rule is ON at the first start")
end

-- =============================================================================================
-- 2. THE CRATE PROBE and 3. THE PROP PROBE
-- =============================================================================================
do
    local R = {}
    local function setup(env)
        -- types the Molded Together notes name: this fake game has ItemDropDestruct (not RigidBodyDestruct) and RigidBodyDynamics
        make_td("app.ItemDropDestruct", { fields = { { "IsBreaked", "System.Boolean" }, { "SetItemID", "System.String" } } })
        make_td("via.physics.Collider", { methods = { get_Enabled = { ret = "System.Boolean" } } })
        make_td("app.Havok.RigidBodyDynamics", { fields = { { "Mass", "System.Single" }, { "Asleep", "System.Boolean" } },
            methods = { enable = {}, disable = {}, setPosition = { params = { "via.vec3" } }, resetTransform = {}, setLinearVelocity = { params = { "via.vec3" } },
                get_Enabled = { ret = "System.Boolean" }, wakeUp = {} } })
        -- a wooden crate with a destruct component and a collider
        R.draw, R.update_self = true, true
        local destruct = Obj.new("app.ItemDropDestruct", {}, { IsBreaked = false, SetItemID = "HandgunBullet" })
        local collider = Obj.new("via.physics.Collider", { get_Enabled = function() return true end })
        R.crate = make_go("WoodenBox01", vec(2, 0, 1), { destruct, collider })
        R.crate.m.get_DrawSelf = function() return R.draw end
        R.crate.m.get_UpdateSelf = function() return R.update_self end
        destruct.m.get_GameObject = function() return R.crate end
        R.destruct = destruct
        -- a plain lamp near (no target component), a far crate by name, something too far
        R.lamp = make_go("Lamp_A", vec(1, 0, 0), {})
        R.far = make_go("crate_far", vec(20, 0, 0), {})
        R.faraway = make_go("Painting", vec(50, 0, 0), {})
        R.faraway_crate = make_go("crate_too_far", vec(60, 0, 0), {})
        -- a chair: a transform write is ignored (an active physics prop), the body's setPosition sticks, a velocity push moves it
        R.chair_rb = Obj.new("app.Havok.RigidBodyDynamics", {}, { Mass = 4.5, Asleep = true })
        R.chair = make_go("Chair01", vec(0, 0, 3), { R.chair_rb })
        local orig = R.chair.xf.m.set_Position
        R.chair_move = function(v) orig(R.chair.xf, v) end
        R.chair.xf.m.set_Position = function(_, v) add_call("Chair01.set_Position (ignored by the physics) " .. string.format("%.2f", v.x)) end
        R.chair_rb.m.get_Enabled = function() return true end
        R.chair_rb.m.enable = function() add_call("Chair01.rb.enable") end
        R.chair_rb.m.disable = function() add_call("Chair01.rb.disable") end
        R.chair_rb.m.resetTransform = function() add_call("Chair01.rb.resetTransform") end
        R.chair_rb.m.wakeUp = function() add_call("Chair01.rb.wakeUp") end
        R.chair_rb.m.setPosition = function(_, v) add_call("Chair01.rb.setPosition") orig(R.chair.xf, v) end
        R.chair_rb.m.setLinearVelocity = function(_, v)
            add_call("Chair01.rb.setLinearVelocity")
            local p = R.chair.xf:call("get_Position")
            orig(R.chair.xf, vec(p.x + v.x * 0.4, p.y, p.z + v.z * 0.4))
        end
        R.chair_rb.get_GameObject = nil
        R.chair_rb.m.get_GameObject = function() return R.chair end
        -- a balloon that can be popped (the object goes away)
        R.balloon_rb = Obj.new("app.Havok.RigidBodyDynamics", { get_Enabled = function() return true end }, { Mass = 0.1, Asleep = false })
        R.balloon = make_go("Balloon_Red", vec(-1, 2, 2), { R.balloon_rb })
        R.balloon_pos = vec(-1, 2, 2)
        local bxf_get = R.balloon.xf.m.get_Position
        R.popped = false
        R.balloon.xf.m.get_Position = function(self) if R.popped then error("fake: the balloon is gone") end return bxf_get(self) end
        env.scene = make_scene({ env.player, R.crate, R.lamp, R.far, R.faraway, R.faraway_crate, R.chair, R.balloon })
        env.camera_pos = vec(0, 1.6, 0)
        H.weapons_by_type["app.ItemDropDestruct"] = { destruct }
        H.weapons_by_type["app.Havok.RigidBodyDynamics"] = { R.chair_rb, R.balloon_rb }
    end
    local function world(files)
        local env = new_environment()
        build_world(env)
        setup(env)
        for k, v in pairs(files or {}) do env.files[k] = v end
        load_script(env)
        live(env, 1.5)
        return env
    end
    local function tick(env, label, on)
        env.check_override[label] = on
        run_ui(env)
        run_ui(env)
    end
    local function changes_of(file, key)
        local d = file and file[key] or {}
        return d
    end
    local function has_change(list, what, was, now)
        for _, c in ipairs(list) do
            if c.what == what and (was == nil or c.was == was) and (now == nil or c.now == now) then return true end
        end
        return false
    end

    -- ---- off at every start: nothing is read, nothing is written ----
    local e = world()
    live(e, 5)
    check(e.files["re7mp/crate_probe.json"] == nil and e.files["re7mp/phys_probe.json"] == nil, "(12.13) both probes are off at the start: no file is written")
    local h0 = health(e)
    check(h0.crate_probe and h0.crate_probe.on == false and h0.prop_probe and h0.prop_probe.on == false, "(12.13) the debug file has crate_probe and prop_probe sections, both off")
    check(e.seen_checks and e.seen_checks[BOX_CRATE] == false and e.seen_checks[BOX_PROP] == false, "(12.13) the panel has both boxes, unticked")

    -- ---- the crate probe ----
    local n0 = #H.get_calls()
    tick(e, BOX_CRATE, true)
    live(e, 1)
    local f = e.files["re7mp/crate_probe.json"]
    check(f ~= nil and f.look and f.look.objects_near >= 3 and f.look.nodes_walked >= 8, "(12.13) ticking the crate probe looks at the scene and writes re7mp/crate_probe.json: " .. tostring(f and f.look and f.look.nodes_walked))
    local listed = {}
    for _, o in ipairs(f and f.listed_near_you or {}) do listed[o.name] = o end
    check(listed.WoodenBox01 and listed.WoodenBox01.has_target_component and listed.WoodenBox01.metres < 3 and listed.Lamp_A and not listed.Lamp_A.has_target_component,
        "(12.13) everything within 8 m is listed, and the crate is marked as having a Destruct component")
    check(listed.crate_far ~= nil and listed.Painting == nil and listed.crate_too_far == nil, "(12.13) a far object is listed only when its name has a crate word and it is within 24 m")
    local comps = table.concat(listed.WoodenBox01 and listed.WoodenBox01.components or {}, ",")
    check(comps:find("app.ItemDropDestruct", 1, true) and comps:find("via.physics.Collider", 1, true), "(12.13) ...with its component types: " .. comps)
    local kinds = {}
    for _, row in ipairs(f and f.known_types or {}) do kinds[row.type] = row end
    check(kinds["app.ItemDropDestruct"] and kinds["app.ItemDropDestruct"].exists == true and kinds["app.ItemDropDestruct"].in_scene == 1
        and kinds["app.Havok.RigidBodyDestruct"] and kinds["app.Havok.RigidBodyDestruct"].exists == false,
        "(12.13) it says which of the notes' type names exist (ItemDropDestruct yes, RigidBodyDestruct no) and how many are in the scene")
    local row = kinds["app.ItemDropDestruct"]
    check(row.dump and row.dump.found == true and #row.dump.fields == 2 and row.nearest and row.nearest[1] and row.nearest[1].name == "WoodenBox01", "(12.13) ...with the type's fields and the nearest object")
    local fv = {}
    for _, fl in ipairs(row.nearest[1].fields or {}) do fv[fl.name] = fl.value end
    check(fv.IsBreaked == false and fv.SetItemID == "HandgunBullet", "(12.13) ...and its fields at rest (IsBreaked false, SetItemID HandgunBullet)")
    check(e.files["re7mp/crate_probe.json"].counts.watched == 1, "(12.13) one crate is watched (the same object found twice is one): " .. tostring(e.files["re7mp/crate_probe.json"].counts.watched))
    -- break it
    R.destruct.f.IsBreaked = true
    R.draw = false
    live(e, 0.6)
    R.update_self = false
    live(e, 0.6)
    live(e, 3.2)
    f = e.files["re7mp/crate_probe.json"]
    local ch = changes_of(f, "changes")
    check(has_change(ch, "app.ItemDropDestruct.IsBreaked", "false", "true"), "(12.13) the break is recorded: IsBreaked false -> true")
    check(has_change(ch, "object.DrawSelf", "true", "false") and has_change(ch, "object.UpdateSelf", "true", "false"), "(12.13) ...and the object being switched off (DrawSelf, UpdateSelf)")
    R.crate.m.get_DrawSelf = function() error("fake: the object is gone") end
    live(e, 0.6)
    live(e, 3.2)
    f = e.files["re7mp/crate_probe.json"]
    local gone = false
    for _, c in ipairs(f.changes) do if tostring(c.what):find("GONE", 1, true) then gone = true end end
    check(gone and f.counts.gone == 1, "(12.13) an object the game says is gone is written down as GONE once")
    local wrote = false
    for i = n0 + 1, #H.get_calls() do
        if H.get_calls()[i]:find("WoodenBox01", 1, true) then wrote = true end
    end
    check(not wrote, "(12.13) the crate probe wrote nothing to the crate (reads only)")
    live(e, 200)
    check(health(e).crate_probe.on == false and tostring(health(e).crate_probe.status):find("switched itself off", 1, true), "(12.13) it switches itself off after 3 minutes: " .. tostring(health(e).crate_probe.status))

    -- ---- the prop probe ----
    local p = world()
    tick(p, BOX_PROP, true)
    live(p, 1)
    local pf = p.files["re7mp/phys_probe.json"]
    check(pf ~= nil and pf.counts.watched == 2, "(12.13) ticking the prop probe watches the chair and the balloon (2 physics objects): " .. tostring(pf and pf.counts.watched))
    local pl = {}
    for _, o in ipairs(pf and pf.listed_near_you or {}) do pl[o.name] = o end
    check(pl.Chair01 and pl.Chair01.has_target_component and pl.Balloon_Red and pl.Balloon_Red.has_target_component and not (pl.WoodenBox01 and pl.WoodenBox01.has_target_component),
        "(12.13) the chair and the balloon are marked as physics objects, the crate is not")
    check(pf.type_dumps and pf.type_dumps["app.Havok.RigidBodyDynamics"] and #pf.type_dumps["app.Havok.RigidBodyDynamics"].methods >= 5, "(12.13) the physics type is dumped with its methods")
    local pk = {}
    for _, row2 in ipairs(pf.known_types or {}) do pk[row2.type] = row2 end
    check(pk["app.Havok.RigidBodyDynamics"].exists == true and pk["app.Havok.RigidBodyDynamics"].in_scene == 2 and pk["via.dynamics.RigidBodySet"].exists == false, "(12.13) it says which physics types exist and how many are in the scene")
    -- a push: the chair moves 0.6 m
    R.chair_move(vec(0.6, 0, 3))
    live(p, 0.5)
    -- a pop: the balloon goes away
    R.popped = true
    live(p, 3.5)
    pf = p.files["re7mp/phys_probe.json"]
    local mv, popped = nil, false
    for _, m in ipairs(pf.moves or {}) do
        if m.object == "Chair01" and m.metres then mv = m end
        if m.object == "Balloon_Red" and tostring(m.what):find("GONE", 1, true) then popped = true end
    end
    check(mv and mv.metres >= 0.55 and mv.metres <= 0.65 and mv.m_per_s > 0 and mv.fields_when_it_first_moved, "(12.13) a pushed chair is recorded with how far, how fast and its fields at the first move: " .. tostring(mv and mv.metres))
    check(popped, "(12.13) a popped balloon is recorded as GONE")
    -- the write test needs a prop within reach: the chair is
    local before_calls = #H.get_calls()
    p.ui_press[BTN_TEST] = true
    run_ui(p)
    live(p, 30)
    pf = p.files["re7mp/phys_probe.json"]
    local wt = pf.write_test
    check(wt and wt.prop == "Chair01" and wt.status == "finished" and #wt.results == 5, "(12.13) the write test ran on the nearest prop and tried 5 routes: " .. tostring(wt and #wt.results) .. " " .. tostring(wt and wt.status))
    local by = {}
    for _, rr in ipairs(wt and wt.results or {}) do by[rr.route:gsub("@.*", "")] = rr end
    check(by.transform_only and by.transform_only.verdict:find("ignored", 1, true), "(12.13) a transform-only write that the physics ignores is reported as ignored: " .. tostring(by.transform_only and by.transform_only.verdict))
    check(by.disable_set_enable and by.disable_set_enable.verdict:find("ignored", 1, true) and calls_have("Chair01.rb.disable") and calls_have("Chair01.rb.enable"), "(12.13) disable / set / enable is tried and (here) ignored")
    check(by.setPosition and by.setPosition.verdict:find("STUCK", 1, true) and by.setPosition.moved_m >= 0.9 and by.setPosition.moved_m <= 1.1, "(12.13) the body's setPosition that sticks is reported as STUCK, 1 m: " .. tostring(by.setPosition and by.setPosition.verdict) .. " " .. tostring(by.setPosition and by.setPosition.moved_m))
    check(by.transform_then_resetTransform and by.transform_then_resetTransform.verdict:find("ignored", 1, true) and calls_have("Chair01.rb.resetTransform"), "(12.13) transform then resetTransform is tried")
    check(by.setLinearVelocity and by.setLinearVelocity.verdict:find("STUCK", 1, true), "(12.13) a one-vector velocity method is tried as a push: " .. tostring(by.setLinearVelocity and by.setLinearVelocity.verdict))
    local ids = table.concat(wt and wt.routes_available or {}, " ")
    check(ids:find("transform_only", 1, true) and ids:find("setPosition@app.Havok.RigidBodyDynamics", 1, true), "(12.13) the file lists the routes it had: " .. ids)
    local meth = table.concat(wt and wt.methods_seen_on_it or {}, " ")
    check(meth:find("wakeUp()", 1, true) and meth:find("setLinearVelocity(vec3)", 1, true), "(12.13, 12.14: with the parameter TYPES) ...and the position / velocity / sleep methods the type has: " .. meth)
    local wrote_other = false
    for i = before_calls + 1, #H.get_calls() do
        local c = H.get_calls()[i]
        if c:find("Balloon", 1, true) or c:find("WoodenBox01", 1, true) then wrote_other = true end
    end
    check(not wrote_other, "(12.13) the write test touched ONE object only (nothing was written to the balloon or the crate)")
    check(health(p).prop_probe.write_test and health(p).prop_probe.write_test.status == "finished", "(12.13) the debug file says the test finished")

    -- ---- the write test needs the probe and a quiet moment, and the crash marker asks for a second press ----
    local q = world()
    q.ui_press[BTN_TEST] = true
    run_ui(q)
    check(not calls_have("Chair01.rb.disable") and q.files["re7mp/phys_probe.json"] == nil, "(12.13) the write test button only shows with the prop probe on (nothing happens without it)")
    local c = world({ ["re7mp/lastcall.json"] = { stage = "phys", call = "write test: setPosition@app.Havok.RigidBodyDynamics on Chair01", time = os.time(), session = 1, clock = 0 } })
    check(log_has(c, "previous session: The last session ended while the crate probe or the prop probe was working") and health(c).prop_probe.crash_marker == true,
        "(12.13) a last session that ended inside a probe says so")
    tick(c, BOX_PROP, true)
    live(c, 0.5)
    check(health(c).prop_probe.on == false and tostring(health(c).prop_probe.status):find("tick again", 1, true), "(12.13) ...and the probe wants a second tick: " .. tostring(health(c).prop_probe.status))
    tick(c, BOX_PROP, true)
    live(c, 0.5)
    check(health(c).prop_probe.on == true, "(12.13) ...which then runs")
    c.ui_press[BTN_TEST] = true
    run_ui(c)
    check(tostring(health(c).prop_probe.status):find("press the button again", 1, true) and not calls_have("Chair01.rb.disable"), "(12.13) the write test also asks for a second press after such a crash: " .. tostring(health(c).prop_probe.status))
    c.ui_press[BTN_TEST] = true
    run_ui(c)
    live(c, 30)
    check(c.files["re7mp/phys_probe.json"].write_test and c.files["re7mp/phys_probe.json"].write_test.status == "finished", "(12.13) ...and the second press runs it")
end
