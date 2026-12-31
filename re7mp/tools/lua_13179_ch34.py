# 13.179, chapters 3 and 4: things put into the item box before a load, the birthday room's bag after a Retry, the host's flag list, an enemy that is not set down yet.
# Outside the game, with stand-ins (names from the dump: app.ItemBoxData, app.Inventory). Run: py -3.12 tools/lua_13179_ch34.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
# --- the item box: whole games, joined by their messages
def game(role):
    L = LuaRuntime(); L.execute(f"ROLE = '{role}'"); L.execute('''NOW, SENT, FL, BAG, BOX, MENU, PEER = 1000, {}, { c03_4_Main_LucasEventStart = false }, {}, {}, false, true
 os = { clock = function() return NOW end, time = function() return 1 end } function say() end function peer_present() return PEER end function net_send(k, m) SENT[#SENT + 1] = m end function net_on(k, f) GET = f end
 state = { role = ROLE, local_pos = { x = 60, y = -0.6, z = 23 } } tracer = { crumb = function() end } draw = { text = function() end } items = { is_personal = function(id) return id:find("^Handgun_") ~= nil end }
 CFG = { busy = {}, menu = {}, marg = { jobs = {} }, retry = {}, together = {}, bal = { shown = {} }, jackdo = { flag = function(n) return FL[n] end }, stuck = { i_am_down = function() return false end },
  dw = { state_code = function() return 0 end }, aimfix = { aim_ids = function() return {} end } }
 function list_elements(l) local o = {} for i, v in ipairs(l) do o[i] = v end return o end
 local addr = 0
 function item(id, n) addr = addr + 1 local a, it = addr, { ItemDataID = id, ItemStackNum = n } it.get_field = function(_, f) return it[f] end it.get_address = function() return a end
  it.call = function(_, m, k) if m == "get_ItemData" then return { get_field = function() return true end } elseif m:find("^reduceNum") then it.ItemStackNum = it.ItemStackNum - k
   if it.ItemStackNum <= 0 then for i, x in ipairs(BAG) do if x.it == it then table.remove(BAG, i) break end end end end end BAG[#BAG + 1] = { it = it, get_field = function() return it end } end
 function put(id, n) for _, e in ipairs(BOX) do if e.ItemDataID == id then e.Num = e.Num + n return true end end local p = { ItemDataID = id, Num = n } p.get_field = function(_, f) return p[f] end
  p.get_type_definition = function() return { get_fields = function() local function F(n, t) return { get_name = function() return n end, get_type = function() return { get_full_name = function() return t end } end } end return { F("ItemDataID", "System.String"), F("Num", "System.Int32") } end } end BOX[#BOX + 1] = p return true end
 function drop(id, n) for i = #BOX, 1, -1 do local e = BOX[i] if e.ItemDataID == id and n > 0 then local k = math.min(n, e.Num) e.Num, n = e.Num - k, n - k if e.Num == 0 then table.remove(BOX, i) end end end end
 bd = { call = function(_, m, id, n) if m == "get_Items" then return BOX elseif m:find("^isCanAddItem") then return true elseif m:find("^addItem") then return put(id, n) elseif m:find("^removeItem") then drop(id, n) end end }
 inv = { call = function(_, m) if m == "get_ItemBoxData" then return bd elseif m == "isItemEmpty" then return #BAG == 0 end end, get_field = function() return BAG end } function inventory_object() return inv end
 PL = { call = function() end } function player_object() return PL end
 sdk = { typeof = function(t) return t end, find_type_definition = function() return { get_method = function(_, sig) return { call = function(_, b, ...) return b:call(sig, ...) end } end, get_methods = function() return {} end } end,
  get_managed_singleton = function(n) return n == "app.MenuManager" and { call = function() return MENU end } or nil end }
 function n(l) local t = {} for _, e in ipairs(l) do local id = e.ItemDataID or e.it.ItemDataID t[id] = (t[id] or 0) + (e.Num or e.it.ItemStackNum) end return t end
 function text(l) local o = {} for k, v in pairs(n(l)) do o[#o + 1] = k .. v end table.sort(o) return table.concat(o, " ") end
 function save() SAVED = { bag = n(BAG), box = n(BOX), fl = FL.c03_4_Main_LucasEventStart } end
 function back() for i = #BAG, 1, -1 do BAG[i] = nil end for i = #BOX, 1, -1 do BOX[i] = nil end for k, v in pairs(SAVED.bag) do item(k, v) end for k, v in pairs(SAVED.box) do put(k, v) end FL.c03_4_Main_LucasEventStart = SAVED.fl end
 function tick() NOW = NOW + 0.1 CFG.ibox.update(NOW) while #CFG.marg.jobs > 0 do table.remove(CFG.marg.jobs, 1)() end end
 function by_hand(id, k) MENU = true for _ = 1, 3 do tick() end for i, x in ipairs(BAG) do if x.it.ItemDataID == id then x.it:call("reduceNum", k) break end end put(id, k) MENU = false tick() end''')
    L.execute(cut("CFG.ibox = { MSG = 37", "-- (12.66, 6 Dec 03:01")); return L
J, H = game("join"), game("host"); both = (J, H)
def run(s):
    for _ in range(int(s * 10)):
        for a, b in ((J, H), (H, J)):
            a.execute("tick()"); k = a.eval("#SENT")
            for i in range(1, k + 1): b.eval("GET")(a.eval(f"SENT[{i}]"))
            a.execute("SENT = {}")
def load(*who, s=5):
    for g in who: g.execute("CFG.busy.busy = true CFG.retry.shared_at = NOW" if len(who) == 2 else "CFG.busy.busy = true")
    for g in both:
        if g not in who: g.execute("CFG.together.their_load_at = NOW")
    run(1)
    for g in who: g.execute("back()")
    run(s)
    for g in who: g.execute("CFG.busy.busy = nil CFG.busy.ended_at = NOW")
def new():
    global J, H, both; J, H = game("join"), game("host"); both = (J, H)
    for g in both: g.execute("put('Herb', 3)")
    J.execute("item('Herb', 2) item('Ammo', 10)"); run(1)
box = lambda g: g.eval("text(BOX)"); bag = lambda g: g.eval("text(BAG)")
new(); J.execute("save() by_hand('Ammo', 10)"); run(3); ok(box(J) == box(H) == "Ammo10 Herb3", "put in by hand: in both boxes")
H.execute("save()"); load(J, H); run(20); ok(bag(J) == "Ammo10 Herb2" and box(J) == box(H) == "Herb3", "my save is older than that, theirs is not: it is in my bag, and in no box any more")
new(); J.execute("by_hand('Ammo', 10)"); run(3); J.execute("save()"); H.execute("save()"); load(J, H); run(20); ok(box(J) == box(H) == "Ammo10 Herb3", "both saves have it: untouched")
new(); J.execute("save() by_hand('Ammo', 10)"); run(3); H.execute("save()"); H.execute("MENU = true tick() tick() drop('Ammo', 4) item('Ammo', 4) MENU = false tick()"); run(3); H.execute("save()"); load(J, H); run(20)
ok(H.eval("n(BOX).Ammo") == 6, "they have taken some of it: nothing is taken out of their box for me")
new(); H.execute("save()"); J.execute("save() by_hand('Ammo', 10)"); run(3); load(J, H); run(20); ok(box(J) == box(H) == "Herb3" and bag(J) == "Ammo10 Herb2", "both saves older: nothing to do")
new(); J.execute("SAVED = { bag = { Herb = 2 }, box = { Herb = 3 } } by_hand('Ammo', 10)"); run(3); H.execute("save()"); load(J, H); run(20); ok(H.eval("n(BOX).Ammo") == 10, "found after my save, so not in my bag either: it stays in their box, not lost")
new(); J.execute("save() by_hand('Ammo', 10)"); run(3); H.execute("save()"); load(J, H); run(20); H.execute("save()"); load(J, H); run(20); ok(box(J) == box(H) == "Herb3", "the same Retry again: once is enough")
new(); J.execute("save() by_hand('Ammo', 10)"); run(3); J.execute("save()"); H.execute("save() CFG.busy.busy = true"); run(6); H.execute("CFG.busy.busy = nil CFG.busy.ended_at = NOW"); run(20); ok(box(J) == box(H) == "Ammo10 Herb3", "a pause without a load of a save: nothing changes")
# the birthday room
def room(s=0):
    for g in both: g.execute("state.local_pos.x = 50.8 FL.c03_4_Main_LucasEventStart = true")
new(); run(1); J.execute("save()"); room(); run(8); ok(box(J) == box(H) == "Ammo10 Herb5" and bag(J) == "", "the room: the bag is in both boxes")
J.execute("SAVED.fl = true"); H.execute("save()"); load(J, H); run(1); ok(bag(J) == "Ammo10 Herb2", "(the Retry gave the bag back)")
run(25); ok(box(J) == box(H) == "Ammo10 Herb5" and bag(J) == "", "a Retry in the room with my save older: into the box again, not twice in theirs")
J.execute("save()"); H.execute("save() "); load(J, H); J.execute("item('Herb', 1)"); run(25); ok(bag(J) == "Herb1", "a Retry with the bag empty in the save: what I find there afterwards stays with me")
new(); run(1); J.execute("save()"); room(); run(8); H.execute("save()"); J.execute("SAVED.fl = true"); load(J, H); J.execute("FL.c03_4_Main_CakeBomb_DoorOpen = true"); run(25); ok(bag(J) == "Ammo10 Herb2" and box(H) == "Herb3", "the room is over in the save: the bag stays, nothing is in their box twice")
new(); run(1); H.execute("state.local_pos.x = 50.8 FL.c03_4_Main_LucasEventStart = true"); J.execute("state.local_pos.x = 50.8 CFG.menu.open = true"); run(20); J.execute("CFG.menu.open = nil FL.c03_4_Main_LucasEventStart = true"); run(5); ok(bag(J) == "" and box(H) == "Ammo10 Herb5", "a menu open for 20 s as they go in: still done")
new(); run(1); room(); J.execute("PEER = false"); H.execute("PEER = false"); J.eval("GET")("e|1"); J.execute("for _ = 1, 50 do tick() end"); ok(J.eval("text(BOX) == 'Ammo10 Herb5' and #BAG == 0"), "the line is gone in that moment: all of it is in my own box")
for g in both: ok(g.eval("CFG.ibox.room.last_error == nil and CFG.ibox.back_error == nil"), "no errors")
# --- the host's flag list
def flags(t_on, heard=False):
    L = LuaRuntime(); L.execute('''FG = { MASTER = true, OWN_KEEP_S = 20, CATCHUP_DELAY = 3, n = {}, order = { "F" }, vars = { F = { val = true, set = "S" } }, own_at = {}, heard = {}, snap = { id = "1", why = "load", on = {}, at = 100 }, event = function() end,
 allowed_name = function() return true end, allowed_set = function() return true end, passed_here = function() return false end } state = { role = "join" }''')
    L.execute(f"FG.{'heard' if heard else 'own_at'}.F = {t_on}"); L.execute(cut("function FG.snap_end(zid, now)", "function FG.apply_off(now)")); L.execute("FG.snap_end('1', 149)"); return L.eval("#FG.off_order")
ok(flags(111) == 0, "came on here while the host's list was under way: kept (31 Dec: switched off)")
ok(flags(111, True) == 0, "the same for one that came on for the other player's sake"); ok(flags(60) == 1, "on long before the list and not in it: off, as before")
# --- no place yet
L = LuaRuntime(); L.execute("A = {}"); L.execute(cut("function A.unplaced(p)", "\n"))
ok(L.eval("A.unplaced({ x = 0, y = 0, z = 0 }) and not A.unplaced({ x = 0, y = 0, z = 3 }) and not A.unplaced({ x = -17.9, y = 0, z = 94.5 }) and not A.unplaced(nil)"), "the zero point is no place, everything else is")
ok(src.index("function A.unplaced(p)") > 0 and src.count("A.unplaced(") == 3, "asked for the enemy and for the other player")
raise SystemExit(1 if bad else 0)
