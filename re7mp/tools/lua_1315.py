# (13.15) the crate's item, the scripted move's frame and the candle's pose rule, run from the real script text with fake game objects: py -3.12 tools/lua_1315.py
import pathlib, re, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def fn(head):
    i = src.index("\n" + head) + 1
    return src[i:src.index("\nend\n", i) + 5]
L = LuaRuntime(unpack_returned_tuples=True); bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L.execute('''
CFG = { jack = { n = {}, paths_seen = {}, s = {}, banks = {} }, gmot = {}, mbank = {}, wmesh = {} } P = { n = {}, pend = {}, old_told = {}, MAX_PENDING = 9, ITEM_WAIT_S = 1 }
state = {} sdk = { create_managed_string = function(t) return t end } Vector3f = { new = function(...) return {...} end }
setmetatable(P.n, { __index = function() return 0 end }) setmetatable(CFG.jack.n, getmetatable(P.n))
function P.event(t) P.last = t end
function gfield(o, k) return o and o.f[k] end
function cc(o, m, ...) if o and o.m and o.m[m] then return o.m[m](o, ...) end end
function txt(v) return v or "" end
function box(f) local b = { f = f, m = {}, calls = {} } b.call = function(o, m, ...) b.calls[#b.calls + 1] = m .. ":" .. tostring((...)) if m:find("setItem") then o.f.DropItem = { f = {}, m = {}, call = function() end } end end
  b.set_field = function(o, k, v) o.f[k] = v end return b end
''')
L.execute(fn("function P.item_known(") + fn("function P.on_message(payload, now)\n    local k, id, v, ch, item"))
L.execute("function P.own_fuel() return false end function P.fuel_note() end " + fn("local function place_loot(r)").replace("local function", "function", 1)) # (13.54: lua_1354_fuel.py checks these)
L.execute("make_loot = function(...) return _ml(...) end " + fn("local function make_loot(r, e)").replace("local function make_loot", "function _ml"))
L.execute('''r = { c = box({ IsDropItem = false }), x = 0, y = 0, z = 0 }
a = P.item_known(r, 10) r.c.f.IsDropItem, r.c.f.SetItemID = true, "HandgunBullet" r.c.f.DropItemCompo = { f = {}, m = { getStackNum = function() return 7 end } }
b = P.item_known(r, 10.3)
e = { c = box({ IsDropItem = false }) } e1 = P.item_known(e, 5) e2 = P.item_known(e, 6.2)
P.on_message("b|guid-1|1|3|" .. r.item .. "|" .. r.item_n, 1) got = P.pend["b:guid-1"]
P.on_message("d|guid-2|1|3", 1) old = P.pend["d:guid-2"]
t = { c = box({}), x = 1, y = 2, z = 3 } m1 = make_loot(t, got) t2 = { c = box({}) } m2 = make_loot(t2, { item = "-" }) t3 = { c = box({}), x = 1, y = 1, z = 1 } m3 = make_loot(t3, old)''')
g = L.globals()
ok(g.a is False and g.b is True, "the breaker waits until the game has chosen, then knows the item")
ok(g.e1 is False and g.e2 is True and g.e.item == "-", "a box with nothing in it is told as empty")
ok(g.got.item == "HandgunBullet" and g.got.item_n == 7 and g.got.ch == "3", "item and number arrive")
ok(g.old is not None and g.old.item is None and g.old.want is True, "a drawer's message still reads")
ok(g.m1 and g.t.c.f.SetItemID == "HandgunBullet" and g.t.c.calls[1] == "setItemCore:7", "the other game makes that item, without choosing")
ok(g.m2 is False and len(g.t2.c.calls) == 0, "an empty box makes nothing")
ok(g.m3 and g.t3.c.calls[1].startswith("setItem:"), "no item told: the old way")
L.execute(fn("function CFG.jack.join_tick(now)") + '''
function CFG.jack.alive() return true end function CFG.jack.valid_path(p) return p:find("motlist") ~= nil end function CFG.jack.note() end function CFG.jack.kick() return false end
''' + fn("function CFG.jack.on_msg(payload)") + '''
CFG.jack.on_msg("j|5|Animation/x.motlist|120") f1 = CFG.jack.remote.frame p1 = CFG.jack.remote.path CFG.jack.on_msg("j|-1|Animation/x.motlist") f2 = CFG.jack.remote.frame c2 = CFG.jack.remote.clip
local ef, set = 0, nil local ly = { call = function(_, m, v) if m == "get_EndFrame" then return ef end if m == "set_Frame" then SET = v end end }
CFG.jack.join = { layer = ly, key = "k", frame = 50, at = 1 } CFG.jack.join_tick(1) s0 = SET ef = 300 CFG.jack.join_tick(1.1) s1 = SET
CFG.jack.join = { layer = ly, key = "k", frame = 900, at = 1 } CFG.jack.join_tick(1) s2 = SET''')
ok(g.f1 == 120 and g.p1 == "Animation/x.motlist" and g.f2 is None and g.c2 == -1, "a scripted move's frame is read, and may be missing")
ok(g.s0 is None and abs(g.s1 - 56) < 0.01 and g.s2 == 295, "the body joins the move at their frame, waits for the clip, never past its end")
L.execute('''CFG.gmot = { GUN_POSE = true, ITEM_SET = 200, GUN = { MOVE_SPEED = 0.3, AIM_MIN = 2100, KEEP_S = 4, WALK = 2020, JOG = 2021, JOG_SPEED = 2.2, MASK = 120, READY_MOVE = 2002, STAND = 2001, ONE_HAND = { [30] = true, [100] = true } }, gun_exists = function() return true end, carried_low = function() return false end }
CFG.mbank = { on = true, act_on = true, REMOTE_TTL = 5, ACT_TTL = 5, remote = { at = 1, type = 200 }, gun_remote = { at = 1, type = 200, motion = 11, mask = 120 }, overlay_remote = function() end }
CFG.jack.active = function() return false end state = { pose = {}, speed = 0 }''' + fn("function CFG.gmot.gun_wanted("))
L.execute('n0 = CFG.gmot.gun_wanted({}, 1) CFG.wmesh.got = { key = "Weapon/wp1250_Candle/wp1250_Candle|x" } n1 = CFG.gmot.gun_wanted({}, 1)')
ok(g.n0 is None and g.n1 is not None and g.n1.motion == 11 and g.n1.type == 200, "the candle's hold pose plays from the item set, nothing else of that set does")
# (13.76) each player keeps their own crate item
L.execute("items = { drop_taken = function() return DROPPED end, name_shared = function(id) return id == 'Coin' end, is_fuel = function(id) return id == 'BurnerBullet' end, CRATE_EACH = true } CFG.DEFAULT_NAME = 'friend' NOTES = {} function item_note(t) NOTES[#NOTES + 1] = t end")
L.execute(fn("function items.crate_note(") + fn("function items.crate_own(") + """
walks = 0 function each_gameobject() walks = walks + 1 end CFG.gsync = { on = false } CFG.zoe = { wait_removal = function() return false end } items.BY_MACHINE = {} items.cat_cache = {} items.missed = 0
items.is_personal = function() return false end function near(id, x) return items.crate_own(id, "wp1011_Get", x, 2, 3) end
local function item(name, x, y, z) local tr = { call = function(_, m) assert(m == "get_Position", m) return { x = x, y = y, z = z } end }
    return { call = function(_, m) if m == "get_Name" then return name end assert(m == "get_Transform", m) return tr end } end
c0 = near("HandgunBullet", 1) items.crate_note("HandgunBullet", item("wp1011_Get", 1, 2.1, 3)) c1 = near("HandgunBullet", 1) c2 = near("HandgunBullet", 3) c3 = near("ShotgunBullet", 1)
DROPPED = true c4 = near("HandgunBullet", 1) DROPPED = false
items.crate_note("Coin", item("wp1011_Get", 1, 2, 3)) c5 = near("Coin", 1)""" + fn("function remove_world_item(id, name, x, y, z)") + """
remove_world_item("HandgunBullet", "wp1011_Get", 1, 2, 3) w1 = walks remove_world_item("HandgunBullet", "wp1011_Get", 9, 2, 3) w2 = walks
t4 = { c = box({ SetItemID = "DROP_TABLE_DEFAULT" }), x = 1, y = 1, z = 1 } m4 = make_loot(t4, { item = "-" })""")
ok(not g.c0 and g.c1 and not g.c2 and not g.c3, "13.76: the item of a crate is known by its name and place")
ok(not g.c4 and not g.c5, "a discarded item at that place, and a coin, go as before")
ok(g.w1 == 0 and g.w2 == 1, "the other player's pickup leaves my crate item alone, any other item is still looked for")
ok(g.m4 and g.t4.c.calls[1].startswith("setItem:"), "theirs was empty: my own table is asked")
# (13.136) crate items are one for everybody, but fuel and the boxes of Ethan Must Die
L.execute("""items.CRATE_EACH = false items.CRATE_SAY_M, items.CRATE_SAY_S = 8, 4 SAID = 0 function items.crate_say() SAID = SAID + 1 end
s1, s2 = near("HandgunBullet", 1) items.crate = {} f1 = near("BurnerBullet", 1)
items.crate = { { id = "BurnerBullet", name = "wp1011_Get", x = 1, y = 2, z = 3 }, { id = "Herb", name = "wp1011_Get", x = 1, y = 2, z = 3, own = true } } f2 = near("BurnerBullet", 1) f3 = near("Herb", 1)
items.crate = { { id = "HandgunBullet", name = "wp1011_Get", x = 1, y = 2, z = 3 } } walks = 0 remove_world_item("HandgunBullet", "wp1011_Get", 1, 2, 3)""")
ok(not g.s1 and g.s2 and g.walks == 1 and g.SAID == 1, "13.136: a crate's item goes with the other player's pickup, and a line says so")
ok(not g.f1 and g.f2 and g.f3, "fuel and Ethan Must Die's boxes stay each player's own")
sys.exit(bad)
