# 13.199: what lies in a drawer or a small orange box is the same in both games, and an item both take at once stays with one. Run: py -3.12 tools/lua_13199_box.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
GAME = """
function game(host, rolls)
  local G = { sent = {}, bag = {}, notes = {}, out = {} }
  local E = setmetatable({}, { __index = _G }) E._G = E
  local clock = 100 G.tick = function(s) clock = clock + s end
  E.os = { clock = function() return clock end, time = os.time }
  E.state, E.ITEM_MSG, E.Vector3f = { remote_name = "them" }, 3, {}
  E.net_send = function(k, t) G.sent[#G.sent + 1] = { k, t } end
  E.item_note = function(t) G.notes[#G.notes + 1] = t end
  E.CFG = { DEFAULT_NAME = "?", bal = {}, ibox = { rank = function() return host and 0 or 77 end }, prop = { sent = {}, MAX_PAYLOAD = 175 } }
  E.P = E.CFG.prop
  E.items = { crate_own = function() return false end, mode = "first", have_count = function(id) return G.bag[id] or 0, true end, id_of = function(c) return c.id end,
    take_out = function(id, n, done) G.bag[id] = (G.bag[id] or 0) - n done(true) end }
  E.sdk = { create_managed_string = function(s) return s end }
  E.gfield = function(c, f) return c[f] end
  E.txt = function(v) return v == nil and "" or tostring(v) end
  E.comp_of_type = function(it) return it.item end
  E.cc = function(c, m) if m == "getStackNum" then return c.n end end
  E.P.parent_name = function() return "sm1793_KeyPickBox02A_NoLock" end
  load(ITEMS, "items", "t", E)() load(BOXES, "boxes", "t", E)()
  -- the game's own lid: the first opening picks from this game's table, a set id is taken as it is
  G.lid = function(id) return { SetItemID = id, IsFirst = true, set_field = function(c, f, v) c[f] = v end, open = function(c)
      if not c.IsFirst then return end c.IsFirst = false
      if c.SetItemID:find("^DROP_TABLE") then c.SetItemID = rolls[1] c.n0 = rolls[2] end
      if c.SetItemID ~= "" then local it = { id = c.SetItemID, n = c.n0 or 1 } it.call = function(s, m, v) s.n = v end c.DrawerItem = { item = it } end end } end
  G.E, G.P, G.items = E, E.P, E.items return G
end
"""
L = LuaRuntime(); g = L.globals()
g.ITEMS = cut("items.BOTH_S, items.took", "-- Runs just before the game adds an item"); g.BOXES = cut("P.boxes = { told = 0", "function P.poll(now)")
L.execute(GAME)
L.execute("""
function pair(r1, r2, id) -- A opens, B hears it
  A, B = game(true, r1), game(false, r2)
  ra = { kind = "d", c = A.lid(id or "DROP_TABLE_ALL"), x = 0, y = 0, z = 0 } rb = { kind = "d", c = B.lid(id or "DROP_TABLE_ALL"), x = 0, y = 0, z = 0 }
  ra.fresh = A.P.is_table(ra.c) ra.c:open() item, n = A.P.box_fields(ra, 100) if item == false then item, n = A.P.box_fields(ra, 101) end
  B.P.box_fill(rb, { kind = "d", want = true, item = item or nil, item_n = n or -1 }) rb.c:open() B.P.box_check(rb)
  local b = rb.c.DrawerItem return b and b.item.id or "nothing", b and b.item.n or 0, B.P.boxes.same, B.P.boxes.differ
end""")
t = lambda s: L.eval(s)
ok(t("{pair({'Herb',1},{'CylinderKey',1})}")[1] == "Herb", "a herb for the one who opens it is a herb for the other, not a lockpick")
r = t("{pair({'HandgunBullet',7},{'Herb',1})}"); ok((r[1], r[2], r[3], r[4]) == ("HandgunBullet", 7, 1, 0), "and the same number of bullets; counted as the same")
ok(t("{pair({'',0},{'Herb',1})}")[1] == "nothing", "empty for one: empty for both")
r = t("{pair({'x',1},{'y',1},'MorgueKey')}"); ok(r[1] == "MorgueKey" and t("item") is None, "a story item the level put there is not touched and not told")
L.execute("B.P.box_fill(rb, { kind = 'd', want = true, item = 'Herb', item_n = 1 })"); ok(t("rb.c.SetItemID") == "MorgueKey", "not even when a wrong message comes")
L.execute("pair({'Herb',1},{'Herb',1}) A.P.sent.k = 'd|id|1|3|Herb|1' A.P.box_told.k = { id = 'Herb', x = 0, y = 0, z = 0 } A.P.emptied('Herb', 0.2, 0, 0)")
ok(t("A.P.sent.k") == "d|id|1|3|-|0", "taken meanwhile: who hears of the lid later gets it empty")
L.execute("""
function both(id, cat, gap, nx) A, B = game(true, {}), game(false, {})
  for _, g in ipairs({ A, B }) do g.bag[id] = 5 g.items.took[1] = { id = id, name = "it", x = g == B and nx or 1, y = 0, z = 0, n = 2, cat = cat, at = 100 } g.tick(gap) end
  local hit = A.items.both_took(id, "it", nx or 1, 0, 0, 100 + gap) B.items.both_took(id, "it", 1, 0, 0, 100 + gap)
  for _, x in ipairs({ { A, B }, { B, A } }) do for _, m in ipairs(x[1].sent) do local rk = tonumber(m[2]:match("both|(%d+)$")) x[2].items.both_heard(id, "it", 1, 0, 0, rk, 100 + gap) end end
  return A.bag[id], B.bag[id], hit end""")
b = lambda s: tuple(t("{both(%s)}" % s)[i] for i in (1, 2, 3))
ok(b("'Herb',3,0.3") == (5, 3, True), "both take it at once: the host keeps his, the joiner's 2 go back")
ok(b("'CylinderKey',9,0.3")[1] == 3, "a lockpick as well")
ok(b("'Shotgun_M37',1,0.3")[:2] == (5, 5), "a weapon is not taken out of a hand")
ok(b("'Herb',3,9") == (5, 5, False), "nine seconds apart: no case of this")
ok(b("'Herb',3,0.3,1.5") == (5, 5, False), "two herbs half a metre apart: two herbs")
L.execute("A = game(false, {}) A.items.retry = { { id = 'Herb', name = 'it', x = 1, y = 0, z = 0 } }")
ok(t("A.items.told_before('Herb','it',1,0,0)") is True and t("#A.items.retry") == 0, "told before that they have it: known")
L.execute("A.items.mode = 'both' A.items.retry = { { id = 'Herb', name = 'it', x = 1, y = 0, z = 0 } }"); ok(t("A.items.told_before('Herb','it',1,0,0)") is False, "'both players get it' is ticked: nothing goes back")
m = L.eval("function(s) return s:match('^(%a)|([^|]+)|([01])|([^|]*)|?([%w_%-]*)|?(%-?%d*)$') end")("d|46cfc6f8-de59|1|3|Herb|1"); ok(m[0] == "d" and m[4] == "Herb" and m[5] == "1", "an older build reads the longer message too")
print("FAILED" if bad else "all good", bad); raise SystemExit(bad > 0)
