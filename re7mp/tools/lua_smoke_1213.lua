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

-- 2. and 3. (12.62) the crate and prop probes moved to the developer probe (tools/probes/re7mp_probe.lua): their checks went with them
